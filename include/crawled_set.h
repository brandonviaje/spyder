#pragma once

#include <iostream>
#include <mutex>
#include <string_view>
#include <unordered_set>

// thread-safe set
class CrawledSet
{
private:
    std::mutex m_mutex;
    std::unordered_set<std::size_t> m_visited;

public:
    bool try_insert(std::string_view url);
    bool contains(std::string_view url);
    int get_size();
    std::size_t hash_url(std::string_view url) const;
};