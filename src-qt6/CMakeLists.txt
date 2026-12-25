cmake_minimum_required(VERSION 3.16)
# Version 6: the Wayland desktop takes the major version of Qt
project(lumina-desktop VERSION 6.0.0 LANGUAGES C CXX)

# CMake Settings (policies to do AUTOMOC as much as possible)
cmake_policy(SET CMP0057 NEW)
cmake_policy(SET CMP0071 NEW)
if(POLICY CMP0177)
    cmake_policy(SET CMP0177 NEW)
endif()

# Common Lumina build settings and helper functions. They belong to the Lumina
# library, so that the programs which are built from their own repositories get
# the same ones through find_package(LibLumina):
#   C++17, AUTOMOC, AUTOUIC, the GNU install directories
#   QT ("Qt6") and QT_MIN_VERSION
#   OS, L_ETCDIR, L_SHAREDIR   (OS detection)
#   lumina_add_manpage(<target> <file> <section>)
#   lumina_wayland_protocol(<list> <file>)
list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/core/libLumina/cmake)
include(LuminaBuild)
include(LuminaWaylandProtocol)

# Qt6 only. (The Qt5 build of this tree was removed: the X11 desktop for Qt5 and Qt6 is a separate repository.)
find_package(
    Qt6
    ${QT_MIN_VERSION}
    CONFIG
    REQUIRED
        Concurrent
        Core
        Core5Compat
        Gui
        Multimedia
        MultimediaWidgets
        Network
        Quick
        Qml
        Svg
        SvgWidgets
        Widgets
        LinguistTools
        DBus
)
# Qt6 GuiPrivate for the theme engine
# (Qt 6.9+ ships GuiPrivate as its own CMake package; older Qt6 defines the Qt6::GuiPrivate target together
# with Qt6::Gui, where find_package(... GuiPrivate) fails although the target exists)
find_package(Qt6 ${QT_MIN_VERSION} QUIET CONFIG COMPONENTS GuiPrivate)
if(TARGET Qt6::GuiPrivate)
    set(LUMINA_HAS_GUIPRIVATE ON)
else()
    set(LUMINA_HAS_GUIPRIVATE OFF)
endif()
message(STATUS "Building with Qt6 (${Qt6Core_VERSION})")

# No X11 or XCB package is looked for: nothing in the Wayland desktop is built against them.
# (L_ETCDIR and L_SHAREDIR are compile definitions of the libLumina target: every program that links it has them.)

# Lumina Components
add_subdirectory(core/libLumina)
add_subdirectory(core)
add_subdirectory(core-utils)
add_subdirectory(desktop-utils)
