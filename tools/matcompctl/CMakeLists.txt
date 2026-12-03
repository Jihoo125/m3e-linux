cmake_minimum_required(VERSION 3.16)
project(matcompctl LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Plain unix-socket CLI: no Qt, no wlroots, no wayland libraries.
add_executable(matcompctl main.cpp)