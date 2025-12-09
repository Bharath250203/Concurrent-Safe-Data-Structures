// Template implementation for ConcurrentQueue
#ifndef CONCURRENT_QUEUE_IMPL_H
#define CONCURRENT_QUEUE_IMPL_H

#include "concurrent_queue.h"
#include <new>

template<typename T>
ConcurrentQueue<T>::ConcurrentQueue(size_t capacity)
    : capacity_(capacity) {
    // Create dummy node
    Node* dummy = new Node();
    head_.store(dummy, std::memory_order_relaxed);
    tail_.store(dummy, std::memory_order_relaxed);
    size_.store(0, std::memory_order_relaxed);
}

template<typename T>
ConcurrentQueue<T>::~ConcurrentQueue() {
    // Dequeue all remaining items
    T item;
    while (dequeue(item)) {
        // Clean up
    }
    
    // Delete dummy node
    Node* dummy = head_.load(std::memory_order_relaxed);
    if (dummy) {
        delete dummy;
    }
}

template<typename T>
bool ConcurrentQueue<T>::enqueue(const T& item) {
    // Check capacity (approximate, may allow slight overflow)
    if (size_.load(std::memory_order_acquire) >= capacity_) {
        return false; // Queue full
    }
    
    Node* new_node = new Node();
    T* data = new T(item);
    new_node->data_.store(data, std::memory_order_relaxed);
    
    // Lock-free enqueue using atomic exchange
    Node* prev_tail = tail_.exchange(new_node, std::memory_order_acq_rel);
    if (prev_tail != nullptr) {
        prev_tail->next_.store(new_node, std::memory_order_release);
    } else {
        // First node - update head too
        head_.store(new_node, std::memory_order_release);
    }
    
    size_.fetch_add(1, std::memory_order_release);
    return true;
}

template<typename T>
bool ConcurrentQueue<T>::dequeue(T& item) {
    Node* head = head_.load(std::memory_order_acquire);
    if (head == nullptr) {
        return false;
    }
    
    Node* next = head->next_.load(std::memory_order_acquire);
    
    if (next == nullptr) {
        return false; // Queue empty
    }
    
    T* data = next->data_.load(std::memory_order_acquire);
    if (data == nullptr) {
        return false;
    }
    
    item = *data;
    delete data;
    next->data_.store(nullptr, std::memory_order_relaxed);
    
    // Update head (lock-free)
    head_.store(next, std::memory_order_release);
    delete head; // Delete old dummy node
    
    size_.fetch_sub(1, std::memory_order_release);
    return true;
}

template<typename T>
bool ConcurrentQueue<T>::empty() const {
    return size_.load(std::memory_order_acquire) == 0;
}

template<typename T>
bool ConcurrentQueue<T>::full() const {
    return size_.load(std::memory_order_acquire) >= capacity_;
}

template<typename T>
size_t ConcurrentQueue<T>::size() const {
    return size_.load(std::memory_order_acquire);
}

template<typename T>
typename ConcurrentQueue<T>::Node* ConcurrentQueue<T>::allocateNode() {
    return new Node();
}

template<typename T>
void ConcurrentQueue<T>::deallocateNode(Node* node) {
    delete node;
}

#endif // CONCURRENT_QUEUE_IMPL_H

