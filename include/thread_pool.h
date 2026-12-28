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
  std::condition_variable space_cv_;
  std::size_t max_queued_;
  bool stopping_{false};

public:
  // max_queued limits how many tasks can wait for a free worker
  ThreadPool(std::size_t num_threads = std::thread::hardware_concurrency(),
             std::size_t max_queued = 64);
  ~ThreadPool();

  // blocks while the task queue is full
  void enqueue(std::function<void()> task);

  // finishes all queued tasks, then stops the workers
  void shutdown();
};
