//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
//  The D-Bus service where programs announce their tray icons
//  (StatusNotifierItems), and where tray hosts announce themselves.
//  Service name org.kde.StatusNotifierWatcher, object /StatusNotifierWatcher.
//  The "org.kde" name is the one the specification and every program use.
//
//  A session has one watcher. If another program already owns the name,
//  start() returns false and that watcher is used instead.
//===========================================
#ifndef LUMINA_STATUS_NOTIFIER_WATCHER_H
#define LUMINA_STATUS_NOTIFIER_WATCHER_H

#include <QDBusContext>
#include <QDBusServiceWatcher>
#include <QObject>
#include <QStringList>

class StatusNotifierWatcher : public QObject, protected QDBusContext {
  Q_OBJECT
  Q_CLASSINFO("D-Bus Interface", "org.kde.StatusNotifierWatcher")
  Q_PROPERTY(QStringList RegisteredStatusNotifierItems READ RegisteredStatusNotifierItems)
  Q_PROPERTY(bool IsStatusNotifierHostRegistered READ IsStatusNotifierHostRegistered)
  Q_PROPERTY(int ProtocolVersion READ ProtocolVersion)
public:
  explicit StatusNotifierWatcher(QObject *parent = nullptr);

  // Take the service name and publish the object. False if that is not possible.
  bool start();

  QStringList RegisteredStatusNotifierItems() const { return items; }
  bool IsStatusNotifierHostRegistered() const { return !hosts.isEmpty(); }
  int ProtocolVersion() const { return 0; }

public slots:
  // "service" is a bus name, or an object path on the caller's own connection
  void RegisterStatusNotifierItem(const QString &service);
  void RegisterStatusNotifierHost(const QString &service);

signals:
  void StatusNotifierItemRegistered(const QString &item);
  void StatusNotifierItemUnregistered(const QString &item);
  void StatusNotifierHostRegistered();
  void StatusNotifierHostUnregistered();

private slots:
  void serviceGone(const QString &service);

private:
  QStringList items; //each entry is "<bus name><object path>"
  QStringList hosts;
  QDBusServiceWatcher *serviceWatcher;
};

#endif
