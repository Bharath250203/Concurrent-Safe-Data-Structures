#pragma once

#include <vector>
#include <atomic>
#include <cstddef>

class LoadBalancer {
public:
    explicit LoadBalancer(size_t num_workers);
    
    // Get next worker index (round-robin with atomic counter)
    size_t getNextWorker();
    
    // Get worker index based on hash (for consistent assignment)
    size_t getWorkerForHash(size_t hash) const;
    
    // Update worker load (for dynamic balancing)
    void updateLoad(size_t worker_id, size_t load);
    
    // Get least loaded worker
    size_t getLeastLoadedWorker() const;
    
    size_t getWorkerCount() const { return num_workers_; }

private:
    size_t num_workers_;
    std::atomic<size_t> round_robin_counter_;
    // Use unique_ptr since atomic is not copyable/movable
    std::vector<std::unique_ptr<std::atomic<size_t>>> worker_loads_;
    
    // Cache-efficient: align to cache line
    alignas(64) std::atomic<size_t> total_load_;
};

