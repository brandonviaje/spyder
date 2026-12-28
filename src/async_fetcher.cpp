#include "../include/async_fetcher.h"
#include "../include/page_fetch.h"
#include <algorithm>
#include <array>
#include <cerrno>
#include <cstdint>
#include <stdexcept>
#include <sys/epoll.h>
#include <sys/eventfd.h>
#include <unistd.h>

AsyncFetcher::AsyncFetcher(std::size_t max_active, double requests_per_second)
    : max_active_(max_active) {
  if (requests_per_second > 0) {
    request_interval_ = std::chrono::duration_cast<Clock::duration>(
        std::chrono::duration<double>(1.0 / requests_per_second));
  }

  multi_ = curl_multi_init();
  epoll_fd_ = epoll_create1(EPOLL_CLOEXEC);
  wakeup_fd_ = eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);
  if (!multi_ || epoll_fd_ < 0 || wakeup_fd_ < 0)
    throw std::runtime_error("failed to set up async fetcher");

  epoll_event event{};
  event.events = EPOLLIN;
  event.data.fd = wakeup_fd_;
  if (epoll_ctl(epoll_fd_, EPOLL_CTL_ADD, wakeup_fd_, &event) != 0)
    throw std::runtime_error("failed to watch wakeup fd");

  // curl tells us which sockets to watch and when to call it next
  curl_multi_setopt(multi_, CURLMOPT_SOCKETFUNCTION, on_socket);
  curl_multi_setopt(multi_, CURLMOPT_SOCKETDATA, this);
  curl_multi_setopt(multi_, CURLMOPT_TIMERFUNCTION, on_timer);
  curl_multi_setopt(multi_, CURLMOPT_TIMERDATA, this);

  // keep finished connections open so later requests can reuse them
  curl_multi_setopt(multi_, CURLMOPT_MAXCONNECTS,
                    static_cast<long>(max_active));
}

AsyncFetcher::~AsyncFetcher() {
  for (auto &[easy, request] : active_) {
    curl_multi_remove_handle(multi_, easy);
    curl_easy_cleanup(easy);
  }
  for (CURL *easy : idle_handles_)
    curl_easy_cleanup(easy);

  curl_multi_cleanup(multi_);
  close(wakeup_fd_);
  close(epoll_fd_);
}

bool AsyncFetcher::can_start() const {
  return active_.size() < max_active_ && Clock::now() >= next_request_;
}

void AsyncFetcher::start(const std::string &url) {
  CURL *easy{nullptr};
  if (idle_handles_.empty()) {
    easy = curl_easy_init();
    if (!easy)
      throw std::runtime_error("curl_easy_init failed");
  } else {
    easy = idle_handles_.back();
    idle_handles_.pop_back();
  }

  auto request = std::make_unique<Request>();
  request->url = url;
  PageFetcher::configure(easy, request->url, request->body);
  active_[easy] = std::move(request);

  next_request_ = Clock::now() + request_interval_;
  if (curl_multi_add_handle(multi_, easy) != CURLM_OK)
    throw std::runtime_error("curl_multi_add_handle failed");
}

std::vector<AsyncFetcher::Result>
AsyncFetcher::poll(std::chrono::milliseconds max_wait) {
  auto now = Clock::now();
  auto wake_at = now + max_wait;
  if (timer_set_)
    wake_at = std::min(wake_at, timer_deadline_);
  if (active_.size() < max_active_ && next_request_ > now)
    wake_at = std::min(wake_at, next_request_);

  // round up so we never wake just before a deadline and spin
  auto wait = std::chrono::ceil<std::chrono::milliseconds>(wake_at - now);
  int timeout = static_cast<int>(std::max<long long>(0, wait.count()));

  std::array<epoll_event, 256> events;
  int count = epoll_wait(epoll_fd_, events.data(),
                         static_cast<int>(events.size()), timeout);
  if (count < 0 && errno != EINTR)
    throw std::runtime_error("epoll_wait failed");

  int running{0};
  for (int i{}; i < count; ++i) {
    int fd = events[i].data.fd;

    if (fd == wakeup_fd_) {
      std::uint64_t value;
      while (read(wakeup_fd_, &value, sizeof(value)) > 0) {
      }
      continue;
    }

    int ready{0};
    if (events[i].events & EPOLLIN)
      ready |= CURL_CSELECT_IN;
    if (events[i].events & EPOLLOUT)
      ready |= CURL_CSELECT_OUT;
    if (events[i].events & (EPOLLERR | EPOLLHUP))
      ready |= CURL_CSELECT_ERR;
    curl_multi_socket_action(multi_, fd, ready, &running);
  }

  // clear the timer first, because curl may set a new one during the call
  if (timer_set_ && Clock::now() >= timer_deadline_) {
    timer_set_ = false;
    curl_multi_socket_action(multi_, CURL_SOCKET_TIMEOUT, 0, &running);
  }

  return collect_finished();
}

std::vector<AsyncFetcher::Result> AsyncFetcher::collect_finished() {
  std::vector<Result> results;
  int remaining{0};

  while (CURLMsg *message = curl_multi_info_read(multi_, &remaining)) {
    if (message->msg != CURLMSG_DONE)
      continue;

    // copy these first: message is invalid once the handle is removed
    CURL *easy = message->easy_handle;
    CURLcode code = message->data.result;

    auto entry = active_.find(easy);
    std::unique_ptr<Request> request = std::move(entry->second);
    active_.erase(entry);

    if (!PageFetcher::is_html_page(easy, code, request->url))
      request->body.clear();
    results.push_back({std::move(request->url), std::move(request->body)});

    curl_multi_remove_handle(multi_, easy);
    idle_handles_.push_back(easy);
  }

  return results;
}

void AsyncFetcher::wakeup() {
  std::uint64_t one{1};
  // failed write means a wakeup is already pending
  [[maybe_unused]] ssize_t written = write(wakeup_fd_, &one, sizeof(one));
}

int AsyncFetcher::on_socket(CURL *, curl_socket_t socket, int action,
                            void *self, void *) {
  int epoll_fd = static_cast<AsyncFetcher *>(self)->epoll_fd_;

  if (action == CURL_POLL_REMOVE) {
    epoll_ctl(epoll_fd, EPOLL_CTL_DEL, socket, nullptr);
    return 0;
  }

  epoll_event event{};
  event.data.fd = socket;
  if (action & CURL_POLL_IN)
    event.events |= EPOLLIN;
  if (action & CURL_POLL_OUT)
    event.events |= EPOLLOUT;

  // update the socket if it's already watched, otherwise add it
  if (epoll_ctl(epoll_fd, EPOLL_CTL_MOD, socket, &event) != 0 &&
      (errno != ENOENT ||
       epoll_ctl(epoll_fd, EPOLL_CTL_ADD, socket, &event) != 0))
    return -1;
  return 0;
}

int AsyncFetcher::on_timer(CURLM *, long timeout_ms, void *self) {
  auto *fetcher = static_cast<AsyncFetcher *>(self);
  fetcher->timer_set_ = timeout_ms >= 0;
  if (fetcher->timer_set_)
    fetcher->timer_deadline_ =
        Clock::now() + std::chrono::milliseconds(timeout_ms);
  return 0;
}
