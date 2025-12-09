// Template implementation for ConcurrentStack
#ifndef CONCURRENT_STACK_IMPL_H
#define CONCURRENT_STACK_IMPL_H

#include "concurrent_stack.h"
#include <new>

template<typename T>
ConcurrentStack<T>::ConcurrentStack() {
    head_.store(nullptr, std::memory_order_relaxed);
    size_.store(0, std::memory_order_relaxed);
}

template<typename T>
ConcurrentStack<T>::~ConcurrentStack() {
    T item;
    while (pop(item)) {
        // Clean up
    }
}

template<typename T>
void ConcurrentStack<T>::push(const T& item) {
    Node* new_node = new Node(item);
    Node* old_head;
    
    // Lock-free push using compare-and-swap
    do {
        old_head = head_.load(std::memory_order_relaxed);
        new_node->next_.store(old_head, std::memory_order_relaxed);
    } while (!head_.compare_exchange_weak(old_head, new_node,
                                          std::memory_order_release,
                                          std::memory_order_relaxed));
    
    size_.fetch_add(1, std::memory_order_release);
}

template<typename T>
bool ConcurrentStack<T>::pop(T& item) {
    Node* old_head = head_.load(std::memory_order_acquire);
    
    if (old_head == nullptr) {
        return false; // Stack empty
    }
    
    // Lock-free pop using compare-and-swap
    Node* new_head;
    do {
        if (old_head == nullptr) {
            return false; // Stack became empty
        }
        new_head = old_head->next_.load(std::memory_order_relaxed);
    } while (!head_.compare_exchange_weak(old_head, new_head,
                                         std::memory_order_release,
                                         std::memory_order_relaxed));
    
    item = old_head->data_;
    delete old_head;
    
    size_.fetch_sub(1, std::memory_order_release);
    return true;
}

template<typename T>
bool ConcurrentStack<T>::empty() const {
    return head_.load(std::memory_order_acquire) == nullptr;
}

template<typename T>
size_t ConcurrentStack<T>::size() const {
    return size_.load(std::memory_order_acquire);
}

#endif // CONCURRENT_STACK_IMPL_H

