#include "../include/url_utils.h"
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

} // namespace URLUtils
