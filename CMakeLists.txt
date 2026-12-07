cmake_minimum_required(VERSION 3.16)
project(lowlatency_matching_engine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

find_package(Threads REQUIRED)

add_library(engine STATIC
  src/order_book.cpp
  src/matching_engine.cpp
)
target_include_directories(engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(engine PUBLIC cxx_std_20)
target_link_libraries(engine PUBLIC Threads::Threads)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(engine PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(engine_demo src/main.cpp)
target_link_libraries(engine_demo PRIVATE engine)

enable_testing()

add_executable(test_order_book tests/test_order_book.cpp)
target_link_libraries(test_order_book PRIVATE engine)
add_test(NAME test_order_book COMMAND test_order_book)

add_executable(test_random tests/test_random.cpp)
target_link_libraries(test_random PRIVATE engine)
add_test(NAME test_random COMMAND test_random)

add_executable(bench_engine bench/bench_engine.cpp)
target_link_libraries(bench_engine PRIVATE engine)
