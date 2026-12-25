//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#include "StatusNotifierWatcher.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDebug>

static const char *watcherService = "org.kde.StatusNotifierWatcher";
static const char *watcherPath = "/StatusNotifierWatcher";
static const char *defaultItemPath = "/StatusNotifierItem";

StatusNotifierWatcher::StatusNotifierWatcher(QObject *parent) : QObject(parent){
  //Tells when a program which registered something leaves the bus
  serviceWatcher = new QDBusServiceWatcher(this);
  serviceWatcher->setConnection(QDBusConnection::sessionBus());
  serviceWatcher->setWatchMode(QDBusServiceWatcher::WatchForUnregistration);
  connect(serviceWatcher, SIGNAL(serviceUnregistered(QString)), this, SLOT(serviceGone(QString)) );
}

bool StatusNotifierWatcher::start(){
  QDBusConnection bus = QDBusConnection::sessionBus();
  if(!bus.isConnected()){
    qWarning() << "System tray: no D-Bus session bus";
    return false;
  }
  if(!bus.registerService(watcherService)){
    qDebug() << "System tray: another StatusNotifierWatcher is already running, using it";
    return false;
  }
  QDBusConnection::RegisterOptions options = QDBusConnection::ExportAllSlots
      | QDBusConnection::ExportAllSignals | QDBusConnection::ExportAllProperties;
  if(!bus.registerObject(watcherPath, this, options)){
    qWarning() << "System tray: could not publish the StatusNotifierWatcher object";
    bus.unregisterService(watcherService);
    return false;
  }
  return true;
}

void StatusNotifierWatcher::RegisterStatusNotifierItem(const QString &service){
  //Called over D-Bus. The item is identified by a bus name and an object path.
  QString busName;
  QString path;
  if(service.startsWith("/")){
    //Only a path was given: the item lives on the caller's connection
    busName = message().service();
    path = service;
  }else{
    busName = service;
    path = defaultItemPath;
  }
  if(busName.isEmpty()){ return; }
  QString item = busName + path;
  if(items.contains(item)){ return; }
  items << item;
  serviceWatcher->addWatchedService(busName);
  emit StatusNotifierItemRegistered(item);
}

void StatusNotifierWatcher::RegisterStatusNotifierHost(const QString &service){
  if(hosts.contains(service)){ return; }
  hosts << service;
  serviceWatcher->addWatchedService(service);
  emit StatusNotifierHostRegistered();
}

void StatusNotifierWatcher::serviceGone(const QString &service){
  serviceWatcher->removeWatchedService(service);
  if(hosts.removeAll(service) > 0 && hosts.isEmpty()){
    emit StatusNotifierHostUnregistered();
  }
  //An item entry is "<bus name><object path>", and the path always starts with "/"
  for(int i=items.length()-1; i>=0; i--){
    if(items[i].startsWith(service + "/")){
      QString item = items.takeAt(i);
      emit StatusNotifierItemUnregistered(item);
    }
  }
}
