#pragma once

#include "crawled_set.h"
#include <curl/curl.h>
#include <stdio.h>
#include <string>

class PageFetcher {
public:
  // returns the page, or an empty string if it is not a successful HTML page
  std::string fetch_page(const std::string &url);
};
