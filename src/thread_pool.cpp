#include "../include/thread_pool.h"

ThreadPool::ThreadPool(std::size_t num_threads, std::size_t max_queued)
    : max_queued_(max_queued) {

  // create worker threads
  for (std::size_t i{}; i < num_threads; ++i) {

    workers_.emplace_back([this] {
      while (true) {
        std::function<void()> task;

        {
          std::unique_lock<std::mutex> lock(task_queue_mutex_);

          // wait until there is work or shutdown signal
          task_cv_.wait(lock,
                        [this] { return !task_queue_.empty() || stopping_; });

          // exit if stopping and no remaining work
          if (stopping_ && task_queue_.empty()) {
            return;
          }

          // get next task
          task = std::move(task_queue_.front());
          task_queue_.pop();
        }

        space_cv_.notify_one();
        task();
      }
    });
  }
}

ThreadPool::~ThreadPool() { shutdown(); }

void ThreadPool::shutdown() {
  {
    std::unique_lock<std::mutex> lock(task_queue_mutex_);
    stopping_ = true;
  }

  // wake all threads so they can exit
  task_cv_.notify_all();

  // wait for all workers to finish
  for (auto &thread : workers_) {
    if (thread.joinable())
      thread.join();
  }
}

void ThreadPool::enqueue(std::function<void()> task) {
  {
    std::unique_lock<std::mutex> lock(task_queue_mutex_);

    // wait for a worker to free up a slot
    space_cv_.wait(lock,
                   [this] { return task_queue_.size() < max_queued_; });
    task_queue_.emplace(std::move(task)); // add task to queue
  }

  task_cv_.notify_one();
}
