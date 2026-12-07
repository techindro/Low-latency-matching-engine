cmake_minimum_required(VERSION 3.16)
project(lowlatency_matching_engine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# Header-only interface target (grows as more headers land)
add_library(engine INTERFACE)
target_include_directories(engine INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(engine INTERFACE cxx_std_20)

add_executable(engine_demo src/main.cpp)
target_link_libraries(engine_demo PRIVATE engine)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(engine_demo PRIVATE -Wall -Wextra -Wpedantic)
endif()
