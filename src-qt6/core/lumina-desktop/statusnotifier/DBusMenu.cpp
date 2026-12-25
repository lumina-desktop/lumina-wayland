//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#include "DBusMenu.h"

#include <QActionGroup>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusVariant>
#include <QDateTime>
#include <QDebug>
#include <QIcon>
#include <QPixmap>

static const char *menuInterface = "com.canonical.dbusmenu";

// Read one layout entry, and its children, out of a D-Bus reply
static const QDBusArgument &operator>>(const QDBusArgument &argument, DBusMenuEntry &entry){
  argument.beginStructure();
  argument >> entry.id >> entry.properties;
  argument.beginArray();
  while(!argument.atEnd()){
    //Each child is wrapped in a variant
    QDBusVariant wrapped;
    argument >> wrapped;
    DBusMenuEntry child;
    wrapped.variant().value<QDBusArgument>() >> child;
    entry.children << child;
  }
  argument.endArray();
  argument.endStructure();
  return argument;
}

DBusMenu::DBusMenu(const QString &busName, const QString &objectPath, QObject *parent) : QObject(parent){
  service = busName;
  path = objectPath;
}

void DBusMenu::popup(QWidget *menuParent, const QPoint &globalPosition){
  parentWidget = menuParent;
  position = globalPosition;
  QDBusConnection bus = QDBusConnection::sessionBus();
  //Let the program bring its menu up to date first
  QDBusMessage prepare = QDBusMessage::createMethodCall(service, path, menuInterface, "AboutToShow");
  prepare << 0;
  bus.asyncCall(prepare);
  //Then ask for the whole menu: from the root entry (0), every level (-1), every property (empty list)
  QDBusMessage request = QDBusMessage::createMethodCall(service, path, menuInterface, "GetLayout");
  request << 0 << -1 << QStringList();
  QDBusPendingCallWatcher *call = new QDBusPendingCallWatcher(bus.asyncCall(request), this);
  connect(call, SIGNAL(finished(QDBusPendingCallWatcher*)), this, SLOT(layoutReceived(QDBusPendingCallWatcher*)) );
}

void DBusMenu::layoutReceived(QDBusPendingCallWatcher *call){
  QDBusMessage reply = call->reply();
  call->deleteLater();
  //The reply holds a revision number and the root entry
  if(reply.type() != QDBusMessage::ReplyMessage || reply.arguments().length() < 2){
    qDebug() << "System tray: could not read a menu from" << service << reply.errorMessage();
    emit closed();
    return;
  }
  DBusMenuEntry root;
  reply.arguments().at(1).value<QDBusArgument>() >> root;
  if(root.children.isEmpty()){ emit closed(); return; }

  QMenu *menu = new QMenu(parentWidget);
  addEntries(menu, root);
  connect(menu, SIGNAL(triggered(QAction*)), this, SLOT(entryTriggered(QAction*)) );
  connect(menu, SIGNAL(aboutToHide()), this, SLOT(menuHidden()) );
  connect(menu, SIGNAL(aboutToHide()), menu, SLOT(deleteLater()) );
  menu->popup(position);
}

void DBusMenu::addEntries(QMenu *menu, const DBusMenuEntry &parentEntry){
  QActionGroup *radioGroup = nullptr;
  for(const DBusMenuEntry &entry : parentEntry.children){
    const QVariantMap &properties = entry.properties;
    //Properties which are left out have their default value: visible and enabled are true
    if(!properties.value("visible", true).toBool()){ continue; }
    if(properties.value("type").toString() == "separator"){
      menu->addSeparator();
      radioGroup = nullptr;
      continue;
    }
    //An underscore marks the access key, where Qt uses an ampersand
    QString label = properties.value("label").toString();
    label.replace("&", "&&");
    label.replace("__", QChar(1)); //keep a doubled underscore as one real underscore
    label.replace("_", "&");
    label.replace(QChar(1), "_");

    QAction *action = nullptr;
    if(properties.value("children-display").toString() == "submenu" && !entry.children.isEmpty()){
      QMenu *subMenu = menu->addMenu(label);
      addEntries(subMenu, entry);
      action = subMenu->menuAction();
    }else{
      action = menu->addAction(label);
      action->setData(entry.id);
    }
    action->setEnabled(properties.value("enabled", true).toBool());

    QString iconName = properties.value("icon-name").toString();
    QByteArray iconData = properties.value("icon-data").toByteArray(); //a PNG image
    if(!iconName.isEmpty()){ action->setIcon(QIcon::fromTheme(iconName)); }
    else if(!iconData.isEmpty()){
      QPixmap picture;
      if(picture.loadFromData(iconData, "PNG")){ action->setIcon(QIcon(picture)); }
    }

    QString toggleType = properties.value("toggle-type").toString();
    if(toggleType == "checkmark" || toggleType == "radio"){
      action->setCheckable(true);
      action->setChecked(properties.value("toggle-state").toInt() == 1);
      if(toggleType == "radio"){
        if(radioGroup == nullptr){ radioGroup = new QActionGroup(menu); }
        radioGroup->addAction(action);
      }
    }
  }
}

void DBusMenu::entryTriggered(QAction *action){
  if(!action->data().isValid()){ return; } //a sub-menu title
  //Tell the program which entry was clicked
  QDBusMessage event = QDBusMessage::createMethodCall(service, path, menuInterface, "Event");
  event << action->data().toInt() << QString("clicked") << QVariant::fromValue(QDBusVariant(QString()))
        << uint(QDateTime::currentSecsSinceEpoch());
  QDBusConnection::sessionBus().asyncCall(event);
}

void DBusMenu::menuHidden(){
  emit closed();
}
