#include "../include/page_fetch.h"

static std::size_t write_callback(void *contents, std::size_t size,
                                  std::size_t nmemb, void *userp) {

  std::size_t totalSize{size * nmemb};
  std::string *buffer{static_cast<std::string *>(userp)};

  buffer->append(static_cast<char *>(contents), totalSize); // add to buffer

  return totalSize;
}

std::string PageFetcher::fetch_page(std::string url) {
  CURL *curl;
  std::string response_data;
  curl = curl_easy_init();

  if (curl) {
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());

    // follow redirects
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_MAXREDIRS, 5L);

    // set connection and overall timeouts
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 5L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);

    // set user agent to identify crawler
    curl_easy_setopt(
        curl, CURLOPT_USERAGENT,
        "Mozilla/5.0 (compatible; SpyderBot/1.0; +github.com/brandonviaje)");

    // set write callback to capture response body
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response_data);

    // http GET
    if (curl_easy_perform(curl) != CURLE_OK) {
      std::cerr << "failed to fetch: " << url << std::endl;
    }

    curl_easy_cleanup(curl);
  }

  return response_data;
}
