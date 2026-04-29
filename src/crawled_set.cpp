#include "../include/crawled_set.h"

bool CrawledSet::contains(std::string_view url)
{
    std::lock_guard<std::mutex> lock{m_mutex};
    return m_visited.count(hash_url(url)) > 0;
}

int CrawledSet::get_size() 
{
    std::lock_guard<std::mutex> lock{m_mutex};
    return static_cast<int>(m_visited.size());
}

std::size_t CrawledSet::hash_url(std::string_view url) const 
{
    return std::hash<std::string_view>{}(url);
}

bool CrawledSet::try_insert(std::string_view url) 
{
    std::lock_guard<std::mutex> lock{m_mutex};
    auto [iter, inserted] = m_visited.insert(hash_url(url));
    return inserted; 
}
