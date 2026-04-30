#pragma once
#include <string>

namespace URLUtils {
std::string normalize_url(const std::string &base_url,
                          const std::string &extracted_href);
} // namespace URLUtils
