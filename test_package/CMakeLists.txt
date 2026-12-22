cmake_minimum_required(VERSION 3.15)
project(PackageTest CXX)

find_package(libsolace REQUIRED CONFIG)

add_executable(example example.cpp)

target_link_libraries(example PRIVATE libsolace::libsolace)
