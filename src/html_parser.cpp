#include "../include/html_parser.h"

// parse html into structured page data
HTMLParser::ParsedPage HTMLParser::parse_HTML(const std::string &url,
                                              const std::string &content) {
  ParsedPage page_data;

  // set source url
  page_data.url = url;

  GumboOutput *output{gumbo_parse(content.c_str())};
  traverse_dom(output->root, page_data, false, false);
  gumbo_destroy_output(&kGumboDefaultOptions, output);

  return page_data;
}

// recursively traverse dom and extract relevant data
void HTMLParser::traverse_dom(GumboNode *node, ParsedPage &data,
                              bool extract_text, bool in_boilerplate) {

  // handle text nodes
  if (node->type == GUMBO_NODE_TEXT) {

    // extract if allowed and within size limit
    if (extract_text && data.content.size() < 2000) {
      std::string text = node->v.text.text;

      // skip whitespace text
      if (text.find_first_not_of(" \t\n\r") != std::string::npos) {
        data.content += text + " ";
      }
    }

    return;
  }

  // skip non-element nodes
  if (node->type != GUMBO_NODE_ELEMENT) {
    return;
  }

  // skip script and style content
  if (node->v.element.tag == GUMBO_TAG_SCRIPT ||
      node->v.element.tag == GUMBO_TAG_STYLE) {
    return;
  }

  // track whether current node is part of boilerplate
  bool is_boilerplate_node{in_boilerplate};

  // detect boilerplate regions
  if (!is_boilerplate_node) {

    // structural boilerplate tags
    if (node->v.element.tag == GUMBO_TAG_NAV ||
        node->v.element.tag == GUMBO_TAG_HEADER ||
        node->v.element.tag == GUMBO_TAG_FOOTER ||
        node->v.element.tag == GUMBO_TAG_ASIDE) {
      is_boilerplate_node = true;
    }

    // check id/class attributes for boilerplate indicators
    if (node->v.element.tag != GUMBO_TAG_HTML &&
        node->v.element.tag != GUMBO_TAG_BODY &&
        node->v.element.tag != GUMBO_TAG_MAIN) {

      // helper to match common boilerplate keywords
      auto is_boilerplate = [](const std::string &val) {
        std::string lower_val = val;
        for (char &c : lower_val)
          c = std::tolower(c);

        return (lower_val.find("nav") != std::string::npos ||
                lower_val.find("menu") != std::string::npos ||
                lower_val.find("sidebar") != std::string::npos ||
                lower_val.find("footer") != std::string::npos ||
                lower_val.find("header") != std::string::npos ||
                lower_val.find("toc") != std::string::npos ||
                lower_val.find("language") != std::string::npos ||
                lower_val.find("jump") != std::string::npos ||
                lower_val.find("editsection") != std::string::npos ||
                lower_val.find("cookie") != std::string::npos);
      };

      // check id attribute
      GumboAttribute *id_attr =
          gumbo_get_attribute(&node->v.element.attributes, "id");
      if (id_attr && is_boilerplate(id_attr->value)) {
        is_boilerplate_node = true;
      }

      // check class attribute
      GumboAttribute *class_attr =
          gumbo_get_attribute(&node->v.element.attributes, "class");
      if (class_attr && is_boilerplate(class_attr->value)) {
        is_boilerplate_node = true;
      }
    }
  }

  // determine whether to extract text at this node
  bool should_extract_text{extract_text};

  if (is_boilerplate_node) {
    should_extract_text = false;
  } else if (node->v.element.tag == GUMBO_TAG_P ||
             node->v.element.tag == GUMBO_TAG_LI ||
             node->v.element.tag == GUMBO_TAG_H1 ||
             node->v.element.tag == GUMBO_TAG_H2 ||
             node->v.element.tag == GUMBO_TAG_H3) {
    should_extract_text = true;
  }

  // extract page title
  if (node->v.element.tag == GUMBO_TAG_TITLE) {
    if (node->v.element.children.length > 0) {
      GumboNode *title_text =
          static_cast<GumboNode *>(node->v.element.children.data[0]);

      if (title_text->type == GUMBO_NODE_TEXT) {
        data.title = title_text->v.text.text;
      }
    }
    return;
  }

  // extract links from anchor tags
  if (node->v.element.tag == GUMBO_TAG_A) {
    GumboAttribute *href =
        gumbo_get_attribute(&node->v.element.attributes, "href");

    if (href) {
      std::string clean_url = URLUtils::normalize_url(data.url, href->value);

      // store valid links
      if (!clean_url.empty()) {
        data.links.push_back(clean_url);
      }
    }
  }

  // recurse further
  GumboVector *children{&node->v.element.children};

  for (unsigned int i{}; i < children->length; ++i) {
    traverse_dom(static_cast<GumboNode *>(children->data[i]), data,
                 should_extract_text, is_boilerplate_node);
  }
}
