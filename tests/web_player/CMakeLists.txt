# Native driver of the web player (see README.md), built with the synth core without the sfz and dls files:
#   cmake -S tests/web_player -B build/web_player_tests && cmake --build build/web_player_tests

cmake_minimum_required(VERSION 3.16)
project(polyphone_web_player_tests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# libvorbis compiled from the sources given (the ones of the port of Emscripten, see README.md) instead of the library of
# the system, built with other options (-ffast-math), whose decoded samples differ by one least significant bit at times
set(WEB_PLAYER_VORBIS_SOURCES "" CACHE PATH "Sources of libvorbis to compile (directory libvorbis-<version>)")
if(WEB_PLAYER_VORBIS_SOURCES)
    enable_language(C)
    file(GLOB VORBIS_FILES ${WEB_PLAYER_VORBIS_SOURCES}/lib/*.c)
    list(FILTER VORBIS_FILES EXCLUDE REGEX "/(psytune|barkmel|tone|misc)\\.c$")
    add_library(web_player_vorbis STATIC ${VORBIS_FILES})
    target_include_directories(web_player_vorbis SYSTEM PUBLIC ${WEB_PLAYER_VORBIS_SOURCES}/include
                               PRIVATE ${WEB_PLAYER_VORBIS_SOURCES}/lib)
    target_compile_options(web_player_vorbis PRIVATE -O2 -w)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(OGG REQUIRED IMPORTED_TARGET ogg)
    target_link_libraries(web_player_vorbis PUBLIC PkgConfig::OGG m)
    add_library(Vorbis::vorbisfile ALIAS web_player_vorbis)
endif()

set(SYNTH_CORE_SF2_ONLY ON CACHE BOOL "Synth core reading the sf2 and sf3 files only" FORCE)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../../sources/synth_core synth_core)

add_executable(web_player_native native_driver.cpp ${CMAKE_CURRENT_SOURCE_DIR}/../../sources/web_player/webplayer.cpp)
target_include_directories(web_player_native PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../sources/web_player)
target_link_libraries(web_player_native PRIVATE polyphone_synth_core)
set_target_properties(web_player_native PROPERTIES CXX_EXTENSIONS OFF)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(web_player_native PRIVATE -Wall -Wextra)
endif()
