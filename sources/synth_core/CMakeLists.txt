# Synth core of Polyphone: plays soundfonts without Qt, for a plugin or a web player.
# Also built by the editor (sources/CMakeLists.txt). Alone:
#   cmake -S sources/synth_core -B build/synth_core && cmake --build build/synth_core
# With -DSYNTH_CORE_SF2_ONLY=ON, the sf2, sf3 and SFe files only (web player, sources/web_player).
# (with a multi-configuration generator such as Visual Studio or Xcode: cmake --build ... --config Release)

cmake_minimum_required(VERSION 3.16)
project(polyphone_synth_core LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# The synth is far too slow without optimizations: Release if no build type is given, or optimizations for this
# library only if the project including it has no build type
set(SYNTH_CORE_OPTIMIZATION "")
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
        set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang" AND NOT MSVC)
        set(SYNTH_CORE_OPTIMIZATION -O3)
    endif()
endif()

# Without the sfz and dls files (web player): neither their readers nor libsndfile, SynthSoundfontFile refusing them
option(SYNTH_CORE_SF2_ONLY "Synth core reading the sf2, sf3 and SFe files only, without libsndfile" OFF)

set(SYNTH_CORE_SOURCES
    attributebase.cpp
    enveloppevol.cpp
    fastmaths.cpp
    flacdecoder.cpp
    modulatedparameter.cpp
    modulatordata.cpp
    modulatorgroup.cpp
    osctriangle.cpp
    parametermodulator.cpp
    samplecontainer.cpp
    sf2reader.cpp
    sfereader.cpp
    sfeparameters.cpp
    sfepresets.cpp
    sferules.cpp
    sfesynthesis.cpp
    soundfontbuilder.cpp
    synthbuses.cpp
    synthcore.cpp
    syntheffects.cpp
    synthmath.cpp
    midiprocessor.cpp
    midiprocessorsfe.cpp
    synthchannels.cpp
    synthmidi.cpp
    synthsoundfontfile.cpp
    synthsoundfontset.cpp
    temperaments.cpp
    textconversions.cpp
    voice.cpp
    voicesfe.cpp
    voicecontext.cpp
    voicelist.cpp
    voiceparam.cpp
)
if(NOT SYNTH_CORE_SF2_ONLY)
    list(APPEND SYNTH_CORE_SOURCES
        dlsarticulation.cpp
        dlsreader.cpp
        samplefilereader.cpp
        sfzparameter.cpp
        sfzparametergroup.cpp
        sfzparameterregion.cpp
        sfzreader.cpp
    )
endif()

add_library(polyphone_synth_core STATIC ${SYNTH_CORE_SOURCES})
if(SYNTH_CORE_SF2_ONLY)
    target_compile_definitions(polyphone_synth_core PUBLIC SYNTH_CORE_SF2_ONLY)
endif()

target_include_directories(polyphone_synth_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# Possibly linked in a shared library (plugin). -std=c++17, not gnu++17: with GNU extensions, GCC may fuse
# multiplications and additions (FMA on ARM) and the plugin would not sound exactly as the editor
set_target_properties(polyphone_synth_core PROPERTIES POSITION_INDEPENDENT_CODE ON CXX_EXTENSIONS OFF)

# libvorbisfile decompresses the samples of the sf3 files (SynthSoundfontFile): the target Vorbis::vorbisfile if the
# project including this library provides it, otherwise the package found by CMake or by pkg-config
if(NOT TARGET Vorbis::vorbisfile)
    find_package(Vorbis CONFIG QUIET)
endif()
if(TARGET Vorbis::vorbisfile)
    target_link_libraries(polyphone_synth_core PUBLIC Vorbis::vorbisfile)
else()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(VORBISFILE REQUIRED IMPORTED_TARGET vorbisfile)
    target_link_libraries(polyphone_synth_core PUBLIC PkgConfig::VORBISFILE)
endif()

# libsndfile reads the samples of the sfz files and of the DLS files (SampleFileReader): the target SndFile::sndfile if
# the project including this library provides it, otherwise the package found by CMake or by pkg-config
if(NOT SYNTH_CORE_SF2_ONLY)
    if(NOT TARGET SndFile::sndfile)
        find_package(SndFile CONFIG QUIET)
    endif()
    if(TARGET SndFile::sndfile)
        target_link_libraries(polyphone_synth_core PUBLIC SndFile::sndfile)
    else()
        find_package(PkgConfig REQUIRED)
        pkg_check_modules(SNDFILE REQUIRED IMPORTED_TARGET sndfile)
        target_link_libraries(polyphone_synth_core PUBLIC PkgConfig::SNDFILE)
    endif()
endif()

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang" AND NOT MSVC)
    target_compile_options(polyphone_synth_core PRIVATE -Wall -Wextra ${SYNTH_CORE_OPTIMIZATION})
endif()

# Windows: M_PI_2 and the other constants of <cmath>, hidden by MSVC and clang-cl (plugin) and by MinGW in strict mode
# (-std=c++17). The editor sources have the same definition (polyphone_definitions)
if(WIN32)
    target_compile_definitions(polyphone_synth_core PRIVATE _USE_MATH_DEFINES)
endif()
