#pragma once

#include <atomic>
#include <memory>

template<typename T>
class ConcurrentStack {
public:
    ConcurrentStack();
    ~ConcurrentStack();
    
    // Non-copyable
    ConcurrentStack(const ConcurrentStack&) = delete;
    ConcurrentStack& operator=(const ConcurrentStack&) = delete;
    
    // Lock-free operations
    void push(const T& item);
    bool pop(T& item);
    
    // Status
    bool empty() const;
    size_t size() const;

private:
    struct Node {
        T data_;
        std::atomic<Node*> next_;
        
        Node(const T& data) : data_(data), next_(nullptr) {}
    };
    
    // Cache-line aligned to avoid false sharing
    alignas(64) std::atomic<Node*> head_;
    alignas(64) std::atomic<size_t> size_;
    
    // Prevent ABA problem using versioned pointer (simplified)
    struct VersionedPtr {
        Node* ptr;
        size_t version;
    };
};

// Template implementation
#include "concurrent_stack_impl.h"

