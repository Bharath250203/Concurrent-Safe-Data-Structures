cmake_minimum_required(VERSION 3.10)
project(ConcurrentDataStructures VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -O3 -march=native")

# Threading support
find_package(Threads REQUIRED)

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src)

# Source files (templates are header-only, only non-template sources)
set(CONCURRENT_SRCS
    src/utils/thread_pool.cpp
    src/utils/load_balancer.cpp
)

# Benchmark executable
set(BENCHMARK_SRCS
    src/benchmarks/concurrent_benchmark.cpp
)

add_executable(concurrent_benchmark ${BENCHMARK_SRCS} ${CONCURRENT_SRCS})
target_link_libraries(concurrent_benchmark Threads::Threads)

# Example executable
set(EXAMPLE_SRCS
    src/examples/example_usage.cpp
)

add_executable(example_usage ${EXAMPLE_SRCS} ${CONCURRENT_SRCS})
target_link_libraries(example_usage Threads::Threads)

# Test executable (simple test without Google Test)
set(TEST_SRCS
    tests/test_concurrent.cpp
)

add_executable(test_concurrent ${TEST_SRCS} ${CONCURRENT_SRCS})
target_link_libraries(test_concurrent Threads::Threads)

# Optimize for cache efficiency
target_compile_options(concurrent_benchmark PRIVATE -O3 -march=native)
target_compile_options(example_usage PRIVATE -O3 -march=native)
target_compile_options(test_concurrent PRIVATE -O3 -march=native)

