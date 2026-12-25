//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
//  One wlr-layer-shell surface, bound to one QWindow.
//===========================================
#ifndef LUMINA_LAYER_SURFACE_H
#define LUMINA_LAYER_SURFACE_H

#include <QtWaylandClient/private/qwaylandshellsurface_p.h>
#include <QSize>

struct zwlr_layer_shell_v1;
struct zwlr_layer_surface_v1;

class LayerSurface : public QtWaylandClient::QWaylandShellSurface {
  Q_OBJECT
public:
  LayerSurface(zwlr_layer_shell_v1 *layerShell, uint32_t protocolVersion, QtWaylandClient::QWaylandWindow *window);
  ~LayerSurface() override;

  bool isExposed() const override;
  void applyConfigure() override;
  void setWindowGeometry(const QRect &rect) override;
  void setWindowSize(const QSize &size) override;
  void attachPopup(QtWaylandClient::QWaylandShellSurface *popup) override;

  bool eventFilter(QObject *object, QEvent *event) override;

  // Called from the protocol listener
  void handleConfigure(uint32_t serial, uint32_t width, uint32_t height);
  void handleClosed();

private:
  void sendSettings();
  void sendSize(const QSize &size);

  zwlr_layer_surface_v1 *layerSurface = nullptr;
  uint32_t version = 0;
  bool configured = false;
  bool closed = false;
  uint32_t pendingSerial = 0;
  QSize pendingSize;
};

#endif
