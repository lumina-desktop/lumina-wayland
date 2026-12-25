# libLuminaWayfire: reading and writing Lumina's Wayfire configuration.
#
# SPDX-License-Identifier: BSD-3-Clause
# SPDX-FileCopyrightText: Copyright 2026 The Lumina Desktop Project
#
# LWayfireConfig is the one way a settings tool changes an option in Lumina's
# wayfire.ini. LWayfireKeys is the list of keyboard shortcuts and the key
# notation converter. Both are only used inside the desktop repository
# (settings modules, session, display settings, theme tool), so they are a
# small static library here and not part of liblumina.
add_library(
    libLuminaWayfire
    STATIC
    LWayfireConfig.cpp
    LWayfireKeys.cpp
)
set_target_properties(libLuminaWayfire PROPERTIES OUTPUT_NAME luminawayfire POSITION_INDEPENDENT_CODE ON)
target_include_directories(libLuminaWayfire PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(libLuminaWayfire PUBLIC ${QT}::Core ${QT}::Gui)
