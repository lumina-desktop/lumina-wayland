# lumina-core/lumina-layer-shell build.
#
# Qt Wayland shell-integration plugin that lets Lumina create wlr-layer-shell
# surfaces (panels, desktop background). Selected by a program with
#   QT_WAYLAND_SHELL_INTEGRATION=lumina-layer-shell
#
# This directory is the only place in Lumina that may use Qt private headers.
# The plugin is therefore tied to the Qt version it was built against and must
# be rebuilt for each Qt release.
#
# Programs use it through LuminaLayerShell.h (public Qt API only), which is
# a header of the Lumina library. They do not link the plugin.
#
# SPDX-License-Identifier: BSD-3-Clause

find_package(Qt6 ${QT_MIN_VERSION} CONFIG REQUIRED COMPONENTS WaylandClient)
# Qt 6.9 and newer ship the private modules as their own CMake packages.
# Older releases define the private targets together with the public ones.
find_package(Qt6 QUIET CONFIG COMPONENTS WaylandClientPrivate GuiPrivate CorePrivate)

# lumina_wayland_protocol() comes from LuminaWaylandProtocol.cmake (Lumina library)
set(protocol_sources)
lumina_wayland_protocol(protocol_sources ${CMAKE_CURRENT_SOURCE_DIR}/protocols/wlr-layer-shell-unstable-v1.xml)
# layer-shell refers to xdg_popup, so the xdg-shell interface tables are needed too
lumina_wayland_protocol(protocol_sources ${WAYLAND_PROTOCOLS_DIR}/stable/xdg-shell/xdg-shell.xml)

add_library(
    lumina-layer-shell
    MODULE
    LayerShellPlugin.cpp
    LayerShellIntegration.cpp
    LayerSurface.cpp
    ${protocol_sources}
)
target_include_directories(lumina-layer-shell PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(
    lumina-layer-shell
    PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::WaylandClient
        Qt6::WaylandClientPrivate
        Qt6::GuiPrivate
        Qt6::CorePrivate
        PkgConfig::WAYLAND_CLIENT
)
# Qt looks for shell plugins in <plugin path>/wayland-shell-integration/.
# Keeping that layout in the build tree lets QT_PLUGIN_PATH point at it for testing.
set_target_properties(
    lumina-layer-shell
    PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/plugins/wayland-shell-integration
)

# LuminaLayerShell.h, the interface between a program and this plugin, is a header of
# the Lumina library, so that programs outside this repository can use it as well.
# The plugin needs the header only: it does not link the library.
target_include_directories(lumina-layer-shell PRIVATE $<TARGET_PROPERTY:libLumina,INTERFACE_INCLUDE_DIRECTORIES>)

# The plugin must be installed where Qt looks for plugins, as the theme engine's style plugin is
if(NOT QT6_INSTALL_PREFIX OR NOT QT6_INSTALL_PLUGINS)
    message(FATAL_ERROR "Could not determine the Qt plugin directory")
endif()
set(LUMINA_QT_PLUGINDIR ${QT6_INSTALL_PREFIX}/${QT6_INSTALL_PLUGINS})
message(STATUS "Layer-shell plugin path: ${LUMINA_QT_PLUGINDIR}/wayland-shell-integration")
install(TARGETS lumina-layer-shell DESTINATION ${LUMINA_QT_PLUGINDIR}/wayland-shell-integration)
