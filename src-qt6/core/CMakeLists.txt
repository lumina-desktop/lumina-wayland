# Lumina Components
add_subdirectory(libLuminaWayfire)
add_subdirectory(lumina-layer-shell)
add_subdirectory(lumina-desktop)
add_subdirectory(lumina-session)
add_subdirectory(lumina-open)
add_subdirectory(lumina-info)
add_subdirectory(lumina-pingcursor)
# add_subdirectory(lumina-desktop-unified)  # DISABLED - requires src-cpp framework
add_subdirectory(lumina-theme-engine)
add_subdirectory(menu-scripts)
# (The old "themes" and "colors" template directories are no longer installed:
#  the theme engine has its own style sheets and color schemes, and nothing reads the old files.)

# Additional files

install(
    FILES xtrafiles/globs2
    DESTINATION ${CMAKE_INSTALL_DATADIR}/lumina-desktop
)

# Lumina's own icons (the "lumina-icons" theme) live outside of core, but are
# installed along with it. They are the default icon theme
# (LXDG::defaultIconTheme() in libLumina). The theme holds a few dozen icons and
# inherits all the others from Breeze, which comes from its own package:
# packages of Lumina need a dependency on the Breeze icon theme.
# The material-design themes in ../../icon-theme are no longer used.
add_subdirectory(../../icon-theme icon-themes)
