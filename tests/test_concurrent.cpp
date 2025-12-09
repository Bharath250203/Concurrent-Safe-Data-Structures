#include "../src/concurrent/concurrent_hash_map.h"
#include "../src/concurrent/concurrent_queue.h"
#include "../src/concurrent/concurrent_stack.h"
#include <iostream>
#include <thread>
#include <vector>
#include <cassert>

void testHashMap() {
    std::cout << "Testing ConcurrentHashMap..." << std::endl;
    
    ConcurrentHashMap<int, std::string> map;
    
    // Basic operations
    assert(map.put(1, "one"));
    assert(map.put(2, "two"));
    
    std::string value;
    assert(map.get(1, value));
    assert(value == "one");
    
    assert(map.get(2, value));
    assert(value == "two");
    
    assert(map.contains(1));
    assert(!map.contains(3));
    
    assert(map.remove(1));
    assert(!map.get(1, value));
    
    // Concurrent operations
    std::vector<std::thread> threads;
    for (int i = 0; i < 10; ++i) {
        threads.emplace_back([&map, i]() {
            for (int j = 0; j < 100; ++j) {
                map.put(i * 100 + j, "value" + std::to_string(i * 100 + j));
            }
        });
    }
    
    for (auto& t : threads) {
        t.join();
    }
    
    assert(map.size() == 1000);
    std::cout << "ConcurrentHashMap tests passed!" << std::endl;
}

void testQueue() {
    std::cout << "Testing ConcurrentQueue..." << std::endl;
    
    ConcurrentQueue<int> queue(100);
    
    // Basic operations
    assert(queue.enqueue(1));
    assert(queue.enqueue(2));
    
    int item;
    assert(queue.dequeue(item));
    assert(item == 1);
    
    assert(queue.dequeue(item));
    assert(item == 2);
    
    assert(queue.empty());
    
    // Concurrent operations
    std::vector<std::thread> threads;
    for (int i = 0; i < 5; ++i) {
        threads.emplace_back([&queue, i]() {
            for (int j = 0; j < 20; ++j) {
                queue.enqueue(i * 20 + j);
            }
        });
    }
    
    for (auto& t : threads) {
        t.join();
    }
    
    int count = 0;
    while (queue.dequeue(item)) {
        count++;
    }
    
    assert(count == 100);
    std::cout << "ConcurrentQueue tests passed!" << std::endl;
}

void testStack() {
    std::cout << "Testing ConcurrentStack..." << std::endl;
    
    ConcurrentStack<int> stack;
    
    // Basic operations
    stack.push(1);
    stack.push(2);
    
    int item;
    assert(stack.pop(item));
    assert(item == 2);
    
    assert(stack.pop(item));
    assert(item == 1);
    
    assert(stack.empty());
    
    // Concurrent operations
    std::vector<std::thread> threads;
    for (int i = 0; i < 5; ++i) {
        threads.emplace_back([&stack, i]() {
            for (int j = 0; j < 20; ++j) {
                stack.push(i * 20 + j);
            }
        });
    }
    
    for (auto& t : threads) {
        t.join();
    }
    
    assert(stack.size() == 100);
    std::cout << "ConcurrentStack tests passed!" << std::endl;
}

int main() {
    std::cout << "Running concurrent data structure tests..." << std::endl;
    
    testHashMap();
    testQueue();
    testStack();
    
    std::cout << "\nAll tests passed!" << std::endl;
    return 0;
}

