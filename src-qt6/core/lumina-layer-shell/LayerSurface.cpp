//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#include "LayerSurface.h"
#include "LuminaLayerShell.h"

#include <QtWaylandClient/private/qwaylandwindow_p.h>
#include <QtWaylandClient/private/qwaylandscreen_p.h>
#include <QDynamicPropertyChangeEvent>
#include <QMargins>
#include <QDebug>
#include <any>

#include "LayerShellProtocol.h"

// ---- protocol listener ----
static void configureCallback(void *data, zwlr_layer_surface_v1 *, uint32_t serial, uint32_t width, uint32_t height){
  static_cast<LayerSurface*>(data)->handleConfigure(serial, width, height);
}

static void closedCallback(void *data, zwlr_layer_surface_v1 *){
  static_cast<LayerSurface*>(data)->handleClosed();
}

static const zwlr_layer_surface_v1_listener surfaceListener = { configureCallback, closedCallback };

// ---- LayerSurface ----
LayerSurface::LayerSurface(zwlr_layer_shell_v1 *layerShell, uint32_t protocolVersion, QtWaylandClient::QWaylandWindow *waylandWindow)
  : QtWaylandClient::QWaylandShellSurface(waylandWindow){
  version = protocolVersion;
  QWindow *qtWindow = waylandWindow->window();

  int layer = qtWindow->property(LuminaLayerShell::propertyLayer()).toInt();
  QString scope = qtWindow->property(LuminaLayerShell::propertyScope()).toString();
  if(scope.isEmpty()){ scope = QStringLiteral("lumina"); }

  // A null output lets the compositor choose. Use the window's screen when there is one.
  wl_output *output = nullptr;
  QtWaylandClient::QWaylandScreen *screen = waylandWindow->waylandScreen();
  if(screen != nullptr){ output = screen->output(); }

  layerSurface = zwlr_layer_shell_v1_get_layer_surface(layerShell, waylandWindow->wlSurface(), output,
                                                       uint32_t(layer), scope.toUtf8().constData());
  zwlr_layer_surface_v1_add_listener(layerSurface, &surfaceListener, this);
  sendSettings();
  // The surface is committed without a buffer by Qt after this constructor returns.
  // The compositor then answers with the first configure event.

  qtWindow->installEventFilter(this);
}

LayerSurface::~LayerSurface(){
  zwlr_layer_surface_v1_destroy(layerSurface);
}

bool LayerSurface::isExposed() const {
  return configured && !closed;
}

void LayerSurface::handleConfigure(uint32_t serial, uint32_t width, uint32_t height){
  pendingSerial = serial;
  pendingSize = QSize(int(width), int(height));
  if(!configured){
    // First configure: nothing is being drawn yet, apply at once
    applyConfigure();
    configured = true;
    window()->updateExposure();
  }else{
    applyConfigureWhenPossible();
  }
}

void LayerSurface::handleClosed(){
  // The compositor removed the surface, for example because its output went away
  closed = true;
  window()->window()->close();
}

void LayerSurface::applyConfigure(){
  // A zero in the configure event means the client chooses that dimension
  QSize size = window()->window()->size();
  if(pendingSize.width() > 0){ size.setWidth(pendingSize.width()); }
  if(pendingSize.height() > 0){ size.setHeight(pendingSize.height()); }
  resizeFromApplyConfigure(size);
  zwlr_layer_surface_v1_ack_configure(layerSurface, pendingSerial);
}

void LayerSurface::setWindowGeometry(const QRect &rect){
  sendSize(rect.size());
}

void LayerSurface::setWindowSize(const QSize &size){
  sendSize(size);
}

void LayerSurface::attachPopup(QtWaylandClient::QWaylandShellSurface *popup){
  // Qt's xdg-shell creates the xdg_popup with no parent and then asks the
  // parent's shell surface to adopt it. Layer-shell does that with get_popup.
  std::any role = popup->surfaceRole();
  ::xdg_popup **popupRole = std::any_cast< ::xdg_popup* >(&role);
  if(popupRole == nullptr || *popupRole == nullptr){
    qWarning() << "lumina-layer-shell: popup has no xdg_popup role, it cannot be attached to the layer surface";
    return;
  }
  zwlr_layer_surface_v1_get_popup(layerSurface, *popupRole);
}

bool LayerSurface::eventFilter(QObject *object, QEvent *event){
  if(event->type() == QEvent::DynamicPropertyChange){
    QDynamicPropertyChangeEvent *change = static_cast<QDynamicPropertyChangeEvent*>(event);
    if(change->propertyName().startsWith("lumina_layer_")){
      sendSettings();
      // The new state takes effect on the next commit
      if(configured){ window()->commit(); }
    }
  }
  return QtWaylandClient::QWaylandShellSurface::eventFilter(object, event);
}

void LayerSurface::sendSettings(){
  QWindow *qtWindow = window()->window();
  int anchors = qtWindow->property(LuminaLayerShell::propertyAnchors()).toInt();
  int zone = qtWindow->property(LuminaLayerShell::propertyZone()).toInt();
  int keyboard = qtWindow->property(LuminaLayerShell::propertyKeyboard()).toInt();
  QMargins margins = qtWindow->property(LuminaLayerShell::propertyMargins()).value<QMargins>();

  // on_demand needs version 4. Older compositors only know none and exclusive.
  if(keyboard == LuminaLayerShell::KeyboardOnDemand && version < 4){ keyboard = LuminaLayerShell::KeyboardNone; }

  zwlr_layer_surface_v1_set_anchor(layerSurface, uint32_t(anchors));
  zwlr_layer_surface_v1_set_exclusive_zone(layerSurface, zone);
  zwlr_layer_surface_v1_set_margin(layerSurface, margins.top(), margins.right(), margins.bottom(), margins.left());
  zwlr_layer_surface_v1_set_keyboard_interactivity(layerSurface, uint32_t(keyboard));
  sendSize(qtWindow->size());
}

void LayerSurface::sendSize(const QSize &size){
  int anchors = window()->window()->property(LuminaLayerShell::propertyAnchors()).toInt();
  bool stretchWidth = (anchors & LuminaLayerShell::AnchorLeft) && (anchors & LuminaLayerShell::AnchorRight);
  bool stretchHeight = (anchors & LuminaLayerShell::AnchorTop) && (anchors & LuminaLayerShell::AnchorBottom);
  // Zero means "the compositor decides", which is only allowed when anchored to both opposite edges
  int width = stretchWidth ? 0 : qMax(1, size.width());
  int height = stretchHeight ? 0 : qMax(1, size.height());
  zwlr_layer_surface_v1_set_size(layerSurface, uint32_t(width), uint32_t(height));
}
