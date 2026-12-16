cmake_minimum_required(VERSION 3.16)
project(Bookstore LANGUAGES CXX)

add_executable(code src/main.cpp)
target_compile_features(code PRIVATE cxx_std_17)
