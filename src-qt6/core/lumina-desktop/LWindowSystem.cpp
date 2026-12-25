//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#include "LWindowSystem.h"

#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDebug>

#include <LuminaXDG.h>

#include <wayland-client.h>

// ---- registry listener ----
static void globalAdded(void *data, wl_registry *registry, uint32_t name, const char *interface, uint32_t version){
  static_cast<LWindowSystem*>(data)->registryGlobal(registry, name, interface, version);
}

static void globalRemoved(void *, wl_registry *, uint32_t){
}

static const wl_registry_listener registryListener = { globalAdded, globalRemoved };

// ---- LWindowSystem ----
LWindowSystem::LWindowSystem(QObject *parent) : QObject(parent){
  registry = 0;
  seat = 0;
  gridWidth = gridHeight = 1;
  gridX = gridY = 0;
  outputId = -1;
  eventSocket = 0;
  toplevels = new ToplevelTracker(this);
  connect(toplevels, SIGNAL(windowsChanged()), this, SIGNAL(WindowListChanged()) );
  workspaces = new WorkspaceTracker(this);
  connect(workspaces, SIGNAL(workspacesChanged()), this, SLOT(protocolWorkspacesChanged()) );
  idleTracker = new IdleTracker(this);
  connect(idleTracker, SIGNAL(idle()), this, SIGNAL(SessionIdle()) );
  connect(idleTracker, SIGNAL(resumed()), this, SIGNAL(SessionActive()) );
  lockIdleTracker = new IdleTracker(this);
  connect(lockIdleTracker, SIGNAL(idle()), this, SIGNAL(SessionIdleLock()) );
  //Qt uses the desktop file name, or else the program name, as the application ID of its own windows
  ownAppId = QGuiApplication::desktopFileName();
  if(ownAppId.isEmpty()){ ownAppId = "lumina-desktop"; }

  //Public Qt API for the Wayland connection (Qt 6.5 and newer)
  QNativeInterface::QWaylandApplication *wayland = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>();
  if(wayland == 0){
    qWarning() << "Lumina is not running as a Wayland client: the window list and the workspaces are not available";
    return;
  }
  seat = wayland->seat();
  //The answers to this request arrive through the Qt event loop
  registry = wl_display_get_registry(wayland->display());
  wl_registry_add_listener(registry, &registryListener, this);
  watchWayfireEvents();
}

LWindowSystem::~LWindowSystem(){
  if(registry != 0){ wl_registry_destroy(registry); }
}

void LWindowSystem::registryGlobal(wl_registry *reg, uint32_t name, const char *interface, uint32_t version){
  if(toplevels->bindGlobal(reg, name, interface, version)){ return; }
  if(workspaces->bindGlobal(reg, name, interface, version)){ return; }
  //Both idle trackers bind the idle protocol
  idleTracker->bindGlobal(reg, name, interface, version);
  lockIdleTracker->bindGlobal(reg, name, interface, version);
}

void LWindowSystem::WatchIdle(int saverSeconds, int lockSeconds){
  idleTracker->setTimeout(saverSeconds, seat);
  lockIdleTracker->setTimeout(lockSeconds, seat);
}

ToplevelWindow* LWindowSystem::findWindow(WId win){
  //Only hand back pointers which are still in the list: the window may have closed in the meantime
  const QList<ToplevelWindow*> windows = toplevels->windows();
  for(ToplevelWindow *window : windows){
    if(WId(quintptr(window)) == win){ return window; }
  }
  return 0;
}

// ===================
//  WINDOW INFORMATION
// ===================
QList<WId> LWindowSystem::WindowList(){
  QList<WId> list;
  const QList<ToplevelWindow*> windows = toplevels->windows();
  for(ToplevelWindow *window : windows){
    if(window->appId == ownAppId){ continue; } //the desktop's own dialogs do not belong in the task manager
    if(window->appId.isEmpty() && window->title.isEmpty()){ continue; } //announced, but no information yet
    list << WId(quintptr(window));
  }
  return list;
}

WId LWindowSystem::ActiveWindow(){
  const QList<ToplevelWindow*> windows = toplevels->windows();
  for(ToplevelWindow *window : windows){
    if(window->activated && window->appId != ownAppId){ return WId(quintptr(window)); }
  }
  return 0;
}

QString LWindowSystem::WindowClass(WId win){
  ToplevelWindow *window = findWindow(win);
  if(window == 0){ return ""; }
  return window->appId;
}

QString LWindowSystem::WindowName(WId win){
  ToplevelWindow *window = findWindow(win);
  if(window == 0){ return ""; }
  return window->title;
}

QIcon LWindowSystem::WindowIcon(WId win){
  //The protocol carries no icon. Use the icon named after the application ID,
  // also trying the last part of a reverse-DNS ID ("org.kde.konsole" -> "konsole").
  QString appId = WindowClass(win);
  if(appId.isEmpty()){ return QIcon(); }
  QIcon icon = LXDG::findIcon(appId, "");
  if(icon.isNull()){ icon = LXDG::findIcon(appId.section(".",-1).toLower(), ""); }
  return icon;
}

LWindowSystem::WINDOWVISIBILITY LWindowSystem::WindowState(WId win){
  ToplevelWindow *window = findWindow(win);
  if(window == 0){ return IGNORE; }
  if(window->minimized){ return INVISIBLE; }
  if(window->activated){ return ACTIVE; }
  return VISIBLE;
}

bool LWindowSystem::WindowIsMaximized(WId win){
  ToplevelWindow *window = findWindow(win);
  return (window != 0 && window->maximized);
}

bool LWindowSystem::WindowIsFullscreen(WId win){
  ToplevelWindow *window = findWindow(win);
  return (window != 0 && window->fullscreen);
}

// ===================
//  WINDOW ACTIONS
// ===================
void LWindowSystem::ActivateWindow(WId win){
  ToplevelWindow *window = findWindow(win);
  if(window == 0 || seat == 0){ return; }
  toplevels->activate(window, seat);
}

void LWindowSystem::MinimizeWindow(WId win){
  ToplevelWindow *window = findWindow(win);
  if(window == 0){ return; }
  toplevels->setMinimized(window, true);
}

void LWindowSystem::RestoreWindow(WId win){
  ToplevelWindow *window = findWindow(win);
  if(window == 0){ return; }
  toplevels->setMinimized(window, false);
  if(seat != 0){ toplevels->activate(window, seat); }
}

void LWindowSystem::MaximizeWindow(WId win){
  ToplevelWindow *window = findWindow(win);
  if(window == 0){ return; }
  toplevels->setMaximized(window, !window->maximized);
}

void LWindowSystem::CloseWindow(WId win){
  ToplevelWindow *window = findWindow(win);
  if(window == 0){ return; }
  toplevels->close(window);
}

// ===================
//  WORKSPACES
// ===================
bool LWindowSystem::readWorkspaceGrid(){
  //Wayfire has a grid of workspaces for each output. The first output is used for now.
  QJsonDocument outputs = wayfire.call("window-rules/list-outputs");
  if(!outputs.isArray() || outputs.array().isEmpty()){ return false; }
  QJsonObject output = outputs.array().first().toObject();
  QJsonObject workspace = output.value("workspace").toObject();
  outputId = qint64(output.value("id").toDouble(-1));
  gridWidth = qMax(1, workspace.value("grid_width").toInt(1));
  gridHeight = qMax(1, workspace.value("grid_height").toInt(1));
  gridX = workspace.value("x").toInt(0);
  gridY = workspace.value("y").toInt(0);
  return true;
}

bool LWindowSystem::useWorkspaceProtocol(){
  return (workspaces->isAvailable() && !workspaces->orderedWorkspaces().isEmpty());
}

void LWindowSystem::protocolWorkspacesChanged(){
  emit WorkspaceChanged();
}

int LWindowSystem::NumberOfWorkspaces(){
  if(useWorkspaceProtocol()){ return workspaces->orderedWorkspaces().length(); }
  if(!readWorkspaceGrid()){ return 1; }
  return gridWidth * gridHeight;
}

int LWindowSystem::CurrentWorkspace(){
  if(useWorkspaceProtocol()){
    const QList<Workspace*> list = workspaces->orderedWorkspaces();
    for(int i=0; i<list.length(); i++){
      if(list[i]->active){ return i; }
    }
    return -1;
  }
  if(!readWorkspaceGrid()){ return -1; }
  return (gridY * gridWidth) + gridX;
}

void LWindowSystem::SetCurrentWorkspace(int number){
  if(useWorkspaceProtocol()){
    const QList<Workspace*> list = workspaces->orderedWorkspaces();
    if(number >= 0 && number < list.length()){ workspaces->activate(list[number]); }
    return; //the compositor reports the change, which emits WorkspaceChanged()
  }
  if(!readWorkspaceGrid()){ return; }
  if(number < 0 || number >= (gridWidth * gridHeight)){ return; }
  QJsonObject request;
  request.insert("x", number % gridWidth);
  request.insert("y", number / gridWidth);
  request.insert("output-id", outputId);
  wayfire.call("vswitch/set-workspace", request);
  if(!wayfire.errorText.isEmpty()){ qWarning() << "Could not switch workspace:" << wayfire.errorText; }
  //Without the event connection nobody else reports the change
  if(eventSocket == 0){ emit WorkspaceChanged(); }
}

// ===================
//  WAYFIRE EVENTS
// ===================
void LWindowSystem::watchWayfireEvents(){
  //Wayfire sends events on the connection which asked for them. A connection of its own keeps
  // them apart from the answers to the requests above.
  QString path = WayfireIpc::socketPath();
  if(path.isEmpty()){ return; } //not Wayfire, or its "ipc" plugin is not loaded
  eventSocket = new QLocalSocket(this);
  eventSocket->connectToServer(path);
  if(!eventSocket->waitForConnected(2000)){
    qWarning() << "No connection to Wayfire for workspace events:" << eventSocket->errorString();
    eventSocket->deleteLater();
    eventSocket = 0;
    return;
  }
  connect(eventSocket, SIGNAL(readyRead()), this, SLOT(wayfireEventData()) );
  QJsonObject data;
  data.insert("events", QJsonArray() << "wset-workspace-changed");
  QJsonObject request;
  request.insert("method", "window-rules/events/watch");
  request.insert("data", data);
  //Message format: a 4 byte length in host byte order, then the JSON text
  QByteArray body = QJsonDocument(request).toJson(QJsonDocument::Compact);
  quint32 length = quint32(body.size());
  eventSocket->write(reinterpret_cast<const char*>(&length), sizeof(length));
  eventSocket->write(body);
}

void LWindowSystem::wayfireEventData(){
  eventBuffer.append(eventSocket->readAll());
  //The buffer can hold several messages, and the last one may be incomplete
  while(eventBuffer.size() >= int(sizeof(quint32))){
    quint32 length = 0;
    memcpy(&length, eventBuffer.constData(), sizeof(length));
    if(length > (16 * 1024 * 1024)){ eventBuffer.clear(); break; } //not a valid message: start over
    int total = int(sizeof(quint32)) + int(length);
    if(eventBuffer.size() < total){ break; } //wait for the rest
    QJsonDocument message = QJsonDocument::fromJson( eventBuffer.mid(int(sizeof(quint32)), int(length)) );
    eventBuffer.remove(0, total);
    //The first message is the answer to the watch request and has no "event" member.
    // When the standard protocol is in use it reports the same change, so this one is skipped.
    if(message.object().value("event").toString() == "wset-workspace-changed" && !useWorkspaceProtocol()){
      emit WorkspaceChanged();
    }
  }
}
