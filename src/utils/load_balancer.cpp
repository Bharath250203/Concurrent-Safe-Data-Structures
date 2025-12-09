#include "load_balancer.h"
#include <algorithm>
#include <limits>
#include <memory>

LoadBalancer::LoadBalancer(size_t num_workers)
    : num_workers_(num_workers), round_robin_counter_(0), total_load_(0) {
    worker_loads_.reserve(num_workers);
    for (size_t i = 0; i < num_workers; ++i) {
        worker_loads_.push_back(std::make_unique<std::atomic<size_t>>(0));
    }
}

size_t LoadBalancer::getNextWorker() {
    // Round-robin with atomic counter (cache-efficient)
    return round_robin_counter_.fetch_add(1, std::memory_order_relaxed) % num_workers_;
}

size_t LoadBalancer::getWorkerForHash(size_t hash) const {
    // Consistent hashing for load distribution
    return hash % num_workers_;
}

void LoadBalancer::updateLoad(size_t worker_id, size_t load) {
    if (worker_id < num_workers_) {
        size_t old_load = worker_loads_[worker_id]->load(std::memory_order_relaxed);
        worker_loads_[worker_id]->store(load, std::memory_order_relaxed);
        
        // Update total load
        total_load_.fetch_add(load - old_load, std::memory_order_relaxed);
    }
}

size_t LoadBalancer::getLeastLoadedWorker() const {
    size_t min_load = std::numeric_limits<size_t>::max();
    size_t min_worker = 0;
    
    // Find worker with minimum load (cache-efficient scan)
    for (size_t i = 0; i < num_workers_; ++i) {
        size_t load = worker_loads_[i]->load(std::memory_order_acquire);
        if (load < min_load) {
            min_load = load;
            min_worker = i;
        }
    }
    
    return min_worker;
}

