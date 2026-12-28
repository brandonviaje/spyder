cmake_minimum_required(VERSION 3.20)
project(spyder)

# build with optimizations unless told otherwise
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(CURL REQUIRED)
find_library(GUMBO_LIB NAMES gumbo REQUIRED)
find_package(mongocxx REQUIRED)
find_package(bsoncxx REQUIRED)

set(SOURCES
    src/async_fetcher.cpp
    src/crawled_set.cpp
    src/database.cpp
    src/html_parser.cpp
    src/main.cpp
    src/page_fetch.cpp
    src/thread_pool.cpp
    src/url_utils.cpp
)

add_executable(spyder ${SOURCES})

target_include_directories(spyder PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(spyder PRIVATE CURL::libcurl ${GUMBO_LIB} mongo::mongocxx_shared mongo::bsoncxx_shared)

# unit tests: run with ctest
enable_testing()
find_package(Threads REQUIRED)
add_executable(unit_tests tests/unit_tests.cpp src/thread_pool.cpp src/url_utils.cpp src/crawled_set.cpp)
target_link_libraries(unit_tests PRIVATE CURL::libcurl Threads::Threads)
add_test(NAME unit_tests COMMAND unit_tests)

add_executable(fetcher_tests tests/fetcher_tests.cpp src/async_fetcher.cpp src/page_fetch.cpp)
target_link_libraries(fetcher_tests PRIVATE CURL::libcurl Threads::Threads)
add_test(NAME fetcher_tests COMMAND fetcher_tests)

# blocking vs. async fetching: see bench/fetch_bench.cpp
add_executable(fetch_bench bench/fetch_bench.cpp src/async_fetcher.cpp src/page_fetch.cpp)
target_link_libraries(fetch_bench PRIVATE CURL::libcurl Threads::Threads)
