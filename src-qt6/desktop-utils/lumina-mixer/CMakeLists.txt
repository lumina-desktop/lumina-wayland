cmake_minimum_required(VERSION 3.16)

# Only when this directory is built on its own (its own repository), not from inside the desktop tree.
# The LibLumina package gives the target libLumina, the variables QT and QT_MIN_VERSION,
# the compiler settings, the install directories and lumina_add_manpage().
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(lumina-mixer VERSION 6.0.0 LANGUAGES CXX)
    find_package(LibLumina 6.0 REQUIRED)
    find_package(Qt6 ${QT_MIN_VERSION} CONFIG REQUIRED COMPONENTS Core Gui Widgets)
endif()

# lumina-desktop-utils/lumina-mixer build
#
# SPDX-License-Identifier: BSD-3-Clause
# SPDX-FileCopyrightText: Copyright 2026 The Lumina Desktop Project

# Audio mixer: volume and mute for output devices, input devices and applications.
# moc is handled by CMAKE_AUTOMOC (set in src-qt6/CMakeLists.txt).

add_executable(lumina-mixer
	main.cpp
	MainWindow.cpp
	MixerRow.cpp
)

# The connection to the sound system (MixerBackend) is in libLumina,
# because the "volume" panel plugin of the desktop uses it as well.

target_link_libraries(
    lumina-mixer
    PRIVATE libLumina ${QT}::Core ${QT}::Gui ${QT}::Widgets
)

lumina_add_manpage(lumina-mixer lumina-mixer.1 1)

install(TARGETS lumina-mixer)
install(FILES lumina-mixer.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES lumina-mixer.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
