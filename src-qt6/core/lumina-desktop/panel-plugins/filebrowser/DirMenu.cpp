//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#include "DirMenu.h"

#include <QDir>
#include <QFileInfo>

#include <LuminaXDG.h>
#include "../../LSession.h"

//A menu with thousands of entries cannot be used. Longer directories are cut off,
// and the "Open Directory" entry at the top shows all of it in the file manager.
static const int maxEntries = 150;

DirMenu::DirMenu(QString directory, QWidget *parent) : QMenu(parent){
  dirPath = directory;
  connect(this, SIGNAL(aboutToShow()), this, SLOT(updateMenu()) );
  connect(this, SIGNAL(triggered(QAction*)), this, SLOT(itemTriggered(QAction*)) );
}

DirMenu::~DirMenu(){
}

void DirMenu::updateMenu(){
  //clear() does not delete the sub-menus: free the ones from the last time this menu was shown
  const QList<DirMenu*> old = this->findChildren<DirMenu*>(QString(), Qt::FindDirectChildrenOnly);
  for(DirMenu *menu : old){ menu->deleteLater(); }
  this->clear();

  //The path of an entry is kept in the "whatsThis" text of its action
  QAction *open = this->addAction(LXDG::findIcon("document-open","folder-open"), tr("Open Directory"));
  open->setWhatsThis(dirPath);
  this->addSeparator();

  QDir dir(dirPath);
  if(!dir.isReadable()){
    this->addAction(tr("(This directory cannot be read)"))->setEnabled(false);
    return;
  }
  //Directories first, then files, each by name. Hidden entries are left out.
  const QFileInfoList entries = dir.entryInfoList(QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot,
                                                  QDir::DirsFirst | QDir::Name | QDir::IgnoreCase);
  if(entries.isEmpty()){
    this->addAction(tr("(Empty)"))->setEnabled(false);
    return;
  }
  QIcon folderIcon = LXDG::findIcon("folder","");
  QIcon fileIcon = LXDG::findIcon("text-x-generic","unknown");
  int shown = 0;
  for(const QFileInfo &entry : entries){
    if(shown >= maxEntries){
      this->addSeparator();
      this->addAction( tr("(%1 more: use \"Open Directory\")").arg(entries.length() - shown) )->setEnabled(false);
      break;
    }
    //An "&" in a menu text marks a keyboard shortcut: double it to show it as it is
    QString label = entry.fileName().replace("&", "&&");
    if(entry.isDir()){
      DirMenu *menu = new DirMenu(entry.absoluteFilePath(), this);
      menu->setTitle(label);
      menu->setIcon(folderIcon);
      this->addMenu(menu);
    }else{
      this->addAction(fileIcon, label)->setWhatsThis(entry.absoluteFilePath());
    }
    shown++;
  }
}

void DirMenu::itemTriggered(QAction *act){
  //A triggered entry is also reported by every menu above it: only the menu which holds it acts
  if(!this->actions().contains(act) || act->whatsThis().isEmpty()){ return; }
  LSession::LaunchOpen(act->whatsThis());
}
