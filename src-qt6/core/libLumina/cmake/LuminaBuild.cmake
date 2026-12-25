# Common build settings for every Lumina project.
#
# Included by the library's own build and, through the installed LibLumina
# package (find_package(LibLumina)), by the desktop and by each program that
# is built from its own repository. It gives all of them the same settings,
# so that a program's CMakeLists.txt only has to describe the program.
#
# Sets:
#   QT               "Qt6": the prefix of the Qt targets (${QT}::Widgets ...)
#   QT_MIN_VERSION   oldest supported Qt
#   OS, L_ETCDIR, L_SHAREDIR   (from OS-detect.cmake)
#   C++17, AUTOMOC, AUTOUIC, the GNU install directories
# Provides:
#   lumina_add_manpage(<target> <file> <section>)   (LuminaManPage.cmake)
# Not included here, because it needs the Wayland development packages:
#   include(LuminaWaylandProtocol) gives lumina_wayland_protocol()
#
# SPDX-License-Identifier: BSD-3-Clause
# SPDX-FileCopyrightText: Copyright 2026 The Lumina Desktop Project

include_guard(GLOBAL)

include(GNUInstallDirs)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)

# 6.5 is the first Qt release with the public QNativeInterface::QWaylandApplication
set(QT "Qt6")
set(QT_MIN_VERSION 6.5.0)

include("${CMAKE_CURRENT_LIST_DIR}/OS-detect.cmake" NO_POLICY_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/LuminaManPage.cmake")
