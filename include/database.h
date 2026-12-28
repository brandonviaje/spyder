#pragma once

#include "html_parser.h"
#include <bsoncxx/builder/stream/document.hpp>
#include <cstdlib>
#include <iostream>
#include <mongocxx/client.hpp>
#include <mongocxx/uri.hpp>
#include <mutex>
#include <string>
#include <vector>

class DatabaseConnection {
private:
  bool access_enabled_;
  std::string uri_string_;
  mongocxx::client client_;
  mongocxx::collection collection_;
  std::mutex buffer_mutex_;
  std::vector<bsoncxx::document::value> buffer_;
  const std::size_t BATCH_SIZE{50};

  void write_buffer();

public:
  DatabaseConnection(bool enable_access);
  void connect();
  void insert_webpage(const HTMLParser::ParsedPage &page);
  void flush();
};
