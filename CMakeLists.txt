cmake_minimum_required(VERSION 3.12)
project(FileCompressionTool CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Optimize build
if(MSVC)
    add_compile_options(/W4 /WX /Ot /O2)
else()
    add_compile_options(-Wall -Wextra -Werror -O3)
endif()

include_directories(include)

# Core Library
add_library(huffman_lib
    src/BitWriter.cpp
    src/BitReader.cpp
    src/FileManager.cpp
    src/HuffmanTree.cpp
    src/Compressor.cpp
    src/Decompressor.cpp
)

# CLI Tool
add_executable(huffman src/main.cpp)
target_link_libraries(huffman PRIVATE huffman_lib)

# Tests Setup
enable_testing()

include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.tar.gz
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(huffman_tests tests/tests.cpp)
target_link_libraries(huffman_tests PRIVATE huffman_lib gtest_main)

include(GoogleTest)
gtest_discover_tests(huffman_tests)
