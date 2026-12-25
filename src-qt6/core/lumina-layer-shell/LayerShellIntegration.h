//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
//  Qt Wayland shell integration that creates wlr-layer-shell surfaces
//  for windows marked through LuminaLayerShell.h, and passes every other
//  window to Qt's own xdg-shell integration.
//
//  This directory is the only place in Lumina that may include Qt's
//  private Wayland headers.
//===========================================
#ifndef LUMINA_LAYER_SHELL_INTEGRATION_H
#define LUMINA_LAYER_SHELL_INTEGRATION_H

#include <QtWaylandClient/private/qwaylandshellintegration_p.h>
#include <QScopedPointer>

struct zwlr_layer_shell_v1;

class LayerShellIntegration : public QtWaylandClient::QWaylandShellIntegration {
public:
  LayerShellIntegration();
  ~LayerShellIntegration() override;

  bool initialize(QtWaylandClient::QWaylandDisplay *display) override;
  QtWaylandClient::QWaylandShellSurface *createShellSurface(QtWaylandClient::QWaylandWindow *window) override;
  void *nativeResourceForWindow(const QByteArray &resource, QWindow *window) override;

private:
  zwlr_layer_shell_v1 *layerShell = nullptr;
  uint32_t layerShellVersion = 0;
  QScopedPointer<QtWaylandClient::QWaylandShellIntegration> xdgShell;
};

#endif
