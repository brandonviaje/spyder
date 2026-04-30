#pragma once

#include "crawled_set.h"
#include "queue.h"
#include "url_utils.h"
#include <gumbo.h>
#include <iostream>
#include <string>
#include <vector>

class HTMLParser {
public:
  struct ParsedPage {
    std::string url;
    std::string title;
    std::string content;
    std::vector<std::string> links;
  };

  ParsedPage parse_HTML(const std::string &url, const std::string &content);
  void traverse_dom(GumboNode *node, ParsedPage &data,
                    bool extract_text = false, bool in_boilerplate = false);
};
