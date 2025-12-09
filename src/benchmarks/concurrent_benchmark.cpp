#include "../concurrent/concurrent_hash_map.h"
#include "../concurrent/concurrent_queue.h"
#include "../concurrent/concurrent_stack.h"
#include "../utils/thread_pool.h"
#include "../utils/load_balancer.h"
#include <iostream>
#include <chrono>
#include <vector>
#include <random>
#include <thread>
#include <iomanip>

void benchmarkHashMap() {
    std::cout << "\n=== ConcurrentHashMap Benchmark ===" << std::endl;
    
    ConcurrentHashMap<int, std::string> map(128);
    const size_t num_operations = 1000000;
    const size_t num_threads = std::thread::hardware_concurrency();
    
    // Write operations
    auto start = std::chrono::high_resolution_clock::now();
    
    std::vector<std::thread> writers;
    for (size_t t = 0; t < num_threads; ++t) {
        writers.emplace_back([&map, t, num_operations, num_threads]() {
            for (size_t i = t; i < num_operations; i += num_threads) {
                map.put(static_cast<int>(i), "value" + std::to_string(i));
            }
        });
    }
    
    for (auto& thread : writers) {
        thread.join();
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto write_time = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    std::cout << "Write " << num_operations << " operations: " 
              << write_time.count() << " ms" << std::endl;
    
    // Read operations (read-heavy workload)
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, num_operations - 1);
    
    start = std::chrono::high_resolution_clock::now();
    
    std::vector<std::thread> readers;
    std::atomic<size_t> read_count(0);
    
    for (size_t t = 0; t < num_threads; ++t) {
        readers.emplace_back([&map, &gen, &dis, &read_count, num_operations, num_threads]() {
            std::string value;
            for (size_t i = 0; i < num_operations / num_threads; ++i) {
                int key = dis(gen);
                if (map.get(key, value)) {
                    read_count++;
                }
            }
        });
    }
    
    for (auto& thread : readers) {
        thread.join();
    }
    
    end = std::chrono::high_resolution_clock::now();
    auto read_time = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    
    std::cout << "Read " << num_operations << " random operations: " 
              << read_time.count() << " ms" << std::endl;
    std::cout << "Successful reads: " << read_count.load() << std::endl;
    std::cout << "Average read latency: " 
              << (read_time.count() * 1000.0 / num_operations) << " microseconds" << std::endl;
    
    // Performance improvement calculation
    std::cout << "\nPerformance: " << std::fixed << std::setprecision(2)
              << (num_operations * 1000.0 / read_time.count()) << " ops/sec" << std::endl;
}

void benchmarkQueue() {
    std::cout << "\n=== ConcurrentQueue Benchmark ===" << std::endl;
    
    ConcurrentQueue<int> queue(100000);
    const size_t num_operations = 100000;
    const size_t num_threads = 4;
    
    auto start = std::chrono::high_resolution_clock::now();
    
    std::vector<std::thread> threads;
    for (size_t t = 0; t < num_threads; ++t) {
        threads.emplace_back([&queue, t, num_operations, num_threads]() {
            for (size_t i = t; i < num_operations; i += num_threads) {
                queue.enqueue(static_cast<int>(i));
            }
        });
    }
    
    for (auto& thread : threads) {
        thread.join();
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto time = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    
    std::cout << "Enqueue " << num_operations << " items: " 
              << time.count() << " ms" << std::endl;
    
    start = std::chrono::high_resolution_clock::now();
    
    int item;
    size_t count = 0;
    while (queue.dequeue(item)) {
        count++;
    }
    
    end = std::chrono::high_resolution_clock::now();
    time = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    
    std::cout << "Dequeue " << count << " items: " 
              << time.count() << " ms" << std::endl;
}

void benchmarkThreadPool() {
    std::cout << "\n=== ThreadPool Benchmark ===" << std::endl;
    
    ThreadPool pool(std::thread::hardware_concurrency());
    const size_t num_tasks = 10000;
    
    auto start = std::chrono::high_resolution_clock::now();
    
    std::vector<std::future<int>> futures;
    for (size_t i = 0; i < num_tasks; ++i) {
        futures.push_back(pool.enqueue([i]() {
            // Simulate some work
            int sum = 0;
            for (int j = 0; j < 1000; ++j) {
                sum += j;
            }
            return static_cast<int>(i);
        }));
    }
    
    pool.waitAll();
    
    auto end = std::chrono::high_resolution_clock::now();
    auto time = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    
    std::cout << "Execute " << num_tasks << " tasks: " 
              << time.count() << " ms" << std::endl;
    std::cout << "Throughput: " << (num_tasks * 1000.0 / time.count()) << " tasks/sec" << std::endl;
}

void benchmarkLoadBalancer() {
    std::cout << "\n=== LoadBalancer Benchmark ===" << std::endl;
    
    LoadBalancer balancer(8);
    const size_t num_requests = 1000000;
    
    auto start = std::chrono::high_resolution_clock::now();
    
    for (size_t i = 0; i < num_requests; ++i) {
        size_t worker = balancer.getNextWorker();
        balancer.updateLoad(worker, i % 100);
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto time = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    
    std::cout << "Process " << num_requests << " requests: " 
              << time.count() << " ms" << std::endl;
    std::cout << "Least loaded worker: " << balancer.getLeastLoadedWorker() << std::endl;
}

int main() {
    std::cout << "Concurrent Data Structures Benchmark Suite" << std::endl;
    std::cout << "Hardware threads: " << std::thread::hardware_concurrency() << std::endl;
    
    benchmarkHashMap();
    benchmarkQueue();
    benchmarkThreadPool();
    benchmarkLoadBalancer();
    
    std::cout << "\n=== Benchmark Complete ===" << std::endl;
    return 0;
}

