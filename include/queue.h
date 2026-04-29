#pragma once

#include <condition_variable>
#include <iostream>
#include <mutex>
#include <queue>

// thread safe queue
template <typename T>
class Queue
{
private:
    std::queue<T> m_queue;
    std::mutex m_mutex;
    std::condition_variable m_cond;
public:
    void enqueue(T url)
    {
        // acquire lock
        std::unique_lock<std::mutex> lock{m_mutex};
        
        m_queue.push(url);

        m_cond.notify_one();
    }

    T dequeue()
    {
        // acquire lock
        std::unique_lock<std::mutex> lock{m_mutex};

        // wait until queue is not empty
        m_cond.wait(lock, [this](){return !m_queue.empty(); });

        T popped_url = m_queue.front();
        m_queue.pop();
        
        return popped_url;
    }

    std::size_t get_size(){return m_queue.size(); }
};  