#include "../concurrent/concurrent_hash_map.h"
#include "../concurrent/concurrent_queue.h"
#include "../concurrent/concurrent_stack.h"
#include "../utils/thread_pool.h"
#include <iostream>
#include <thread>
#include <vector>

void exampleHashMap() {
    std::cout << "=== ConcurrentHashMap Example ===" << std::endl;
    
    ConcurrentHashMap<int, std::string> map;
    
    // Multi-threaded writes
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
    
    std::cout << "Map size: " << map.size() << std::endl;
    
    // Multi-threaded reads
    threads.clear();
    for (int i = 0; i < 5; ++i) {
        threads.emplace_back([&map]() {
            std::string value;
            for (int j = 0; j < 1000; ++j) {
                map.get(j, value);
            }
        });
    }
    
    for (auto& t : threads) {
        t.join();
    }
    
    std::cout << "Read operations completed" << std::endl;
}

void exampleQueue() {
    std::cout << "\n=== ConcurrentQueue Example ===" << std::endl;
    
    ConcurrentQueue<int> queue(1000);
    
    // Producer thread
    std::thread producer([&queue]() {
        for (int i = 0; i < 100; ++i) {
            queue.enqueue(i);
        }
    });
    
    // Consumer thread
    std::thread consumer([&queue]() {
        int item;
        int count = 0;
        while (count < 100) {
            if (queue.dequeue(item)) {
                count++;
            }
        }
    });
    
    producer.join();
    consumer.join();
    
    std::cout << "Queue operations completed" << std::endl;
}

void exampleThreadPool() {
    std::cout << "\n=== ThreadPool Example ===" << std::endl;
    
    ThreadPool pool(4);
    
    std::vector<std::future<int>> futures;
    for (int i = 0; i < 10; ++i) {
        futures.push_back(pool.enqueue([i]() {
            return i * i;
        }));
    }
    
    for (auto& future : futures) {
        std::cout << "Result: " << future.get() << std::endl;
    }
}

int main() {
    exampleHashMap();
    exampleQueue();
    exampleThreadPool();
    
    return 0;
}

