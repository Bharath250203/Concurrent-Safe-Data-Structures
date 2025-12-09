#pragma once

#include <unordered_map>
#include <vector>
#include <memory>
#include <mutex>
#include <atomic>
#include <shared_mutex>
#include <functional>
#include <cstddef>
#include <string>

template<typename Key, typename Value>
class ConcurrentHashMap {
public:
    explicit ConcurrentHashMap(size_t bucket_count = 64);
    ~ConcurrentHashMap() = default;
    
    // Non-copyable
    ConcurrentHashMap(const ConcurrentHashMap&) = delete;
    ConcurrentHashMap& operator=(const ConcurrentHashMap&) = delete;
    
    // Thread-safe operations
    bool put(const Key& key, const Value& value);
    bool get(const Key& key, Value& value) const;
    bool remove(const Key& key);
    bool contains(const Key& key) const;
    
    // Size operations (approximate, lock-free)
    size_t size() const;
    bool empty() const;
    
    // Clear all entries
    void clear();
    
    // Performance metrics
    size_t getBucketCount() const { return buckets_.size(); }
    double getLoadFactor() const;

private:
    // Implementation details
    struct Bucket {
        std::shared_mutex mutex_;  // Read-write lock for fine-grained control
        std::unordered_map<Key, Value> map_;
        
        Bucket() = default;
        // Non-copyable, non-movable (mutex cannot be copied/moved)
        Bucket(const Bucket&) = delete;
        Bucket& operator=(const Bucket&) = delete;
        Bucket(Bucket&&) = delete;
        Bucket& operator=(Bucket&&) = delete;
    };
    
    // Use unique_ptr since Bucket contains non-movable mutex
    std::vector<std::unique_ptr<Bucket>> buckets_;
    std::atomic<size_t> size_;
    
    // Hash function for key distribution
    size_t hashKey(const Key& key) const;
    
    // Get bucket index (cache-efficient)
    size_t getBucketIndex(const Key& key) const;
    
    // Optimistic read (lock-free attempt)
    bool tryGetLockFree(const Key& key, Value& value) const;
};

// Template implementation (inline for header-only or separate .cpp)
#include "concurrent_hash_map_impl.h"

