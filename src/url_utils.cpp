#include "../include/url_utils.h"
#include <algorithm>
#include <cctype>
#include <curl/curl.h>

namespace URLUtils {

std::string normalize_url(const std::string &base_url,
                          const std::string &input_href) {

  CURLU *url_handle = curl_url();

  if (!url_handle)
    return "";

  std::string normalized_url;

  // set the base URL
  CURLUcode curl_status =
      curl_url_set(url_handle, CURLUPART_URL, base_url.c_str(), 0);

  if (curl_status == CURLUE_OK) {

    // apply extracted link
    curl_status =
        curl_url_set(url_handle, CURLUPART_URL, input_href.c_str(), 0);

    if (curl_status == CURLUE_OK) {

      // strip fragments (#)
      curl_url_set(url_handle, CURLUPART_FRAGMENT, NULL, 0);

      // get final URL
      char *resolved_url{nullptr};

      curl_status = curl_url_get(url_handle, CURLUPART_URL, &resolved_url, 0);

      if (curl_status == CURLUE_OK) {
        normalized_url = std::string{resolved_url};
        curl_free(resolved_url);
      }
    }
  }

  curl_url_cleanup(url_handle);
  return normalized_url;
}

std::string get_host(const std::string &url) {
  CURLU *url_handle = curl_url();
  if (!url_handle)
    return "";

  std::string host;
  char *scheme_part{nullptr};
  char *host_part{nullptr};

  if (curl_url_set(url_handle, CURLUPART_URL, url.c_str(), 0) == CURLUE_OK &&
      curl_url_get(url_handle, CURLUPART_SCHEME, &scheme_part, 0) ==
          CURLUE_OK &&
      curl_url_get(url_handle, CURLUPART_HOST, &host_part, 0) == CURLUE_OK) {
    std::string scheme{scheme_part};
    if (scheme == "http" || scheme == "https")
      host = host_part;
  }

  curl_free(scheme_part);
  curl_free(host_part);
  curl_url_cleanup(url_handle);

  std::transform(host.begin(), host.end(), host.begin(),
                 [](unsigned char c) { return std::tolower(c); });
  return host;
}

bool should_crawl(const std::string &url, const std::string &allowed_host) {
  // wikipedia filter: skip admin, talk, and dynamic pages
  static const char *const blocked[] = {
      "/w/",   "/api/",     "Special:", "Wikipedia:", "Help:",
      "File:", "Category:", "Talk:",    "_talk:",     "User:",
      "Portal:", "Template:"};

  for (const char *pattern : blocked) {
    if (url.find(pattern) != std::string::npos)
      return false;
  }

  std::string host = get_host(url);
  return !host.empty() && host == allowed_host;
}

} // namespace URLUtils
