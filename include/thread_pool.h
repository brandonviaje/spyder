#pragma once

#include <condition_variable>
#include <functional>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

class ThreadPool {
private:
  std::vector<std::thread> workers_;
  std::queue<std::function<void()>> task_queue_;
  std::mutex task_queue_mutex_;
  std::condition_variable task_cv_;
  bool stopping_{false};

public:
  ThreadPool(std::size_t num_threads = std::thread::hardware_concurrency());
  ~ThreadPool();
  void enqueue(std::function<void()> task);
};
