#pragma once

#include "crawled_set.h"
#include <curl/curl.h>
#include <stdio.h>
#include <string>

class PageFetcher {
public:
  std::string fetch_page(std::string url);
};
