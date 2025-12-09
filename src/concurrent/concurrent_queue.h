#pragma once

#include <atomic>
#include <memory>
#include <cstddef>
#include <cstdlib>

template<typename T>
class ConcurrentQueue {
public:
    explicit ConcurrentQueue(size_t capacity = 1024);
    ~ConcurrentQueue();
    
    // Non-copyable
    ConcurrentQueue(const ConcurrentQueue&) = delete;
    ConcurrentQueue& operator=(const ConcurrentQueue&) = delete;
    
    // Lock-free operations
    bool enqueue(const T& item);
    bool dequeue(T& item);
    
    // Status
    bool empty() const;
    bool full() const;
    size_t size() const;
    size_t capacity() const { return capacity_; }

private:
    // Implementation
    struct Node {
        std::atomic<T*> data_;
        std::atomic<Node*> next_;
        
        Node() : data_(nullptr), next_(nullptr) {}
    };
    
    // Cache-line aligned to avoid false sharing
    alignas(64) std::atomic<Node*> head_;
    alignas(64) std::atomic<Node*> tail_;
    alignas(64) std::atomic<size_t> size_;
    
    size_t capacity_;
    
    // Memory pool for nodes (cache-efficient)
    Node* allocateNode();
    void deallocateNode(Node* node);
};

// Template implementation
#include "concurrent_queue_impl.h"

