#include "thread_pool.h"
#include <stdexcept>

ThreadPool::ThreadPool(size_t num_threads)
    : stop_(false), pending_tasks_(0) {
    threads_.reserve(num_threads);
    
    for (size_t i = 0; i < num_threads; ++i) {
        threads_.emplace_back(&ThreadPool::worker, this);
    }
}

ThreadPool::~ThreadPool() {
    {
        std::unique_lock<std::mutex> lock(queue_mutex_);
        stop_ = true;
    }
    
    condition_.notify_all();
    
    for (std::thread& worker : threads_) {
        worker.join();
    }
}

void ThreadPool::worker() {
    while (true) {
        std::function<void()> task;
        
        {
            std::unique_lock<std::mutex> lock(queue_mutex_);
            condition_.wait(lock, [this] {
                return stop_ || !tasks_.empty();
            });
            
            if (stop_ && tasks_.empty()) {
                return;
            }
            
            task = std::move(tasks_.front());
            tasks_.pop();
        }
        
        task();
        pending_tasks_--;
    }
}

void ThreadPool::waitAll() {
    while (pending_tasks_.load() > 0) {
        std::this_thread::yield();
    }
}

size_t ThreadPool::getPendingCount() const {
    return pending_tasks_.load();
}

