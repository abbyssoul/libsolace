cmake_minimum_required(VERSION 3.15)
project(PackageTest CXX)

find_package(libsolace REQUIRED CONFIG)

add_executable(example example.cpp)

# libsolace requires at least C++17
target_compile_features(example PRIVATE cxx_std_17)
target_link_libraries(example PRIVATE libsolace::libsolace)
