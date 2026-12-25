//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#include "LayerShellIntegration.h"
#include "LayerSurface.h"
#include "LuminaLayerShell.h"

#include <QtWaylandClient/private/qwaylanddisplay_p.h>
#include <QtWaylandClient/private/qwaylandwindow_p.h>
#include <QtWaylandClient/private/qwaylandshellintegrationfactory_p.h>
#include <QDebug>

#include "LayerShellProtocol.h"

// Highest protocol version this code was written against
static const uint32_t supportedVersion = 4;

LayerShellIntegration::LayerShellIntegration(){
}

LayerShellIntegration::~LayerShellIntegration(){
  if(layerShell != nullptr){
    // The destroy request was added in version 3
    if(layerShellVersion >= 3){ zwlr_layer_shell_v1_destroy(layerShell); }
    else{ wl_proxy_destroy(reinterpret_cast<wl_proxy*>(layerShell)); }
  }
}

bool LayerShellIntegration::initialize(QtWaylandClient::QWaylandDisplay *display){
  // Normal windows (dialogs, menus, tooltips) are handled by Qt's xdg-shell
  xdgShell.reset(QtWaylandClient::QWaylandShellIntegrationFactory::create(QStringLiteral("xdg-shell"), display));
  if(xdgShell.isNull()){
    qWarning() << "lumina-layer-shell: could not load the xdg-shell integration";
    return false;
  }
  // Find the layer-shell global
  const QList<QtWaylandClient::QWaylandDisplay::RegistryGlobal> globals = display->globals();
  for(const QtWaylandClient::QWaylandDisplay::RegistryGlobal &global : globals){
    if(global.interface != QLatin1String("zwlr_layer_shell_v1")){ continue; }
    layerShellVersion = qMin(global.version, supportedVersion);
    layerShell = static_cast<zwlr_layer_shell_v1*>(
        wl_registry_bind(global.registry, global.id, &zwlr_layer_shell_v1_interface, layerShellVersion) );
    break;
  }
  if(layerShell == nullptr){
    // Still usable: every window becomes a normal window
    qWarning() << "lumina-layer-shell: the compositor does not offer zwlr_layer_shell_v1";
  }
  return true;
}

QtWaylandClient::QWaylandShellSurface *LayerShellIntegration::createShellSurface(QtWaylandClient::QWaylandWindow *window){
  bool wantsLayer = window->window()->property(LuminaLayerShell::propertyEnabled()).toBool();
  if(wantsLayer && layerShell != nullptr){
    return new LayerSurface(layerShell, layerShellVersion, window);
  }
  return xdgShell->createShellSurface(window);
}

void *LayerShellIntegration::nativeResourceForWindow(const QByteArray &resource, QWindow *window){
  return xdgShell->nativeResourceForWindow(resource, window);
}
