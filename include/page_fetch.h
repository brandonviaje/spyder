#pragma once

#include "crawled_set.h"
#include <curl/curl.h>
#include <string>
#include <stdio.h>

class PageFetcher
{
public:
    std::string fetch_page(std::string url);
};