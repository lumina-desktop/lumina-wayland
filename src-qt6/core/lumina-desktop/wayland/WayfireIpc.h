//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
//  Minimal client for the Wayfire IPC socket (plugins "ipc" and "ipc-rules").
//  A message is a 4 byte length in host byte order followed by JSON text:
//    request   {"method": "<name>", "data": {...}}
//    response  a JSON value, with an "error" member on failure
//  This is the only Wayfire-specific code in the probe.
//===========================================
#ifndef LUMINA_WAYFIRE_IPC_H
#define LUMINA_WAYFIRE_IPC_H

#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalSocket>
#include <QString>

class WayfireIpc {
public:
  // The socket path Wayfire exports as WAYFIRE_SOCKET. Empty when not set.
  static QString socketPath();

  bool connectToWayfire();
  bool isConnected() const;

  // Sends one request and waits for the answer. On failure the returned
  // document is null and errorText says why.
  QJsonDocument call(const QString &method, const QJsonObject &data = QJsonObject());
  QString errorText;

private:
  bool readExactly(char *buffer, qint64 size);
  QLocalSocket socket;
};

#endif
