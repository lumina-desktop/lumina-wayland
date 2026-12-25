# lumina-core-utils/lcc/screensaver build
#
# SPDX-License-Identifier: BSD-3-Clause
# SPDX-FileCopyrightText: Copyright 2026 The Lumina Desktop Project

# LCC Screensaver Module: screensaver, screen lock and display power saving
# UI forms and moc are handled by CMAKE_AUTOUIC / CMAKE_AUTOMOC (set in src-qt6/CMakeLists.txt)
# The screensaver settings are desktop settings (DesktopSettings in libLumina).
# The display power saving time is written to the Lumina Wayfire configuration (LWayfireConfig in libLumina).

add_executable(lcc-screensaver
	main.cpp
	MainWindow.cpp
)

target_link_libraries(
    lcc-screensaver
    PRIVATE libLumina libLuminaWayfire ${QT}::Core ${QT}::Gui ${QT}::Widgets
)

lumina_add_manpage(lcc-screensaver lcc-screensaver.1 1)

install(TARGETS lcc-screensaver)
install(FILES lcc-screensaver.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES lcc-screensaver.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
