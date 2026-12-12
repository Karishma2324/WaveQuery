cmake_minimum_required(VERSION 3.10)
project(wavequery CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
find_package(Threads REQUIRED)

add_library(wavecore src/vcd.cpp src/query.cpp)
target_link_libraries(wavecore Threads::Threads)

add_executable(wavequery src/main.cpp)
target_link_libraries(wavequery wavecore)

add_executable(vcdgen src/vcdgen.cpp)

enable_testing()
add_executable(tests tests/tests.cpp)
target_link_libraries(tests wavecore)
add_test(NAME wavequery_tests COMMAND tests)
