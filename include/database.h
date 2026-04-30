#pragma once

#include "html_parser.h"
#include <bsoncxx/builder/stream/document.hpp>
#include <cstdlib>
#include <iostream>
#include <mongocxx/client.hpp>
#include <mongocxx/uri.hpp>
#include <mutex>
#include <string>

class DatabaseConnection {
private:
  bool access;
  std::string uri_string;
  mongocxx::client client;
  mongocxx::collection collection;
  std::mutex m_mutex;

public:
  DatabaseConnection(bool enable_access);
  void connect();
  void insert_webpage(const HTMLParser::ParsedPage &page);
};
