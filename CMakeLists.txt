cmake_minimum_required(VERSION 3.16)
project(Bookstore LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_executable(parser_test EXCLUDE_FROM_ALL debug/parser_test.cpp)
target_include_directories(parser_test PRIVATE src)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")
    add_executable(code src/main.cpp)
endif
