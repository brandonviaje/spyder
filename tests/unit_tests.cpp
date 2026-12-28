#include "../include/crawled_set.h"
#include "../include/queue.h"
#include "../include/thread_pool.h"
#include "../include/url_utils.h"
#include <atomic>
#include <chrono>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

static int failures{0};

#define CHECK(cond)                                                            \
  do {                                                                         \
    if (!(cond)) {                                                             \
      std::cerr << "FAILED line " << __LINE__ << ": " << #cond << '\n';        \
      failures++;                                                              \
    }                                                                          \
  } while (0)

void test_normalize_url() {
  const std::string base{"https://en.wikipedia.org/wiki/A"};
  CHECK(URLUtils::normalize_url(base, "/wiki/B") ==
        "https://en.wikipedia.org/wiki/B");
  CHECK(URLUtils::normalize_url(base, "/wiki/B#History") ==
        "https://en.wikipedia.org/wiki/B");
}

void test_should_crawl() {
  const std::string host{"en.wikipedia.org"};
  CHECK(URLUtils::should_crawl("https://en.wikipedia.org/wiki/Compiler", host));
  CHECK(URLUtils::should_crawl("https://EN.wikipedia.org/wiki/Compiler", host));

  // other sites, including ones that only look similar
  CHECK(!URLUtils::should_crawl("https://meta.wikimedia.org/wiki/Main", host));
  CHECK(!URLUtils::should_crawl("https://en.wikipedia.org.evil.com/", host));
  CHECK(!URLUtils::should_crawl("mailto:someone@en.wikipedia.org", host));

  // admin and talk pages
  CHECK(!URLUtils::should_crawl("https://en.wikipedia.org/wiki/Talk:C", host));
  CHECK(!URLUtils::should_crawl("https://en.wikipedia.org/wiki/User_talk:X",
                                host));
  CHECK(!URLUtils::should_crawl("https://en.wikipedia.org/w/index.php", host));
}

void test_crawled_set() {
  CrawledSet set;
  CHECK(set.try_insert("a"));
  CHECK(!set.try_insert("a"));
  CHECK(set.get_size() == 1);
}

// run with ThreadSanitizer to catch unlocked reads
void test_queue_is_thread_safe() {
  Queue<int> queue;
  // use the sizes so the compiler can't drop the reads
  std::atomic<std::size_t> total{0};
  std::vector<std::thread> threads;
  for (int t{}; t < 4; ++t) {
    threads.emplace_back([&] {
      for (int i{}; i < 1000; ++i) {
        queue.enqueue(i);
        total += queue.get_size();
      }
    });
  }
  for (auto &thread : threads)
    thread.join();
  CHECK(queue.get_size() == 4000);
  CHECK(total > 0);
}

void test_thread_pool_is_bounded() {
  std::atomic<int> added{0};
  std::atomic<int> finished{0};
  std::atomic<bool> release{false};
  ThreadPool pool(1, 2);

  std::thread producer([&] {
    for (int i{}; i < 10; ++i) {
      pool.enqueue([&] {
        while (!release)
          std::this_thread::sleep_for(std::chrono::milliseconds(1));
        finished++;
      });
      added++;
    }
  });

  // 1 running + 2 waiting, then the producer has to block
  std::this_thread::sleep_for(std::chrono::milliseconds(200));
  CHECK(added == 3);

  release = true;
  producer.join();
  pool.shutdown();
  CHECK(finished == 10);
}

int main() {
  test_normalize_url();
  test_should_crawl();
  test_crawled_set();
  test_queue_is_thread_safe();
  test_thread_pool_is_bounded();

  if (failures == 0)
    std::cout << "all tests passed\n";
  return failures == 0 ? 0 : 1;
}
