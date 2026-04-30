#include "../include/database.h"

DatabaseConnection::DatabaseConnection(bool enable_access)
    : access(enable_access) {}

void DatabaseConnection::connect() {
  if (access) {

    const char *env_uri = std::getenv("MONGODB_URI");
    uri_string = env_uri ? env_uri : "mongodb://localhost:27017";

    // connect client using URI
    mongocxx::uri uri(uri_string);
    client = mongocxx::client(uri);

    collection = client["spyder_archive"]["webpages"];

    // delete all existing documents
    auto filter = bsoncxx::builder::stream::document{}
                  << bsoncxx::builder::stream::finalize;

    collection.delete_many(filter.view());

    std::cout << "Connected to MongoDB and cleared old webpages." << std::endl;
  }
}

void DatabaseConnection::insert_webpage(const HTMLParser::ParsedPage &page) {
  std::lock_guard<std::mutex> lock(m_mutex);

  // build BSON Document
  if (access) {

    auto doc_value{bsoncxx::builder::stream::document{}
                   << "url" << page.url << "title" << page.title << "content"
                   << page.content << bsoncxx::builder::stream::finalize};

    collection.insert_one(doc_value.view());
  }
}
