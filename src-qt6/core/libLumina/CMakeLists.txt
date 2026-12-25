# liblumina: the library used by the Lumina desktop and by the Lumina programs.
#
# SPDX-License-Identifier: BSD-2-Clause
# SPDX-FileCopyrightText: Copyright 2022 Adriaan de Groot <adridg@FreeBSD.org>
#
# The library links Qt only. It is a static library: every program holds the
# copy it was built with, so a change here never breaks an installed program.
#
# This file works in two ways:
# - on its own (its own repository): it builds and installs the library, its
#   headers and a CMake package, which programs use with find_package(LibLumina).
# - from inside the desktop tree with add_subdirectory(): it only builds the
#   library for that tree and installs nothing.
cmake_minimum_required(VERSION 3.16)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(liblumina VERSION 6.0.0 LANGUAGES CXX)
    set(LIBLUMINA_STANDALONE ON)
else()
    set(LIBLUMINA_STANDALONE OFF)
endif()

# Common settings: C++17, AUTOMOC, QT, QT_MIN_VERSION, OS, L_ETCDIR, L_SHAREDIR
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/LuminaBuild.cmake)

find_package(
    Qt6
    ${QT_MIN_VERSION}
    CONFIG
    REQUIRED
        Concurrent
        Core
        Core5Compat
        Gui
        MultimediaWidgets
        Svg
        Widgets
)

add_library(
    libLumina
    STATIC
    DesktopSettings.cpp
    LDesktopUtils.cpp
    LFileInfo.cpp
    LIconCache.cpp
    LUtils.cpp
    LVideoLabel.cpp
    LVideoSurface.cpp
    LVideoWidget.cpp
    LuminaSingleApplication.cpp
    LuminaThemes.cpp
    LuminaXDG.cpp
    ResizeMenu.cpp
    XDGMime.cpp
    # Header-only classes
    ExternalProcess.h
    MixerBackend.h
)
# The file is liblumina.a (without this it would be liblibLumina.a)
set_target_properties(libLumina PROPERTIES OUTPUT_NAME lumina POSITION_INDEPENDENT_CODE ON)

# Sound mixer backend, used by lumina-mixer and by the "volume" panel plugin.
# The sound system differs between operating systems. Each one has a source
# file with a subclass of MixerBackend and with MixerBackend::create().
# To add a system: write MixerBackend-<name>.cpp and add a branch here.
if(CMAKE_SYSTEM_NAME MATCHES "Linux")
    target_sources(libLumina PRIVATE MixerBackend-pactl.cpp)
else()
    target_sources(libLumina PRIVATE MixerBackend-none.cpp)
endif()

#(not every detected OS has its own backend - e.g. Fedora - so fall back to the generic Linux one, as qmake did)
if (NOT OS MATCHES "Unknown" AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/LuminaOS-${OS}.cpp)
    target_sources(libLumina PRIVATE LuminaOS-${OS}.cpp)
elseif (CMAKE_SYSTEM_NAME MATCHES "Linux")
    target_sources(libLumina PRIVATE LuminaOS-Linux.cpp)
else()
    target_sources(libLumina PRIVATE LuminaOS-template.cpp)
endif()

target_include_directories(
    libLumina
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/liblumina>
)
# Version string comes from project(): this file's when built alone, the desktop tree's otherwise
target_compile_definitions(libLumina PRIVATE LUMINA_VERSION="${PROJECT_VERSION}")
# The directories of Lumina's global settings and data files. They are used in the
# library and in a few programs, so every program that links the library gets them.
target_compile_definitions(
    libLumina
    PUBLIC
        "L_ETCDIR=QStringLiteral(\"${L_ETCDIR}\")"
        "L_SHAREDIR=QStringLiteral(\"${L_SHAREDIR}\")"
)
# Qt6::Core5Compat provides QTextCodec, QRegExp, and other removed Qt5 classes
target_link_libraries(
    libLumina
    PUBLIC
        Qt6::Concurrent
        Qt6::Core
        Qt6::Core5Compat
        Qt6::MultimediaWidgets
        Qt6::Svg
        Qt6::Widgets
)

if(LIBLUMINA_STANDALONE)
    include(CMakePackageConfigHelpers)
    set(package_dir ${CMAKE_INSTALL_LIBDIR}/cmake/LibLumina)

    install(TARGETS libLumina EXPORT LibLuminaTargets ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
    file(GLOB public_headers ${CMAKE_CURRENT_SOURCE_DIR}/*.h)
    install(FILES ${public_headers} DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/liblumina)
    install(EXPORT LibLuminaTargets DESTINATION ${package_dir})

    configure_package_config_file(
        cmake/LibLuminaConfig.cmake.in
        ${CMAKE_CURRENT_BINARY_DIR}/LibLuminaConfig.cmake
        INSTALL_DESTINATION ${package_dir}
    )
    # A program asks for the oldest version it builds with. Within one major version the library only adds.
    write_basic_package_version_file(
        ${CMAKE_CURRENT_BINARY_DIR}/LibLuminaConfigVersion.cmake
        COMPATIBILITY SameMajorVersion
    )
    install(
        FILES
            ${CMAKE_CURRENT_BINARY_DIR}/LibLuminaConfig.cmake
            ${CMAKE_CURRENT_BINARY_DIR}/LibLuminaConfigVersion.cmake
            cmake/LuminaBuild.cmake
            cmake/OS-detect.cmake
            cmake/LuminaManPage.cmake
            cmake/LuminaWaylandProtocol.cmake
        DESTINATION ${package_dir}
    )
endif()
