//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#include "AreaSelector.h"

#include <QPainter>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QWindow>

#include <LuminaLayerShell.h>

AreaSelector::AreaSelector(QScreen *screen, QImage picture) : QWidget(0, Qt::Window | Qt::FramelessWindowHint){
  screenPicture = picture;
  dragging = false;
  this->setCursor(Qt::CrossCursor);
  this->setMouseTracking(false);
  this->setGeometry(screen->geometry());
  //A layer surface on the overlay layer covers the whole screen, the panels included, and is
  // placed on the wanted screen. It takes the keyboard, so that Escape reaches it.
  // Without the Lumina layer-shell plugin these settings do nothing, and the widget is
  // a normal fullscreen window (see start()).
  this->winId(); //create the QWindow
  QWindow *window = this->windowHandle();
  window->setScreen(screen);
  int allEdges = LuminaLayerShell::AnchorTop | LuminaLayerShell::AnchorBottom | LuminaLayerShell::AnchorLeft | LuminaLayerShell::AnchorRight;
  LuminaLayerShell::setup(window, LuminaLayerShell::LayerOverlay, allEdges, -1, "lumina-screenshot");
  LuminaLayerShell::setKeyboard(window, LuminaLayerShell::KeyboardExclusive);
}

AreaSelector::~AreaSelector(){
}

void AreaSelector::start(){
  this->showFullScreen();
}

// === PRIVATE ===
QRect AreaSelector::selection(){
  return QRect(startPoint, endPoint).normalized().intersected(this->rect());
}

// === PROTECTED ===
void AreaSelector::paintEvent(QPaintEvent*){
  QPainter painter(this);
  //The still picture of the screen, a little darker, and the chosen area at full brightness
  painter.drawImage(this->rect(), screenPicture);
  painter.fillRect(this->rect(), QColor(0,0,0,100));
  if(dragging){
    QRect area = selection();
    //The picture can have more pixels than the widget (screen scale): map the area into the picture
    qreal scaleX = qreal(screenPicture.width()) / qreal(this->width());
    qreal scaleY = qreal(screenPicture.height()) / qreal(this->height());
    QRectF source(area.x()*scaleX, area.y()*scaleY, area.width()*scaleX, area.height()*scaleY);
    painter.drawImage(QRectF(area), screenPicture, source);
    painter.setPen( QPen(QColor(0,128,255), 2) );
    painter.drawRect(area);
    //Size of the area in pixels of the picture
    QString sizeText = QString::number(qRound(source.width()))+" x "+QString::number(qRound(source.height()));
    painter.setPen(Qt::white);
    QPoint textPoint = area.topLeft() + QPoint(4, -6);
    if(textPoint.y() < 16){ textPoint.setY(area.top()+16); }
    painter.drawText(textPoint, sizeText);
  }else{
    painter.setPen(Qt::white);
    painter.drawText(this->rect(), Qt::AlignHCenter | Qt::AlignTop, "\n"+tr("Drag with the mouse to select an area. Escape or the right mouse button cancels."));
  }
}

void AreaSelector::mousePressEvent(QMouseEvent *ev){
  if(ev->button() != Qt::LeftButton){
    emit cancelled();
    return;
  }
  dragging = true;
  startPoint = ev->position().toPoint();
  endPoint = startPoint;
  this->update();
}

void AreaSelector::mouseMoveEvent(QMouseEvent *ev){
  if(!dragging){ return; }
  endPoint = ev->position().toPoint();
  this->update();
}

void AreaSelector::mouseReleaseEvent(QMouseEvent *ev){
  if(!dragging || ev->button() != Qt::LeftButton){ return; }
  dragging = false;
  endPoint = ev->position().toPoint();
  QRect area = selection();
  //A plain click, or a very small area, is taken as "no area"
  if(area.width() < 5 || area.height() < 5 || this->width() < 1 || this->height() < 1){
    emit cancelled();
    return;
  }
  qreal scaleX = qreal(screenPicture.width()) / qreal(this->width());
  qreal scaleY = qreal(screenPicture.height()) / qreal(this->height());
  QRect source( qRound(area.x()*scaleX), qRound(area.y()*scaleY), qRound(area.width()*scaleX), qRound(area.height()*scaleY) );
  emit selected( screenPicture.copy( source.intersected(screenPicture.rect()) ) );
}

void AreaSelector::keyPressEvent(QKeyEvent *ev){
  if(ev->key() == Qt::Key_Escape){ emit cancelled(); }
  else{ QWidget::keyPressEvent(ev); }
}
