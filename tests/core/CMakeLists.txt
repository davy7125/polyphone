# Tests of the soundfonts of the editor without its interface (core), see README.md
cmake_minimum_required(VERSION 3.16)
project(PolyphoneCoreTests LANGUAGES C CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Only what is necessary is built: not the application
set(POLYPHONE_EXTENSIONS OFF CACHE BOOL "" FORCE)
add_subdirectory(../../sources polyphone EXCLUDE_FROM_ALL)

add_executable(edit_soundfonts edit_soundfonts.cpp)
target_link_libraries(edit_soundfonts polyphone_core)
