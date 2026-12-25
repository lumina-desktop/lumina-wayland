//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
//  Plugin entry point. Selected with
//    QT_WAYLAND_SHELL_INTEGRATION=lumina-layer-shell
//===========================================
#include <QtWaylandClient/private/qwaylandshellintegrationplugin_p.h>
#include "LayerShellIntegration.h"

class LayerShellPlugin : public QtWaylandClient::QWaylandShellIntegrationPlugin {
  Q_OBJECT
  Q_PLUGIN_METADATA(IID QWaylandShellIntegrationFactoryInterface_iid FILE "lumina-layer-shell.json")
public:
  QtWaylandClient::QWaylandShellIntegration *create(const QString &key, const QStringList &paramList) override {
    Q_UNUSED(key);
    Q_UNUSED(paramList);
    return new LayerShellIntegration();
  }
};

#include "LayerShellPlugin.moc"
