//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
//  Lets the user pick an area of one screen with the mouse.
//  Under Wayland a program cannot follow the pointer outside of its own
//  windows. So the whole screen is captured first, and this widget shows
//  that picture over the whole screen. The user drags a rectangle on the
//  still picture, and the rectangle is cut out of it.
//  One AreaSelector is made for each screen.
//===========================================
#ifndef _LUMINA_SCREENSHOT_AREA_SELECTOR_H
#define _LUMINA_SCREENSHOT_AREA_SELECTOR_H

#include <QWidget>
#include <QImage>
#include <QScreen>
#include <QPoint>
#include <QRect>

class AreaSelector : public QWidget{
	Q_OBJECT
public:
	//picture: the capture of this screen (in the pixels of the screen, which can be more than the size of the widget)
	AreaSelector(QScreen *screen, QImage picture);
	~AreaSelector();

	void start(); //show it over the whole screen

private:
	QImage screenPicture;
	bool dragging;
	QPoint startPoint, endPoint; //in widget coordinates

	QRect selection(); //the dragged rectangle, in widget coordinates

signals:
	void selected(QImage area); //the user picked an area: this is the cut-out picture
	void cancelled();           //Escape, right mouse button, or an empty area

protected:
	void paintEvent(QPaintEvent *ev);
	void mousePressEvent(QMouseEvent *ev);
	void mouseMoveEvent(QMouseEvent *ev);
	void mouseReleaseEvent(QMouseEvent *ev);
	void keyPressEvent(QKeyEvent *ev);
};

#endif
