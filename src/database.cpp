#include "../include/database.h"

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

  // clear existing documents
  auto filter = bsoncxx::builder::stream::document{}
                << bsoncxx::builder::stream::finalize;

  collection_.delete_many(filter.view());

  std::cout << "Connected to MongoDB and cleared old webpages\n";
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
    collection_.insert_many(buffer_);
    buffer_.clear();
  }
}

void DatabaseConnection::flush() {

  std::lock_guard<std::mutex> lock(buffer_mutex_);

  // insert any remaining documents
  if (access_enabled_ && !buffer_.empty()) {
    collection_.insert_many(buffer_);
    buffer_.clear();
    std::cout << "flushed remaining pages to mongodb\n";
  }
}
