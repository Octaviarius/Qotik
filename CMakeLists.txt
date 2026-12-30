cmake_minimum_required(VERSION 3.14)
project(Qotik LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    include(CTest)
endif()

add_subdirectory(core)
