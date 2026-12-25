# How to build and install the Lumina Wayland desktop

This tree builds the Wayland version of Lumina. It is Qt6 only, uses CMake, and runs on the Wayfire compositor. No X11 or XCB library is needed.

Linux is the tested platform (Arch Linux). FreeBSD is not yet verified.

## 1. Build dependencies

| Need | Version |
| --- | --- |
| C++17 compiler (GCC or Clang) | |
| CMake | 3.22 or newer |
| Ninja or Make | |
| pkg-config | |
| Qt6 | 6.5 or newer |
| wayland (libwayland-client, wayland-scanner) | |
| wayland-protocols | |

Qt6 modules: Core, Gui, Widgets, Concurrent, Core5Compat, DBus, Multimedia, MultimediaWidgets, Network, PrintSupport, Qml, Quick, Svg, SvgWidgets, WaylandClient and LinguistTools.

The Qt private headers for Core, Gui and WaylandClient are also required, because the layer-shell plugin uses them. Some distributions ship them in separate packages (Debian and Ubuntu: `qt6-base-private-dev` and `qt6-wayland-private-dev`).

Arch Linux:

```
sudo pacman -S --needed base-devel cmake ninja qt6-base qt6-5compat qt6-declarative \
    qt6-multimedia qt6-svg qt6-tools qt6-wayland wayland wayland-protocols
```

## 2. Runtime dependencies

Required:

| Program | Purpose |
| --- | --- |
| Wayfire 0.11.0 or newer | The compositor. `start-lumina-desktop` does not start without it. |
| Breeze icon theme | The default `lumina-icons` theme inherits most icons from Breeze. |
| D-Bus (`dbus-run-session`) | Session bus. |

Recommended. The desktop runs without these, but the named function is missing:

| Program | Purpose |
| --- | --- |
| swaylock (or swaylock-effects for a clock on the lock screen) | Screen lock |
| mako | Desktop notifications |
| wl-clip-persist | Keeps the clipboard after the source program closes |
| qterminal | Default terminal |
| pactl (libpulse) | Volume panel plugin and lumina-mixer |
| Xwayland | X11 applications |
| xdg-user-dirs | Creates the standard home folders |
| brightnessctl | Screen brightness when the backlight device is not writable |

Arch Linux:

```
sudo pacman -S --needed wayfire breeze-icons dbus swaylock mako wl-clip-persist \
    qterminal libpulse xorg-xwayland xdg-user-dirs brightnessctl
```

## 3. Compile

Run these from the top of the repository:

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build
```

Leave out `-G Ninja` to use Make. The default install prefix is `/usr/local` when `-DCMAKE_INSTALL_PREFIX` is not given.

## 4. Install

```
sudo cmake --install build
```

Two Qt plugins are installed into the plugin directory of the Qt6 that was used for the build (for example `/usr/lib/qt6/plugins`), whatever the install prefix is: the layer-shell plugin and the theme engine plugins. The desktop cannot draw its panels without the layer-shell plugin.

Rebuild and reinstall Lumina after every Qt update, because the layer-shell plugin is tied to the Qt version it was built against.

Remove any older Lumina install first. An old `start-lumina-desktop` or `lumina-desktop` in `/usr/local/bin` takes priority over a new one in `/usr/bin` and starts the old X11 desktop.

## 5. Start the desktop

Use one of these:

- Choose "Lumina" in the login manager. The session file is installed to `<prefix>/share/wayland-sessions/Lumina-DE.desktop`.
- Log in on a text console and run `start-lumina-desktop`.

Do not start it from a terminal inside another graphical session. Wayfire then runs nested, which fails on machines without 3D acceleration.

On first login the default Wayfire configuration is copied to `~/.config/lumina-desktop/wayfire.ini`.

## 6. Known limit

Wayfire 0.11.0 has a fault where window title bars stop responding after a drag and drop that nothing accepts. It is fixed by Wayfire commit `e268d4e5`, which is in no release yet. Use a Wayfire build that contains that commit to avoid it.
