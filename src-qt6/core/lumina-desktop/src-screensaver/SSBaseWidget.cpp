//===========================================
//  Lumina-DE source code
//  Copyright (c) 2015, Ken Moore
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================

#include "SSBaseWidget.h"
#include <QScreen>
#include <LuminaLayerShell.h>

//Relative directory to search along the XDG paths for screensavers
#define REL_DIR QString("/lumina-desktop/screensavers")

#define DEBUG 1

// ========
//   PUBLIC
// ========
SSBaseWidget::SSBaseWidget(QScreen *screen) : QQuickView(){
  this->setObjectName("LuminaBaseSSWidget");
  //One layer surface for each screen, on the overlay layer: above the windows and the panels.
  // Anchored to all four edges with exclusive zone -1, the compositor gives it the whole screen.
  // It takes no keyboard input. The compositor reports when input returns (see LScreenSaver).
  this->setScreen(screen);
  int allEdges = LuminaLayerShell::AnchorTop | LuminaLayerShell::AnchorBottom | LuminaLayerShell::AnchorLeft | LuminaLayerShell::AnchorRight;
  LuminaLayerShell::setup(this, LuminaLayerShell::LayerOverlay, allEdges, -1, "lumina-screensaver");
  this->setResizeMode(QQuickView::SizeRootObjectToView);
  this->setColor(QColor("black")); //default color for the view
  this->setCursor(Qt::BlankCursor);
  plugType="none";
  restartTimer = new QTimer(this);
    restartTimer->setInterval( DesktopSettings::instance()->value(DesktopSettings::ScreenSaver, "globals/plugin_time_seconds", 120).toInt() * 1000);
    restartTimer->setSingleShot(true);
  connect(restartTimer, SIGNAL(timeout()), this, SLOT(startPainting()) );
}

SSBaseWidget::~SSBaseWidget(){
}

void SSBaseWidget::setPlugin(QString plug){
  //"random" and "none" in any case. An animation name keeps its case: it is the name of its
  // file (Warp.json), and file names are case sensitive. (It used to be made lower case here,
  // so a chosen animation was never found.)
  if(plug.toLower() == "random" || plug.toLower() == "none"){ plugType = plug.toLower(); }
  else{ plugType = plug; }
}

// =============
//  PUBLIC SLOTS
// =============
void SSBaseWidget::startPainting(){
  //free up any old animation instance
  stopPainting();
  //If a random plugin - grab one of the known plugins
  if(plugType=="random"){
    QList<SSPlugin> valid = PluginSystem::findAllPlugins<SSPlugin>(REL_DIR);
    if(!valid.isEmpty()){ cplug = valid[ QRandomGenerator::global()->generate()%valid.length() ]; } //grab a random plugin
  }else if(plugType!="none"){
    cplug = PluginSystem::findPlugin<SSPlugin>(plugType, REL_DIR);
  }
  if(DEBUG){ qDebug() << " - Screen Saver:" << plugType << cplug.scriptURL() << cplug.isValid(); }
  if(cplug.isValid()){
    this->setSource( cplug.scriptURL() );
    if(plugType=="random"){ restartTimer->start(); }
  }

}

void SSBaseWidget::stopPainting(){
  if(!this->source().isEmpty()){
    this->setSource(QUrl());
    cplug = SSPlugin(); //empty structure
  }
  if(restartTimer->isActive()){ restartTimer->stop(); }
}
