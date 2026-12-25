//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
//  The tray host: follows the StatusNotifierWatcher and keeps one
//  StatusNotifierItem object for each tray icon a program announced.
//  This replaces the X11 system tray, which embedded the windows of
//  other programs (XEmbed). XEmbed does not exist under Wayland.
//===========================================
#ifndef LUMINA_STATUS_NOTIFIER_HOST_H
#define LUMINA_STATUS_NOTIFIER_HOST_H

#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QIcon>
#include <QList>
#include <QObject>
#include <QString>
#include <QVariantMap>

#include "StatusNotifierTypes.h"

// One tray icon of another program
class StatusNotifierItem : public QObject {
  Q_OBJECT
public:
  StatusNotifierItem(const QString &busName, const QString &objectPath, QObject *parent = nullptr);

  QString service() const { return busName; }
  QString path() const { return objectPath; }
  QString fullName() const { return busName + objectPath; }

  QString title() const; //for display: the title, or else the item ID
  QString toolTip() const; //title and text of the tool tip, or else title()
  QIcon icon() const;
  bool isPassive() const { return status == "Passive"; } //the program asks for the icon to be hidden
  bool hasMenu() const { return !menuPath.isEmpty() && menuPath != "/NO_DBUSMENU"; }
  QString menuObjectPath() const { return menuPath; }
  bool isMenuOnly() const { return itemIsMenu; } //a click should open the menu

  // Actions. Screen coordinates are not known to a Wayland client, so 0,0 is sent.
  void activate();
  void secondaryActivate();
  void contextMenu();

signals:
  void changed();

public slots:
  void refresh(); //read all the properties again

private slots:
  void propertiesReceived(QDBusPendingCallWatcher *call);

private:
  void callMethod(const QString &method);
  QIcon findIcon(const QString &name, const StatusNotifierImageList &images) const;

  QString busName, objectPath;
  QString id, itemTitle, status;
  QString iconName, attentionIconName, iconThemePath;
  StatusNotifierImageList iconImages, attentionIconImages;
  QString toolTipTitle, toolTipText;
  QString menuPath;
  bool itemIsMenu = false;
};

class StatusNotifierHost : public QObject {
  Q_OBJECT
public:
  explicit StatusNotifierHost(QObject *parent = nullptr);

  // Announce this host to the watcher and load the current items
  void start();

  QList<StatusNotifierItem*> items() const { return itemList; }

signals:
  void itemAdded(StatusNotifierItem *item);
  void itemRemoved(StatusNotifierItem *item); //the item is deleted afterwards

private slots:
  void itemRegistered(const QString &fullName);
  void itemUnregistered(const QString &fullName);
  void itemListReceived(QDBusPendingCallWatcher *call);

private:
  QList<StatusNotifierItem*> itemList;
};

#endif
