#include "../include/html_parser.h"

// parse HTML
HTMLParser::ParsedPage HTMLParser::parse_HTML(const std::string &url,
                                              const std::string &content) {
  ParsedPage page_data;
  page_data.url = url; // set page data to curr url

  std::vector<std::string> links;

  GumboOutput *output{gumbo_parse(content.c_str())};
  traverse_dom(output->root, page_data);

  gumbo_destroy_output(&kGumboDefaultOptions, output);

  return page_data;
}

// traverse dom and extract HTML tags
void HTMLParser::traverse_dom(GumboNode *node, ParsedPage &data) {

  // extract text
  if (node->type == GUMBO_NODE_TEXT) {

    if (data.content.size() < 2000) {
      data.content += std::string(node->v.text.text) + " ";
    }

    return;
  }

  // return if not an html tag
  if (node->type != GUMBO_NODE_ELEMENT) {
    return;
  }

  // return if <script> or <style> tag
  if (node->v.element.tag == GUMBO_TAG_SCRIPT ||
      node->v.element.tag == GUMBO_TAG_STYLE) {
    return;
  }

  // extract title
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

  // extract href links
  if (node->v.element.tag == GUMBO_TAG_A) {

    GumboAttribute *href =
        gumbo_get_attribute(&node->v.element.attributes, "href");

    if (href) {

      std::string clean_url = URLUtils::normalize_url(data.url, href->value);

      // save if normalization url succeeds
      if (!clean_url.empty()) {
        data.links.push_back(clean_url);
      }
    }
  }

  // recurse further
  GumboVector *children{&node->v.element.children};

  for (unsigned int i{}; i < children->length; ++i) {
    traverse_dom(static_cast<GumboNode *>(children->data[i]), data);
  }
}
