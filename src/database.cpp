#include "../include/database.h"
#include <bsoncxx/builder/basic/document.hpp>
#include <bsoncxx/builder/basic/kvp.hpp>
#include <mongocxx/model/replace_one.hpp>

using bsoncxx::builder::basic::kvp;
using bsoncxx::builder::basic::make_document;

DatabaseConnection::DatabaseConnection(bool enable_access)
    : access_enabled_(enable_access) {}

void DatabaseConnection::connect() {
  if (!access_enabled_)
    return;

  // read uri from env or fallback to local
  const char *env_uri = std::getenv("MONGODB_URI");
  uri_string_ = env_uri ? env_uri : "mongodb://localhost:27017";

  // create client and select collection
  mongocxx::uri uri(uri_string_);
  client_ = mongocxx::client(uri);
  collection_ = client_["spyder_archive"]["webpages"];

  // one document per url, so crawling a page again updates it
  collection_.create_index(make_document(kvp("url", 1)),
                           make_document(kvp("unique", true)));

  std::cout << "Connected to MongoDB (existing pages are kept)\n";
}

// caller must hold buffer_mutex_
void DatabaseConnection::write_buffer() {
  auto bulk = collection_.create_bulk_write();

  for (const auto &doc : buffer_) {
    auto url = doc.view()["url"].get_string().value;
    mongocxx::model::replace_one upsert{make_document(kvp("url", url)),
                                        doc.view()};
    upsert.upsert(true);
    bulk.append(upsert);
  }

  bulk.execute();
  buffer_.clear();
}

void DatabaseConnection::insert_webpage(const HTMLParser::ParsedPage &page) {

  if (!access_enabled_)
    return;

  // build bson document
  auto doc = bsoncxx::builder::stream::document{}
             << "url" << page.url << "title" << page.title << "content"
             << page.content << bsoncxx::builder::stream::finalize;

  std::lock_guard<std::mutex> lock(buffer_mutex_);
  buffer_.push_back(std::move(doc));

  // batch insert to db when buffer is full
  if (buffer_.size() >= BATCH_SIZE) {
    write_buffer();
  }
}

void DatabaseConnection::flush() {

  std::lock_guard<std::mutex> lock(buffer_mutex_);

  // insert any remaining documents
  if (access_enabled_ && !buffer_.empty()) {
    write_buffer();
    std::cout << "flushed remaining pages to mongodb\n";
  }
}
