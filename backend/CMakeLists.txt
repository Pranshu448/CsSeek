cmake_minimum_required(VERSION 3.16)
project(csseek LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Always optimize for realistic benchmarks
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3 -Wall -Wextra")

find_package(Threads REQUIRED)

add_library(csseek_core STATIC
    src/Tokenizer.cpp
    src/DocumentStore.cpp
    src/InvertedIndex.cpp
    src/BM25Ranker.cpp
    src/Trie.cpp
    src/BKTree.cpp
    src/SnippetGenerator.cpp
    src/SearchEngine.cpp
    src/Server.cpp
)



target_include_directories(csseek_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party
)

target_link_libraries(csseek_core PUBLIC Threads::Threads)

add_executable(csseek_server src/main.cpp)
target_link_libraries(csseek_server PRIVATE csseek_core)

# Unit Tests
enable_testing()
add_executable(csseek_tests tests/UnitTests.cpp)
target_link_libraries(csseek_tests PRIVATE csseek_core)
add_test(NAME UnitTests COMMAND csseek_tests)

# Benchmarks
add_executable(csseek_bench benchmarks/EngineBenchmark.cpp)
target_link_libraries(csseek_bench PRIVATE csseek_core)
