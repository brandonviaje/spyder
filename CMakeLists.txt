cmake_minimum_required(VERSION 3.20)
project(spyder)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(CURL REQUIRED)
find_library(GUMBO_LIB NAMES gumbo REQUIRED)
find_package(mongocxx REQUIRED)
find_package(bsoncxx REQUIRED)

set(SOURCES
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
