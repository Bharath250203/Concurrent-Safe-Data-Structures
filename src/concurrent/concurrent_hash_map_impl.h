// Template implementation for ConcurrentHashMap
#ifndef CONCURRENT_HASH_MAP_IMPL_H
#define CONCURRENT_HASH_MAP_IMPL_H

#include "concurrent_hash_map.h"
#include <algorithm>
#include <cmath>

template<typename Key, typename Value>
ConcurrentHashMap<Key, Value>::ConcurrentHashMap(size_t bucket_count) {
    // Ensure bucket count is power of 2 for efficient modulo
    size_t actual_count = 1;
    while (actual_count < bucket_count) {
        actual_count <<= 1;
    }
    buckets_.reserve(actual_count);
    for (size_t i = 0; i < actual_count; ++i) {
        buckets_.push_back(std::make_unique<Bucket>());
    }
    size_.store(0, std::memory_order_relaxed);
}

template<typename Key, typename Value>
size_t ConcurrentHashMap<Key, Value>::hashKey(const Key& key) const {
    std::hash<Key> hasher;
    return hasher(key);
}

template<typename Key, typename Value>
size_t ConcurrentHashMap<Key, Value>::getBucketIndex(const Key& key) const {
    // Use bitwise AND for power-of-2 modulo (cache-efficient)
    return hashKey(key) & (buckets_.size() - 1);
}

template<typename Key, typename Value>
bool ConcurrentHashMap<Key, Value>::tryGetLockFree(const Key& key, Value& value) const {
    // Optimistic read without lock (for read-heavy workloads)
    size_t index = getBucketIndex(key);
    auto& bucket = *buckets_[index];  // Dereference unique_ptr
    
    // Try shared lock (non-blocking for reads)
    if (bucket.mutex_.try_lock_shared()) {
        auto it = bucket.map_.find(key);
        bool found = (it != bucket.map_.end());
        if (found) {
            value = it->second;
        }
        bucket.mutex_.unlock_shared();
        return found;
    }
    return false;
}

template<typename Key, typename Value>
bool ConcurrentHashMap<Key, Value>::put(const Key& key, const Value& value) {
    size_t index = getBucketIndex(key);
    auto& bucket = *buckets_[index];  // Dereference unique_ptr
    
    // Fine-grained locking: only lock the specific bucket
    std::unique_lock<std::shared_mutex> lock(bucket.mutex_);
    
    auto it = bucket.map_.find(key);
    bool existed = (it != bucket.map_.end());
    
    if (!existed) {
        size_++;
    }
    
    bucket.map_[key] = value;
    return !existed; // Return true if new entry
}

template<typename Key, typename Value>
bool ConcurrentHashMap<Key, Value>::get(const Key& key, Value& value) const {
    // Try optimistic read first (lock-free for read-heavy workloads)
    if (tryGetLockFree(key, value)) {
        return true;
    }
    
    // Fallback to shared lock (allows concurrent reads)
    size_t index = getBucketIndex(key);
    auto& bucket = *buckets_[index];  // Dereference unique_ptr
    
    std::shared_lock<std::shared_mutex> lock(bucket.mutex_);
    auto it = bucket.map_.find(key);
    
    if (it != bucket.map_.end()) {
        value = it->second;
        return true;
    }
    return false;
}

template<typename Key, typename Value>
bool ConcurrentHashMap<Key, Value>::remove(const Key& key) {
    size_t index = getBucketIndex(key);
    auto& bucket = *buckets_[index];  // Dereference unique_ptr
    
    // Fine-grained locking
    std::unique_lock<std::shared_mutex> lock(bucket.mutex_);
    
    auto it = bucket.map_.find(key);
    if (it != bucket.map_.end()) {
        bucket.map_.erase(it);
        size_--;
        return true;
    }
    return false;
}

template<typename Key, typename Value>
bool ConcurrentHashMap<Key, Value>::contains(const Key& key) const {
    size_t index = getBucketIndex(key);
    auto& bucket = *buckets_[index];  // Dereference unique_ptr
    
    // Shared lock for read operation
    std::shared_lock<std::shared_mutex> lock(bucket.mutex_);
    return bucket.map_.find(key) != bucket.map_.end();
}

template<typename Key, typename Value>
size_t ConcurrentHashMap<Key, Value>::size() const {
    // Lock-free size (approximate but fast)
    return size_.load(std::memory_order_relaxed);
}

template<typename Key, typename Value>
bool ConcurrentHashMap<Key, Value>::empty() const {
    return size() == 0;
}

template<typename Key, typename Value>
void ConcurrentHashMap<Key, Value>::clear() {
    // Lock all buckets (expensive but necessary for clear)
    for (auto& bucket_ptr : buckets_) {
        std::unique_lock<std::shared_mutex> lock(bucket_ptr->mutex_);
        bucket_ptr->map_.clear();
    }
    size_ = 0;
}

template<typename Key, typename Value>
double ConcurrentHashMap<Key, Value>::getLoadFactor() const {
    size_t total_size = size();
    if (total_size == 0) return 0.0;
    return static_cast<double>(total_size) / buckets_.size();
}

#endif // CONCURRENT_HASH_MAP_IMPL_H

