//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
//  Shows a menu which another program publishes over D-Bus
//  (interface com.canonical.dbusmenu). Most programs publish the menu
//  of their tray icon this way and leave drawing it to the tray.
//  Written from the interface description. Only what a tray menu needs
//  is supported: labels, separators, check and radio items, icons,
//  sub-menus, and reporting a click.
//===========================================
#ifndef LUMINA_DBUS_MENU_H
#define LUMINA_DBUS_MENU_H

#include <QDBusArgument>
#include <QDBusPendingCallWatcher>
#include <QList>
#include <QMenu>
#include <QObject>
#include <QPoint>
#include <QString>
#include <QVariantMap>

// One entry of the menu layout. D-Bus signature (ia{sv}av): ID, properties, child entries
struct DBusMenuEntry {
  int id = 0;
  QVariantMap properties;
  QList<DBusMenuEntry> children;
};

class DBusMenu : public QObject {
  Q_OBJECT
public:
  DBusMenu(const QString &busName, const QString &objectPath, QObject *parent = nullptr);

  // Ask the program for its menu and show it at this position.
  // menuParent gives the menu the window it belongs to, which Wayland needs to place it.
  void popup(QWidget *menuParent, const QPoint &globalPosition);

signals:
  void closed();

private slots:
  void layoutReceived(QDBusPendingCallWatcher *call);
  void entryTriggered(QAction *action);
  void menuHidden();

private:
  void addEntries(QMenu *menu, const DBusMenuEntry &parentEntry);

  QString service, path;
  QWidget *parentWidget = nullptr;
  QPoint position;
};

#endif
