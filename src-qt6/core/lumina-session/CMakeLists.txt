# lumina-core/lumina-session build, CMake edition. EXPERIMENTAL.
#
# SPDX-License-Identifier: BSD-2-Clause
# SPDX-FileCopyrightText: Copyright 2022 Adriaan de Groot <adridg@FreeBSD.org>

add_executable(start-lumina-desktop main.cpp session.cpp)

lumina_add_manpage(start-lumina-desktop start-lumina-desktop.8 8)

target_link_libraries(
    start-lumina-desktop
    PRIVATE libLumina libLuminaWayfire ${QT}::Core ${QT}::Widgets
)

install(TARGETS start-lumina-desktop)
# Default Wayfire configuration. Copied into the user's settings on first login.
install(FILES wayfire.ini DESTINATION ${CMAKE_INSTALL_DATADIR}/lumina-desktop/)

