//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#include "LFileBrowser.h"
#include "DirMenu.h"

#include <QDir>
#include <QTimer>

#include <LuminaXDG.h>

LFileBrowserPlugin::LFileBrowserPlugin(QWidget *parent, QString id, bool horizontal) : LPPlugin(parent, id, horizontal){
  button = new QToolButton(this);
    button->setAutoRaise(true);
    button->setToolButtonStyle(Qt::ToolButtonIconOnly);
    button->setPopupMode(QToolButton::InstantPopup);
  menu = new QMenu(button);
    homeMenu = new DirMenu(QDir::homePath(), menu);
    rootMenu = new DirMenu(QDir::rootPath(), menu);
    menu->addMenu(homeMenu);
    menu->addMenu(rootMenu);
    connect(menu, SIGNAL(aboutToHide()), this, SIGNAL(MenuClosed()) );
  button->setMenu(menu);
  this->layout()->setContentsMargins(0,0,0,0);
  this->layout()->addWidget(button);
  LocaleChange();
  ThemeChange();
  QTimer::singleShot(0, this, SLOT(OrientationChange()) ); //the size is known once the panel has placed the plugin
}

LFileBrowserPlugin::~LFileBrowserPlugin(){
}

void LFileBrowserPlugin::LocaleChange(){
  button->setToolTip(tr("Browse Files"));
  homeMenu->setTitle(tr("Home"));
  rootMenu->setTitle(tr("Root"));
}

void LFileBrowserPlugin::ThemeChange(){
  button->setIcon( LXDG::findIcon("folder","system-file-manager") );
  homeMenu->setIcon( LXDG::findIcon("user-home","folder") );
  rootMenu->setIcon( LXDG::findIcon("folder-root","drive-harddisk") );
}

void LFileBrowserPlugin::OrientationChange(){
  if(this->layout()->direction()==QBoxLayout::LeftToRight){
    this->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::MinimumExpanding);
    button->setIconSize( QSize(this->height(), this->height()) );
  }else{
    this->setSizePolicy(QSizePolicy::MinimumExpanding, QSizePolicy::Preferred);
    button->setIconSize( QSize(this->width(), this->width()) );
  }
  this->layout()->update();
}
