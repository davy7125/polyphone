# Web player of Polyphone: the synth core in WebAssembly, played by an AudioWorklet (see README.md). Build with Emscripten:
#   source ~/emsdk/emsdk_env.sh
#   emcmake cmake -S sources/web_player -B build/web_player && cmake --build build/web_player
# Gives build/web_player/polyphone_player.wasm and polyphone_player_worklet.js (and demo.html).

cmake_minimum_required(VERSION 3.16)
project(polyphone_web_player LANGUAGES CXX)

if(NOT EMSCRIPTEN)
    message(FATAL_ERROR "The web player is built with Emscripten: emcmake cmake -S sources/web_player -B build/web_player")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# Native exceptions of WebAssembly (no JavaScript glue), everywhere, and no threads: they would need SharedArrayBuffer,
# so the headers COOP and COEP that would break the website (Matomo, reCAPTCHA, videos)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fwasm-exceptions")
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")

# libvorbisfile (sf3 files) from the ports of Emscripten, as the target the synth core looks for
add_library(web_player_vorbis INTERFACE)
target_compile_options(web_player_vorbis INTERFACE -sUSE_OGG=1 -sUSE_VORBIS=1)
target_link_options(web_player_vorbis INTERFACE -sUSE_OGG=1 -sUSE_VORBIS=1)
add_library(Vorbis::vorbisfile ALIAS web_player_vorbis)

# The synth core without the sfz and dls files (and without libsndfile)
set(SYNTH_CORE_SF2_ONLY ON CACHE BOOL "Synth core reading the sf2 and sf3 files only" FORCE)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../synth_core synth_core)

# The module, without the JavaScript glue of Emscripten (which does not work in an AudioWorkletGlobalScope): the worklet
# instantiates it with the few WASI functions it imports
add_executable(polyphone_player webplayer.cpp)
set_target_properties(polyphone_player PROPERTIES OUTPUT_NAME polyphone_player SUFFIX ".wasm" CXX_EXTENSIONS OFF)
target_link_libraries(polyphone_player PRIVATE polyphone_synth_core)
target_compile_options(polyphone_player PRIVATE -Wall -Wextra)
target_link_options(polyphone_player PRIVATE
    -O3
    -fwasm-exceptions
    -sSTANDALONE_WASM
    --no-entry
    -sALLOW_MEMORY_GROWTH=1
    -sMAXIMUM_MEMORY=4GB
)

# The worklet next to the module, with the demonstration page
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/polyphone_player_worklet.js
               ${CMAKE_CURRENT_BINARY_DIR}/polyphone_player_worklet.js COPYONLY)
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/demo.html ${CMAKE_CURRENT_BINARY_DIR}/demo.html COPYONLY)
