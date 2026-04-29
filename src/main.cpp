#include "../include/queue.h"
#include "../include/page_fetch.h"
#include <iostream>
#include <string>

struct CurlGlobalGuard 
{
    CurlGlobalGuard() { curl_global_init(CURL_GLOBAL_ALL); }
    ~CurlGlobalGuard() { curl_global_cleanup(); }
};

int main()
{
    CurlGlobalGuard curlGuard;
    PageFetcher page_fetcher;
    Queue<std::string> queue;
    CrawledSet crawl_set;

    std::string seed {"https://www.cc.gatech.edu/"};

    std::cout << "Wagwan World" << '\n';
    queue.enqueue(seed); // add seed url to queue
    page_fetcher.fetch_page(seed);

    return 0;
}
