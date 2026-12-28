#include "../include/async_fetcher.h"
#include "../include/crawled_set.h"
#include "../include/database.h"
#include "../include/html_parser.h"
#include "../include/queue.h"
#include "../include/thread_pool.h"
#include "../include/url_utils.h"
#include <atomic>
#include <chrono>
#include <fstream>
#include <iostream>
#include <mongocxx/instance.hpp>
#include <string>
#include <thread>

// pages being fetched or parsed at the same time
constexpr int MAX_IN_PROGRESS{256};

// polite default for sites we don't own
constexpr double DEFAULT_REQUESTS_PER_SECOND{5.0};

struct CurlGlobalGuard {
  CurlGlobalGuard() { curl_global_init(CURL_GLOBAL_ALL); }
  ~CurlGlobalGuard() { curl_global_cleanup(); }
};

int main(int argc, char *argv[]) {

  if (argc < 2 || argc > 4) {
    std::cerr << "Usage: " << argv[0] << " <number_of_pages> [seed_url] [requests_per_second]" << std::endl;
    return 1;
  }

  try {

    int max_pages{std::stoi(argv[1])};

    // validate range
    if (max_pages <= 0) {
      std::cerr << "ERROR: Page count must be positive." << std::endl;
      return 1;
    }

    if (max_pages > 50000) {
      std::cerr << "ERROR: Go smaller for now (limit 50000)." << std::endl;
      return 1;
    }

    double requests_per_second =
        argc == 4 ? std::stod(argv[3]) : DEFAULT_REQUESTS_PER_SECOND;
    if (!(requests_per_second >= 0)) {
      std::cerr << "ERROR: Requests per second can't be negative." << std::endl;
      return 1;
    }

    CurlGlobalGuard curlGuard;
    mongocxx::instance instance{};

    Queue<std::string> queue;
    CrawledSet crawl_set;
    DatabaseConnection db(true);

    db.connect();

    std::string seed{argc >= 3
                         ? argv[2]
                         : "https://en.wikipedia.org/wiki/Computer_science"};

    // stay on the seed's site
    const std::string allowed_host = URLUtils::get_host(seed);
    if (allowed_host.empty()) {
      std::cerr << "ERROR: Seed must be a http(s) URL." << std::endl;
      return 1;
    }

    queue.enqueue(seed);
    crawl_set.try_insert(seed);

    std::atomic<int> pages_crawled{0};
    std::atomic<int> in_progress{0}; // being fetched or parsed

    // worker task: parse, store, enqueue links
    auto process_page = [&](const std::string &url,
                            const std::string &html_content) {
      HTMLParser local_parser;

      if (!html_content.empty()) {
        // parse page content + extract links
        HTMLParser::ParsedPage parsed_data =
            local_parser.parse_HTML(url, html_content);

        db.insert_webpage(parsed_data); // store page in db

        // enqueue new links if not seen before
        for (const std::string &link : parsed_data.links) {
          if (!URLUtils::should_crawl(link, allowed_host))
            continue;

          if (crawl_set.try_insert(link)) {
            queue.enqueue(link);
          }
        }

        int current_count = ++pages_crawled;

        if (current_count <= max_pages) {
          std::string msg = "count: " + std::to_string(current_count) + " | " +
                            url + " -> " + parsed_data.title + '\n';
          std::cout << msg;
        }
      }
    };

    // declared before the pool, because workers call fetcher.wakeup()
    AsyncFetcher fetcher(MAX_IN_PROGRESS, requests_per_second);

    // room for every page in progress, so enqueue never blocks the network loop
    ThreadPool pool(8, MAX_IN_PROGRESS);
    std::atomic<bool> done{false};

    std::ofstream stats_file("crawler_stats.csv");
    stats_file << "seconds,crawled,queued,total_discovered\n";

    auto start_time = std::chrono::steady_clock::now();

    // log data for graphs
    std::thread monitor([&]() {
      while (!done) {
        auto now = std::chrono::steady_clock::now();
        auto elapsed =
            std::chrono::duration_cast<std::chrono::seconds>(now - start_time)
                .count();

        int crawled = pages_crawled.load();
        int total = crawl_set.get_size();
        int in_queue = total - crawled;

        stats_file << elapsed << "," << crawled << "," << in_queue << ","
                   << total << std::endl;

        std::this_thread::sleep_for(std::chrono::seconds(1));
      }
    });

    // main loop: start requests, then hand finished pages to the thread pool
    while (pages_crawled < max_pages) {
      // read this before the queue: a worker adds its links before finishing
      bool idle = in_progress.load() == 0;
      bool queue_empty{false};

      // never have more in progress than we still need
      while (in_progress < MAX_IN_PROGRESS &&
             pages_crawled + in_progress < max_pages && fetcher.can_start()) {
        std::string url;
        if (!queue.try_dequeue(url)) {
          queue_empty = true;
          break;
        }
        in_progress++;
        idle = false;
        fetcher.start(url);
      }

      if (idle && queue_empty) {
        std::cout << "\n[!] Frontier exhausted. Shutting down early."
                  << std::endl;
        break;
      }

      for (auto &page : fetcher.poll(std::chrono::milliseconds(100))) {
        pool.enqueue([page = std::move(page), &process_page, &in_progress,
                      &fetcher]() {
          process_page(page.url, page.html);
          in_progress--;
          fetcher.wakeup();
        });
      }
    }

    // let pages in progress finish before the final flush
    pool.shutdown();
    done = true;
    monitor.join();
    stats_file.close();
    db.flush();

    std::cout << "\n----------------CRAWLER STATS----------------\n";
    std::cout << "total unique urls: " << crawl_set.get_size() << '\n';
    std::cout << "queue size: " << queue.get_size() << '\n';
    std::cout << "pages crawled: " << pages_crawled.load() << '\n';

  } catch (const std::exception &e) {
    std::cerr << "CRASH: " << e.what() << std::endl;
    return 1;
  }

  return 0;
}
