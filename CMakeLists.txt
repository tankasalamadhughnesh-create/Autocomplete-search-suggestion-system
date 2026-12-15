cmake_minimum_required(VERSION 3.10)
project(wordgraph_autocomplete CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_library(wordgraph src/TextUtils.cpp src/Graph.cpp src/Predictor.cpp)
target_include_directories(wordgraph PUBLIC include)
target_compile_options(wordgraph PRIVATE -Wall -Wextra)

add_executable(autocomplete src/main.cpp)
target_link_libraries(autocomplete wordgraph)

enable_testing()
add_executable(test_basic tests/test_basic.cpp)
target_link_libraries(test_basic wordgraph)
add_test(NAME basic COMMAND test_basic)
