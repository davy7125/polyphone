# Tests of the synth core without the editor (see README.md):
#   cmake -S tests/synth_core -B build/synth_core_tests -DSANITIZER=thread && cmake --build build/synth_core_tests

cmake_minimum_required(VERSION 3.16)
project(polyphone_synth_core_tests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# "thread" (ThreadSanitizer), "address" (AddressSanitizer) or "address,undefined", for the synth core too
set(SANITIZER "" CACHE STRING "Sanitizer: thread, address, address,undefined or empty")
if(SANITIZER)
    if(NOT CMAKE_BUILD_TYPE)
        set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build type" FORCE)
    endif()
    add_compile_options(-fsanitize=${SANITIZER} -fno-omit-frame-pointer -g)
    add_link_options(-fsanitize=${SANITIZER})
endif()

if(NOT TARGET polyphone_synth_core) # Already there if built from sources/CMakeLists.txt
    add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../../sources/synth_core synth_core)
endif()

find_package(Threads REQUIRED)
add_executable(stress_threads stress_threads.cpp)
target_link_libraries(stress_threads PRIVATE polyphone_synth_core Threads::Threads)

add_executable(check_formats check_formats.cpp)
target_link_libraries(check_formats PRIVATE polyphone_synth_core)

add_executable(check_envelope check_envelope.cpp)
target_link_libraries(check_envelope PRIVATE polyphone_synth_core)

add_executable(dump_soundfont dump_soundfont.cpp)
target_link_libraries(dump_soundfont PRIVATE polyphone_synth_core)

add_executable(fuzz_soundfonts fuzz_soundfonts.cpp)
target_link_libraries(fuzz_soundfonts PRIVATE polyphone_synth_core)

add_executable(render_midi render_midi.cpp)
target_link_libraries(render_midi PRIVATE polyphone_synth_core)
