#pragma once

#include <curl/curl.h>
#include <string>

// Fetches one page at a time, blocking until it's done
class PageFetcher {
public:
  // returns page, or empty string if not successful HTML page
  std::string fetch_page(const std::string &url);

  // request settings shared with AsyncFetcher
  static void configure(CURL *curl, const std::string &url, std::string &body);

  // true if finished request return HTTP 200 and HTML
  static bool is_html_page(CURL *curl, CURLcode result,
                           const std::string &url);
};
