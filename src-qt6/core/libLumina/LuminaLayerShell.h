//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
//  Application-side settings for the lumina-layer-shell plugin.
//  This header is the whole interface between a program and the plugin.
//  A program marks a QWindow with dynamic properties before it is shown.
//  The plugin reads them when the window is created and again whenever
//  one of them changes. The program does not link against the plugin.
//===========================================
#ifndef LUMINA_LAYER_SHELL_H
#define LUMINA_LAYER_SHELL_H

#include <QWindow>
#include <QMargins>
#include <QString>
#include <QVariant>

namespace LuminaLayerShell {

// Values match the zwlr_layer_shell_v1 "layer" enum
enum Layer { LayerBackground = 0, LayerBottom = 1, LayerTop = 2, LayerOverlay = 3 };

// Values match the zwlr_layer_surface_v1 "anchor" bitfield
enum Anchor { AnchorTop = 1, AnchorBottom = 2, AnchorLeft = 4, AnchorRight = 8 };

// Values match the zwlr_layer_surface_v1 "keyboard_interactivity" enum
enum Keyboard { KeyboardNone = 0, KeyboardExclusive = 1, KeyboardOnDemand = 2 };

// Property names
inline const char *propertyEnabled() { return "lumina_layer_enabled"; }     // bool
inline const char *propertyLayer() { return "lumina_layer_layer"; }         // int (Layer)
inline const char *propertyAnchors() { return "lumina_layer_anchors"; }     // int (Anchor flags)
inline const char *propertyZone() { return "lumina_layer_zone"; }           // int (exclusive zone)
inline const char *propertyKeyboard() { return "lumina_layer_keyboard"; }   // int (Keyboard)
inline const char *propertyMargins() { return "lumina_layer_margins"; }     // QMargins
inline const char *propertyScope() { return "lumina_layer_scope"; }         // QString (namespace)

// Mark a window as a layer surface. Call before the window is shown.
// The layer, the scope and the output are fixed once the surface exists.
// The window is placed on the output of QWindow::screen().
inline void setup(QWindow *window, Layer layer, int anchors, int zone, const QString &scope){
  window->setProperty(propertyLayer(), int(layer));
  window->setProperty(propertyAnchors(), anchors);
  window->setProperty(propertyZone(), zone);
  window->setProperty(propertyScope(), scope);
  window->setProperty(propertyEnabled(), true);
}

// These may be called at any time, also after the window is shown.
inline void setAnchors(QWindow *window, int anchors){ window->setProperty(propertyAnchors(), anchors); }
inline void setExclusiveZone(QWindow *window, int zone){ window->setProperty(propertyZone(), zone); }
inline void setKeyboard(QWindow *window, Keyboard mode){ window->setProperty(propertyKeyboard(), int(mode)); }
inline void setMargins(QWindow *window, const QMargins &margins){ window->setProperty(propertyMargins(), QVariant::fromValue(margins)); }

} // namespace LuminaLayerShell

#endif
