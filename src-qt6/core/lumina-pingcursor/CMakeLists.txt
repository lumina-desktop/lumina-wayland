cmake_minimum_required(VERSION 3.16)

# Only when this directory is built on its own (its own repository), not from inside the desktop tree.
# This program does not link the Lumina library. The LibLumina package is used at build time
# only: for the variables QT and QT_MIN_VERSION, the compiler settings and the install directories.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(lumina-pingcursor VERSION 6.0.0 LANGUAGES CXX)
    find_package(LibLumina 6.0 REQUIRED)
    find_package(Qt6 ${QT_MIN_VERSION} CONFIG REQUIRED COMPONENTS Core Gui Widgets)
endif()

# lumina-core/lumina-pingcursor build, CMake edition. EXPERIMENTAL.
#
# SPDX-License-Identifier: BSD-2-Clause
# SPDX-FileCopyrightText: Copyright 2022 Adriaan de Groot <adridg@FreeBSD.org>

add_executable(lumina-pingcursor main.cpp)
target_link_libraries(lumina-pingcursor PRIVATE ${QT}::Core ${QT}::Gui ${QT}::Widgets)
install(TARGETS lumina-pingcursor)
