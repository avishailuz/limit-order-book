cmake_minimum_required(VERSION 3.16)
project(LimitOrderBook VERSION 0.3.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(lob_core
    src/order_book.cpp
)
target_include_directories(lob_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

if(MSVC)
    target_compile_options(lob_core PRIVATE /W4)
else()
    target_compile_options(lob_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(lob_demo src/main.cpp)
target_link_libraries(lob_demo PRIVATE lob_core)

add_executable(lob_bench benchmarks/bench_order_book.cpp)
target_link_libraries(lob_bench PRIVATE lob_core)

enable_testing()
add_executable(lob_tests tests/test_order_book.cpp)
target_link_libraries(lob_tests PRIVATE lob_core)
add_test(NAME OrderBookTests COMMAND lob_tests)