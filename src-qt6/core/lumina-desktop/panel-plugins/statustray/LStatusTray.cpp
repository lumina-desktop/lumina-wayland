//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#include "LStatusTray.h"

#include <QMouseEvent>
#include <QTimer>

#include <LSession.h>
#include <LuminaXDG.h>
#include <statusnotifier/StatusNotifierHost.h>
#include <statusnotifier/DBusMenu.h>

LStatusTray::LStatusTray(QWidget *parent, QString id, bool horizontal) : LPPlugin(parent, id, horizontal){
  this->layout()->setContentsMargins(0,0,0,0);
  this->layout()->setSpacing(2);
  StatusNotifierHost *host = LSession::handle()->trayHost();
  if(host != 0){
    connect(host, SIGNAL(itemAdded(StatusNotifierItem*)), this, SLOT(addItem(StatusNotifierItem*)) );
    connect(host, SIGNAL(itemRemoved(StatusNotifierItem*)), this, SLOT(removeItem(StatusNotifierItem*)) );
    const QList<StatusNotifierItem*> items = host->items();
    for(StatusNotifierItem *item : items){ addItem(item); }
  }
  QTimer::singleShot(0, this, SLOT(OrientationChange())); //Update icons/sizes
}

LStatusTray::~LStatusTray(){
}

void LStatusTray::addItem(StatusNotifierItem *item){
  if(buttons.contains(item)){ return; }
  QToolButton *button = new QToolButton(this);
    button->setAutoRaise(true);
    button->setToolButtonStyle(Qt::ToolButtonIconOnly);
    button->installEventFilter(this);
  connect(button, SIGNAL(clicked()), this, SLOT(buttonClicked()) );
  connect(item, SIGNAL(changed()), this, SLOT(itemChanged()) );
  buttons.insert(item, button);
  this->layout()->addWidget(button);
  refreshButton(item);
  updateSizes();
}

void LStatusTray::removeItem(StatusNotifierItem *item){
  QToolButton *button = buttons.take(item);
  if(button == 0){ return; }
  this->layout()->removeWidget(button);
  button->deleteLater();
}

void LStatusTray::itemChanged(){
  StatusNotifierItem *item = qobject_cast<StatusNotifierItem*>(sender());
  if(item != 0){ refreshButton(item); }
}

void LStatusTray::refreshButton(StatusNotifierItem *item){
  QToolButton *button = buttons.value(item);
  if(button == 0){ return; }
  QIcon icon = item->icon();
  if(icon.isNull()){ icon = LXDG::findIcon("application-x-executable", ""); } //the item gave no usable icon
  button->setIcon(icon);
  button->setToolTip(item->toolTip());
  //A "Passive" item asks not to be shown
  button->setVisible(!item->isPassive());
}

void LStatusTray::updateSizes(){
  //Square buttons as thick as the panel
  bool horizontal = (this->layout()->direction()==QBoxLayout::LeftToRight);
  int thickness = horizontal ? this->height() : this->width();
  if(thickness < 8){ return; } //not laid out yet
  const QList<QToolButton*> list = buttons.values();
  for(QToolButton *button : list){
    button->setFixedSize(thickness, thickness);
    button->setIconSize( QSize(thickness-4, thickness-4) );
  }
}

StatusNotifierItem* LStatusTray::itemForButton(QObject *button){
  return buttons.key(qobject_cast<QToolButton*>(button), 0);
}

void LStatusTray::showMenu(StatusNotifierItem *item, QToolButton *button){
  if(item->hasMenu()){
    //The program publishes its menu over D-Bus: read it and show it here
    DBusMenu *menu = new DBusMenu(item->service(), item->menuObjectPath(), this);
    connect(menu, SIGNAL(closed()), this, SLOT(menuClosed()) );
    connect(menu, SIGNAL(closed()), menu, SLOT(deleteLater()) );
    menu->popup(button, button->mapToGlobal( QPoint(0, 0) ));
  }else{
    //The program shows a menu of its own
    item->contextMenu();
  }
}

void LStatusTray::buttonClicked(){
  QToolButton *button = qobject_cast<QToolButton*>(sender());
  StatusNotifierItem *item = itemForButton(button);
  if(item == 0){ return; }
  if(item->isMenuOnly()){ showMenu(item, button); }
  else{ item->activate(); }
}

void LStatusTray::menuClosed(){
  emit MenuClosed(); //lets the panel check whether it should hide again
}

bool LStatusTray::eventFilter(QObject *object, QEvent *event){
  if(event->type() == QEvent::MouseButtonRelease){
    QMouseEvent *mouse = static_cast<QMouseEvent*>(event);
    StatusNotifierItem *item = itemForButton(object);
    if(item != 0 && mouse->button() == Qt::RightButton){
      showMenu(item, qobject_cast<QToolButton*>(object));
      return true;
    }
    if(item != 0 && mouse->button() == Qt::MiddleButton){
      item->secondaryActivate();
      return true;
    }
  }
  return LPPlugin::eventFilter(object, event);
}
