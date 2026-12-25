//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#include "WayfireIpc.h"

#include <cstdint>
#include <cstring>

static const int waitMilliseconds = 2000;
static const uint32_t largestMessage = 16 * 1024 * 1024;

QString WayfireIpc::socketPath(){
  return qEnvironmentVariable("WAYFIRE_SOCKET");
}

bool WayfireIpc::connectToWayfire(){
  QString path = socketPath();
  if(path.isEmpty()){
    errorText = "WAYFIRE_SOCKET is not set. The Wayfire \"ipc\" plugin is not loaded, or this is not Wayfire.";
    return false;
  }
  socket.connectToServer(path);
  if(!socket.waitForConnected(waitMilliseconds)){
    errorText = "Could not connect to " + path + ": " + socket.errorString();
    return false;
  }
  return true;
}

bool WayfireIpc::isConnected() const {
  return socket.state() == QLocalSocket::ConnectedState;
}

bool WayfireIpc::readExactly(char *buffer, qint64 size){
  qint64 received = 0;
  while(received < size){
    if(socket.bytesAvailable() == 0 && !socket.waitForReadyRead(waitMilliseconds)){ return false; }
    qint64 count = socket.read(buffer + received, size - received);
    if(count < 0){ return false; }
    received += count;
  }
  return true;
}

QJsonDocument WayfireIpc::call(const QString &method, const QJsonObject &data){
  errorText.clear();
  if(!isConnected() && !connectToWayfire()){ return QJsonDocument(); }

  QJsonObject request;
  request.insert("method", method);
  request.insert("data", data);
  QByteArray body = QJsonDocument(request).toJson(QJsonDocument::Compact);
  uint32_t length = uint32_t(body.size());
  socket.write(reinterpret_cast<const char*>(&length), sizeof(length));
  socket.write(body);
  if(!socket.waitForBytesWritten(waitMilliseconds)){
    errorText = "Could not send the request: " + socket.errorString();
    return QJsonDocument();
  }

  uint32_t answerLength = 0;
  if(!readExactly(reinterpret_cast<char*>(&answerLength), sizeof(answerLength)) || answerLength > largestMessage){
    errorText = "No valid answer to " + method;
    return QJsonDocument();
  }
  QByteArray answer(int(answerLength), '\0');
  if(!readExactly(answer.data(), answerLength)){
    errorText = "The answer to " + method + " was cut short";
    return QJsonDocument();
  }
  QJsonParseError parseError;
  QJsonDocument document = QJsonDocument::fromJson(answer, &parseError);
  if(document.isNull()){
    errorText = "The answer to " + method + " is not JSON: " + parseError.errorString();
    return QJsonDocument();
  }
  if(document.isObject() && document.object().contains("error")){
    errorText = method + " failed: " + document.object().value("error").toString();
  }
  return document;
}
