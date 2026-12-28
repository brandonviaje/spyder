#pragma once

#include <chrono>
#include <cstddef>
#include <curl/curl.h>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

// Fetches many pages at once on a single thread, using epoll and curl_multi
class AsyncFetcher {
public:
  struct Result {
    std::string url;
    std::string html; // empty if fetch failed or wasn't an HTML page
  };

  // requests_per_second = 0 means no limit: only use that on your own server
  AsyncFetcher(std::size_t max_active, double requests_per_second);
  ~AsyncFetcher();
  AsyncFetcher(const AsyncFetcher &) = delete;
  AsyncFetcher &operator=(const AsyncFetcher &) = delete;

  // true if theres a free slot and rate limit allows another request
  bool can_start() const;
  void start(const std::string &url);

  // waits up to max_wait for network activity, then returns finished pages
  std::vector<Result> poll(std::chrono::milliseconds max_wait);

  // makes a waiting poll() return early
  void wakeup();

private:
  using Clock = std::chrono::steady_clock;

  struct Request {
    std::string url;
    std::string body;
  };

  static int on_socket(CURL *easy, curl_socket_t socket, int action, void *self,
                       void *socket_data);
  static int on_timer(CURLM *multi, long timeout_ms, void *self);
  std::vector<Result> collect_finished();

  CURLM *multi_{nullptr};
  int epoll_fd_{-1};
  int wakeup_fd_{-1};

  std::size_t max_active_;
  std::unordered_map<CURL *, std::unique_ptr<Request>> active_;
  std::vector<CURL *> idle_handles_;

  // when curl next needs to be called, even without network activity
  bool timer_set_{false};
  Clock::time_point timer_deadline_;

  Clock::duration request_interval_{};
  Clock::time_point next_request_{};
};
