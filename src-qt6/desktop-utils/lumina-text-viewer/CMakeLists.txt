cmake_minimum_required(VERSION 3.16)

# Only when this directory is built on its own (its own repository), not from inside the desktop tree.
# This program does not link the Lumina library. The LibLumina package is used at build time
# only: for the variables QT and QT_MIN_VERSION, the compiler settings, the install
# directories and lumina_add_manpage().
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(lumina-text-viewer VERSION 6.0.0 LANGUAGES CXX)
    find_package(LibLumina 6.0 REQUIRED)
    find_package(Qt6 ${QT_MIN_VERSION} CONFIG REQUIRED COMPONENTS Core Gui Widgets)
endif()

# lumina-desktop-utils/lumina-text-viewer build
#
# SPDX-License-Identifier: BSD-3-Clause
# SPDX-FileCopyrightText: Copyright 2026 The Lumina Desktop Project

# Quick text viewer: a directory tree, the text files of the chosen directory,
# and the content of the chosen file.
# The UI form and moc are handled by CMAKE_AUTOUIC / CMAKE_AUTOMOC (set in src-qt6/CMakeLists.txt).
# The program uses Qt only; it does not need libLumina.

add_executable(lumina-text-viewer
	main.cpp
	ltv.cpp
)

target_link_libraries(
    lumina-text-viewer
    PRIVATE ${QT}::Core ${QT}::Gui ${QT}::Widgets
)

lumina_add_manpage(lumina-text-viewer lumina-text-viewer.1 1)

install(TARGETS lumina-text-viewer)
install(FILES lumina-text-viewer.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
