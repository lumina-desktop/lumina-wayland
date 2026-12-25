# lumina-core build, CMake edition. EXPERIMENTAL.
#
# SPDX-License-Identifier: BSD-2-Clause
# SPDX-FileCopyrightText: Copyright 2022 Adriaan de Groot <adridg@FreeBSD.org>
cmake_minimum_required(VERSION 3.22 FATAL_ERROR)
project(lumina VERSION 6.0.0 LANGUAGES C CXX)

# The Wayland fork is Qt6 only. The Qt5 tree (src-qt5) lives in the X11 repo.
add_subdirectory(src-qt6)
