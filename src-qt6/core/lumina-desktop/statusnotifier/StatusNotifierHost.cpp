//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#include "StatusNotifierHost.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusPendingReply>
#include <QDBusVariant>
#include <QDebug>
#include <QDirIterator>

static const char *watcherService = "org.kde.StatusNotifierWatcher";
static const char *watcherPath = "/StatusNotifierWatcher";
static const char *watcherInterface = "org.kde.StatusNotifierWatcher";
static const char *itemInterface = "org.kde.StatusNotifierItem";
static const char *propertiesInterface = "org.freedesktop.DBus.Properties";

// ======================
//  StatusNotifierItem
// ======================
StatusNotifierItem::StatusNotifierItem(const QString &service, const QString &path, QObject *parent) : QObject(parent){
  busName = service;
  objectPath = path;
  //Every one of these signals means "something changed, read the properties again"
  QDBusConnection bus = QDBusConnection::sessionBus();
  const QStringList changeSignals = { "NewTitle", "NewIcon", "NewAttentionIcon", "NewOverlayIcon", "NewToolTip", "NewStatus" };
  for(const QString &signalName : changeSignals){
    bus.connect(busName, objectPath, itemInterface, signalName, this, SLOT(refresh()));
  }
  refresh();
}

void StatusNotifierItem::refresh(){
  QDBusMessage request = QDBusMessage::createMethodCall(busName, objectPath, propertiesInterface, "GetAll");
  request << QString(itemInterface);
  QDBusPendingCallWatcher *call = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(request), this);
  connect(call, SIGNAL(finished(QDBusPendingCallWatcher*)), this, SLOT(propertiesReceived(QDBusPendingCallWatcher*)) );
}

void StatusNotifierItem::propertiesReceived(QDBusPendingCallWatcher *call){
  QDBusPendingReply<QVariantMap> reply = *call;
  call->deleteLater();
  if(reply.isError()){
    qDebug() << "System tray: could not read the item" << fullName() << reply.error().message();
    return;
  }
  QVariantMap properties = reply.value();
  id = properties.value("Id").toString();
  itemTitle = properties.value("Title").toString();
  status = properties.value("Status").toString();
  iconName = properties.value("IconName").toString();
  attentionIconName = properties.value("AttentionIconName").toString();
  iconThemePath = properties.value("IconThemePath").toString();
  itemIsMenu = properties.value("ItemIsMenu").toBool();
  menuPath = properties.value("Menu").value<QDBusObjectPath>().path();
  //Structured values arrive undecoded
  iconImages = qdbus_cast<StatusNotifierImageList>(properties.value("IconPixmap"));
  attentionIconImages = qdbus_cast<StatusNotifierImageList>(properties.value("AttentionIconPixmap"));
  StatusNotifierToolTip tip = qdbus_cast<StatusNotifierToolTip>(properties.value("ToolTip"));
  toolTipTitle = tip.title;
  toolTipText = tip.text;
  emit changed();
}

QString StatusNotifierItem::title() const {
  if(!itemTitle.isEmpty()){ return itemTitle; }
  return id;
}

QString StatusNotifierItem::toolTip() const {
  if(toolTipTitle.isEmpty() && toolTipText.isEmpty()){ return title(); }
  if(toolTipText.isEmpty()){ return toolTipTitle; }
  if(toolTipTitle.isEmpty()){ return toolTipText; }
  return toolTipTitle + "\n" + toolTipText;
}

QIcon StatusNotifierItem::findIcon(const QString &name, const StatusNotifierImageList &images) const {
  if(!name.isEmpty()){
    //A full path to an image file
    if(name.startsWith("/") && QFile::exists(name)){ return QIcon(name); }
    //A name from the icon theme
    QIcon themed = QIcon::fromTheme(name);
    if(!themed.isNull()){ return themed; }
    //A name from the program's own icon directory
    if(!iconThemePath.isEmpty()){
      QDirIterator files(iconThemePath, QStringList() << name+".png" << name+".svg", QDir::Files, QDirIterator::Subdirectories);
      if(files.hasNext()){ return QIcon(files.next()); }
    }
  }
  return StatusNotifier::iconFromImages(images);
}

QIcon StatusNotifierItem::icon() const {
  if(status == "NeedsAttention"){
    QIcon attention = findIcon(attentionIconName, attentionIconImages);
    if(!attention.isNull()){ return attention; }
  }
  return findIcon(iconName, iconImages);
}

void StatusNotifierItem::callMethod(const QString &method){
  QDBusMessage request = QDBusMessage::createMethodCall(busName, objectPath, itemInterface, method);
  request << 0 << 0;
  QDBusConnection::sessionBus().asyncCall(request);
}

void StatusNotifierItem::activate(){ callMethod("Activate"); }
void StatusNotifierItem::secondaryActivate(){ callMethod("SecondaryActivate"); }
void StatusNotifierItem::contextMenu(){ callMethod("ContextMenu"); }

// ======================
//  StatusNotifierHost
// ======================
StatusNotifierHost::StatusNotifierHost(QObject *parent) : QObject(parent){
}

void StatusNotifierHost::start(){
  StatusNotifier::registerTypes();
  QDBusConnection bus = QDBusConnection::sessionBus();
  if(!bus.isConnected()){ return; }
  //A host has a bus name of its own, which the watcher uses to see when the host goes away
  QString hostName = QString("org.kde.StatusNotifierHost-%1").arg(QCoreApplication::applicationPid());
  bus.registerService(hostName);
  QDBusMessage announce = QDBusMessage::createMethodCall(watcherService, watcherPath, watcherInterface, "RegisterStatusNotifierHost");
  announce << hostName;
  bus.asyncCall(announce);
  //Follow items which come and go
  bus.connect(watcherService, watcherPath, watcherInterface, "StatusNotifierItemRegistered", this, SLOT(itemRegistered(QString)));
  bus.connect(watcherService, watcherPath, watcherInterface, "StatusNotifierItemUnregistered", this, SLOT(itemUnregistered(QString)));
  //Load the items which are already there
  QDBusMessage request = QDBusMessage::createMethodCall(watcherService, watcherPath, propertiesInterface, "Get");
  request << QString(watcherInterface) << QString("RegisteredStatusNotifierItems");
  QDBusPendingCallWatcher *call = new QDBusPendingCallWatcher(bus.asyncCall(request), this);
  connect(call, SIGNAL(finished(QDBusPendingCallWatcher*)), this, SLOT(itemListReceived(QDBusPendingCallWatcher*)) );
}

void StatusNotifierHost::itemListReceived(QDBusPendingCallWatcher *call){
  QDBusPendingReply<QDBusVariant> reply = *call;
  call->deleteLater();
  if(reply.isError()){ return; }
  const QStringList names = reply.value().variant().toStringList();
  for(const QString &name : names){ itemRegistered(name); }
}

void StatusNotifierHost::itemRegistered(const QString &fullName){
  //The name is "<bus name><object path>". A bus name cannot contain "/".
  int split = fullName.indexOf("/");
  if(split < 1){ return; }
  for(StatusNotifierItem *item : itemList){
    if(item->fullName() == fullName){ return; } //already known
  }
  StatusNotifierItem *item = new StatusNotifierItem(fullName.left(split), fullName.mid(split), this);
  itemList << item;
  emit itemAdded(item);
}

void StatusNotifierHost::itemUnregistered(const QString &fullName){
  for(int i=0; i<itemList.length(); i++){
    if(itemList[i]->fullName() != fullName){ continue; }
    StatusNotifierItem *item = itemList.takeAt(i);
    emit itemRemoved(item);
    item->deleteLater();
    return;
  }
}
