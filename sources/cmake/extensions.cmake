# Extensions of the editor: libraries loaded when it starts (extensions/extensionmanager.cpp), using its classes.
# Included by CMakeLists.txt (option POLYPHONE_EXTENSIONS). A project of extensions builds Polyphone with them, from
# the same sources and with the same options:
#
#   add_subdirectory(<repository of Polyphone>/sources polyphone)
#   polyphone_add_extension(polyphone_extension_<name> <sources>...)
#
# The library is compiled as the files of the editor (include folders, definitions, options, precompiled header), put
# next to its executable (the first folder where it looks for extensions, for testing) and installed where it looks for
# them: next to polyphone.exe (Windows), <libdir>/polyphone/extensions (Linux) or at the root of the installation
# (macOS, the package choosing /Library/Application Support/Polyphone/extensions). Its metadata hold the version of
# Polyphone, which must be the version loading it: an extension is built again for each version.

# Usage requirements of the extensions: those of the executable, transitive ones included, which they link. Linking the
# executable gives its import library on Windows, -bundle_loader on macOS and nothing on Linux (symbols resolved when
# the library is loaded).
add_library(polyphone_extension_interface INTERFACE)
target_include_directories(polyphone_extension_interface INTERFACE $<TARGET_PROPERTY:polyphone,INCLUDE_DIRECTORIES>)
target_compile_definitions(polyphone_extension_interface INTERFACE $<TARGET_PROPERTY:polyphone,COMPILE_DEFINITIONS>)
target_compile_options(polyphone_extension_interface INTERFACE $<TARGET_PROPERTY:polyphone,COMPILE_OPTIONS>)
target_link_libraries(polyphone_extension_interface INTERFACE
    polyphone
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Svg
    Qt${QT_VERSION_MAJOR}::Network
    Qt${QT_VERSION_MAJOR}::PrintSupport
    Qt${QT_VERSION_MAJOR}::Concurrent)

# Read by polyphone_add_extension(), called from another folder. The version is written as the executable compares it
# (extensionmanager.cpp): "2.7.3", "2.8.0-beta".
if(POLYPHONE_IDENTIFIER)
    set_property(GLOBAL PROPERTY POLYPHONE_EXTENSION_VERSION "${POLYPHONE_VERSION}-${POLYPHONE_IDENTIFIER}")
else()
    set_property(GLOBAL PROPERTY POLYPHONE_EXTENSION_VERSION "${POLYPHONE_VERSION}")
endif()
set_property(GLOBAL PROPERTY POLYPHONE_QT_VERSION_MAJOR ${QT_VERSION_MAJOR})

# polyphone_add_extension(<name> <sources>...): library <name> (polyphone_extension_<something>), whose root object
# implements ExtensionLibrary (extensions/extension_library.h) with the metadata FILE "polyphone_extension.json".
# Sources .ui and .qrc are handled.
function(polyphone_add_extension name)
    get_property(version GLOBAL PROPERTY POLYPHONE_EXTENSION_VERSION)
    get_property(qt_version GLOBAL PROPERTY POLYPHONE_QT_VERSION_MAJOR)
    get_target_property(polyphone_sources polyphone SOURCE_DIR)

    # Qt known in the folder of the extension, for moc, uic and rcc (same Qt as the editor, found in the cache)
    find_package(Qt${qt_version} REQUIRED COMPONENTS Core Gui Widgets Svg Network PrintSupport Concurrent)

    # Metadata read by Polyphone before loading the library, written only if they changed (moc run again otherwise)
    set(metadata ${CMAKE_CURRENT_BINARY_DIR}/${name}_metadata)
    file(WRITE ${metadata}/polyphone_extension.json.tmp "{\n    \"polyphone\": \"${version}\"\n}\n")
    configure_file(${metadata}/polyphone_extension.json.tmp ${metadata}/polyphone_extension.json COPYONLY)

    add_library(${name} MODULE ${ARGN})
    set_target_properties(${name} PROPERTIES
        PREFIX "" # No "lib" (Linux, MinGW): Polyphone looks for polyphone_extension_*
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
        AUTOMOC ON
        AUTOUIC ON
        AUTORCC ON
        LIBRARY_OUTPUT_DIRECTORY $<TARGET_FILE_DIR:polyphone>
        RUNTIME_OUTPUT_DIRECTORY $<TARGET_FILE_DIR:polyphone>)
    target_include_directories(${name} PRIVATE ${metadata})
    target_link_libraries(${name} PRIVATE polyphone_extension_interface)
    target_precompile_headers(${name} PRIVATE ${polyphone_sources}/precompiled_header.h)

    if(WIN32 OR APPLE)
        set(destination .)
    else()
        include(GNUInstallDirs)
        set(destination ${CMAKE_INSTALL_LIBDIR}/polyphone/extensions)
    endif()
    install(TARGETS ${name} LIBRARY DESTINATION ${destination} RUNTIME DESTINATION ${destination})
endfunction()
