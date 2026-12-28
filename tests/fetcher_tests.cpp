#include "../include/async_fetcher.h"
#include <arpa/inet.h>
#include <atomic>
#include <chrono>
#include <iostream>
#include <map>
#include <string>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>
#include <vector>

using Clock = std::chrono::steady_clock;
static int failures{0};

#define CHECK(cond)                                                            \
  do {                                                                         \
    if (!(cond)) {                                                             \
      std::cerr << "FAILED line " << __LINE__ << ": " << #cond << '\n';        \
      failures++;                                                              \
    }                                                                          \
  } while (0)

// tiny local server: every response takes 100 ms
class TestServer {
public:
  TestServer() {
    listen_fd_ = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    socklen_t length = sizeof(address);
    if (bind(listen_fd_, reinterpret_cast<sockaddr *>(&address), length) != 0 ||
        listen(listen_fd_, 128) != 0 ||
        getsockname(listen_fd_, reinterpret_cast<sockaddr *>(&address),
                    &length) != 0) {
      std::cerr << "could not start test server\n";
      std::exit(1);
    }
    base_url = "http://127.0.0.1:" + std::to_string(ntohs(address.sin_port));
    acceptor_ = std::thread([this] {
      int client;
      while ((client = accept(listen_fd_, nullptr, nullptr)) >= 0)
        handlers_.emplace_back(serve, client);
    });
  }

  ~TestServer() {
    shutdown(listen_fd_, SHUT_RDWR);
    acceptor_.join();
    for (auto &handler : handlers_)
      handler.join();
    close(listen_fd_);
  }

  std::string base_url;

private:
  static void serve(int client) {
    char buffer[4096];
    ssize_t size = read(client, buffer, sizeof(buffer));
    std::string request(buffer, size > 0 ? size : 0);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    std::string status = "200 OK", type = "text/html", body = "<p>hello</p>";
    if (request.find("GET /missing") == 0)
      status = "404 Not Found";
    if (request.find("GET /pdf") == 0)
      type = "application/pdf";
    std::string response = "HTTP/1.1 " + status + "\r\nContent-Type: " + type +
                           "\r\nContent-Length: " +
                           std::to_string(body.size()) +
                           "\r\nConnection: close\r\n\r\n" + body;
    [[maybe_unused]] ssize_t sent =
        send(client, response.data(), response.size(), MSG_NOSIGNAL);
    close(client);
  }

  int listen_fd_;
  std::thread acceptor_;
  std::vector<std::thread> handlers_;
};

// fetches every url and returns url -> html
std::map<std::string, std::string> fetch_all(AsyncFetcher &fetcher,
                                             std::vector<std::string> urls) {
  std::map<std::string, std::string> pages;
  std::size_t next{0};
  auto give_up = Clock::now() + std::chrono::seconds(10);
  while (pages.size() < urls.size() && Clock::now() < give_up) {
    while (next < urls.size() && fetcher.can_start())
      fetcher.start(urls[next++]);
    for (auto &page : fetcher.poll(std::chrono::milliseconds(100)))
      pages[page.url] = page.html;
  }
  return pages;
}

long long elapsed_ms(Clock::time_point start) {
  return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() -
                                                               start)
      .count();
}

void test_only_returns_html(const std::string &base) {
  AsyncFetcher fetcher(10, 0);
  auto pages = fetch_all(fetcher, {base + "/ok", base + "/missing",
                                   base + "/pdf", "http://127.0.0.1:1/"});
  CHECK(pages.size() == 4);
  CHECK(pages[base + "/ok"] == "<p>hello</p>");
  CHECK(pages[base + "/missing"].empty());
  CHECK(pages[base + "/pdf"].empty());
  CHECK(pages["http://127.0.0.1:1/"].empty());
}

void test_fetches_run_at_the_same_time(const std::string &base) {
  AsyncFetcher fetcher(20, 0);
  std::vector<std::string> urls;
  for (int i{}; i < 20; ++i)
    urls.push_back(base + "/" + std::to_string(i));

  auto start = Clock::now();
  CHECK(fetch_all(fetcher, urls).size() == 20);
  CHECK(elapsed_ms(start) < 1000); // one at a time would take 2000 ms
}

void test_rate_limit(const std::string &base) {
  AsyncFetcher fetcher(20, 20); // 20 per second = 50 ms apart
  std::vector<std::string> urls;
  for (int i{}; i < 11; ++i)
    urls.push_back(base + "/" + std::to_string(i));

  auto start = Clock::now();
  CHECK(fetch_all(fetcher, urls).size() == 11);
  CHECK(elapsed_ms(start) >= 500);
}

void test_wakeup() {
  AsyncFetcher fetcher(1, 0);
  std::thread waker([&fetcher] {
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    fetcher.wakeup();
  });
  auto start = Clock::now();
  fetcher.poll(std::chrono::milliseconds(5000));
  CHECK(elapsed_ms(start) < 2000);
  waker.join();
}

void test_destroyed_while_fetching(const std::string &base) {
  AsyncFetcher fetcher(5, 0);
  for (int i{}; i < 5; ++i)
    fetcher.start(base + "/" + std::to_string(i));
  fetcher.poll(std::chrono::milliseconds(10));
}

int main() {
  curl_global_init(CURL_GLOBAL_ALL);
  {
    TestServer server;
    test_only_returns_html(server.base_url);
    test_fetches_run_at_the_same_time(server.base_url);
    test_rate_limit(server.base_url);
    test_wakeup();
    test_destroyed_while_fetching(server.base_url);
  }
  curl_global_cleanup();

  if (failures == 0)
    std::cout << "all tests passed\n";
  return failures == 0 ? 0 : 1;
}
