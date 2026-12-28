#pragma once
#include <string>

namespace URLUtils {
std::string normalize_url(const std::string &base_url,
                          const std::string &extracted_href);

// lowercase host of a http(s) url, or an empty string if it isn't one
std::string get_host(const std::string &url);

// true if the url is on allowed_host and isn't an admin, talk, or dynamic page
bool should_crawl(const std::string &url, const std::string &allowed_host);
} // namespace URLUtils
