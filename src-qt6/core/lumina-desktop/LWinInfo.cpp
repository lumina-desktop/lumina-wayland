//===========================================
//  Lumina-DE source code
//  Copyright (c) 2014, Ken Moore
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#include "LWinInfo.h"

#include "LWindowSystem.h"

#include "LSession.h"

//Information Retrieval
 // Don't cache these results because they can change regularly
QString  LWinInfo::text(){
  if(window==0){ return ""; }
  QString nm = LSession::handle()->windowSystem->WindowName(window);
  //Make sure that the text is a reasonable size (40 char limit)
  //if(nm.length()>40){ nm = nm.left(40)+"..."; }
  return nm;
}

QIcon LWinInfo::icon(bool &noicon){
  if(window==0){ noicon = true; return QIcon();}
  noicon = false;
  QIcon ico = LSession::handle()->windowSystem->WindowIcon(window);
  //Check for a null icon, and supply one if necessary
  if(ico.isNull()){
    QString cls = this->Class();
    ico = LXDG::findIcon( cls, cls.toLower());
  }
  if(ico.isNull()){ico = LXDG::findIcon("window","preferences-system-windows"); noicon=true;}
  return ico;
}

QString LWinInfo::Class(){
  return LSession::handle()->windowSystem->WindowClass(window);
}

LWindowSystem::WINDOWVISIBILITY LWinInfo::status(bool update){
  if(window==0){ return LWindowSystem::IGNORE; }
  if(update || cstate == LWindowSystem::IGNORE){
    cstate = LSession::handle()->windowSystem->WindowState(window);
  }
  return cstate;
}
