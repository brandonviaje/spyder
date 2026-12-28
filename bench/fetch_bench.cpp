// Compares blocking and async fetching against bench/server.py.
// Usage: fetch_bench <base_url> <blocking|async> <threads or connections> <pages>
#include "../include/async_fetcher.h"
#include "../include/page_fetch.h"
#include <atomic>
#include <chrono>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

int main(int argc, char *argv[]) {
  if (argc != 5) {
    std::cerr << "Usage: " << argv[0]
              << " <base_url> <blocking|async> <threads or connections> "
                 "<pages>\n";
    return 1;
  }
  const std::string base{argv[1]}, mode{argv[2]};
  const int parallel{std::stoi(argv[3])}, pages{std::stoi(argv[4])};
  auto url = [&](int i) { return base + "/wiki/P" + std::to_string(i); };

  curl_global_init(CURL_GLOBAL_ALL);
  std::atomic<int> ok{0};
  auto start = std::chrono::steady_clock::now();

  if (mode == "blocking") {
    std::atomic<int> next{0};
    std::vector<std::thread> threads;
    for (int t{}; t < parallel; ++t) {
      threads.emplace_back([&] {
        PageFetcher fetcher;
        for (int i; (i = next++) < pages;)
          ok += !fetcher.fetch_page(url(i)).empty();
      });
    }
    for (auto &thread : threads)
      thread.join();
  } else {
    AsyncFetcher fetcher(parallel, 0);
    int next{0}, finished{0};
    while (finished < pages) {
      while (next < pages && fetcher.can_start())
        fetcher.start(url(next++));
      for (auto &page : fetcher.poll(std::chrono::milliseconds(100))) {
        ok += !page.html.empty();
        finished++;
      }
    }
  }

  std::chrono::duration<double> seconds =
      std::chrono::steady_clock::now() - start;
  std::cout << mode << " x" << parallel << ": " << ok << "/" << pages
            << " pages in " << seconds.count() << " s = "
            << pages / seconds.count() << " pages/s\n";
  curl_global_cleanup();
  return ok == pages ? 0 : 1;
}
