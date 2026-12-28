#include "../include/page_fetch.h"
#include <iostream>

static std::size_t write_callback(void *contents, std::size_t size,
                                  std::size_t nmemb, void *userp) {

  std::size_t totalSize{size * nmemb};
  std::string *buffer{static_cast<std::string *>(userp)};

  buffer->append(static_cast<char *>(contents), totalSize); // add to buffer

  return totalSize;
}

void PageFetcher::configure(CURL *curl, const std::string &url,
                            std::string &body) {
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
  curl_easy_setopt(curl, CURLOPT_WRITEDATA, &body);

  // required for timeouts to be safe with multiple threads
  curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
}

bool PageFetcher::is_html_page(CURL *curl, CURLcode result,
                               const std::string &url) {
  long status{0};
  char *content_type{nullptr};
  curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
  curl_easy_getinfo(curl, CURLINFO_CONTENT_TYPE, &content_type);

  if (result != CURLE_OK) {
    std::cerr << "failed to fetch: " + url + " (" +
                     curl_easy_strerror(result) + ")\n";
    return false;
  }
  if (status != 200) {
    std::cerr << "skipped: " + url + " (HTTP " + std::to_string(status) +
                     ")\n";
    return false;
  }
  if (!content_type ||
      std::string{content_type}.find("text/html") == std::string::npos) {
    std::cerr << "skipped: " + url + " (not HTML)\n";
    return false;
  }
  return true;
}

std::string PageFetcher::fetch_page(const std::string &url) {
  std::string body;
  CURL *curl = curl_easy_init();
  if (!curl)
    return body;

  configure(curl, url, body);
  if (!is_html_page(curl, curl_easy_perform(curl), url))
    body.clear();

  curl_easy_cleanup(curl);
  return body;
}
