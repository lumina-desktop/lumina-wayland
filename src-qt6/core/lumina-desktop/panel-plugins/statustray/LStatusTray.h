//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
//  Panel plugin: the system tray.
//  Shows one button for each StatusNotifierItem the session's tray host knows.
//  It is created for the "systemtray" entry of the panel settings, so existing
//  panel settings keep working.
//    Left click:   activate the item (or open its menu if it is only a menu)
//    Right click:  open the item's menu
//    Middle click: secondary action of the item
//===========================================
#ifndef _LUMINA_DESKTOP_STATUS_TRAY_H
#define _LUMINA_DESKTOP_STATUS_TRAY_H

#include <QHash>
#include <QToolButton>

#include "../LPPlugin.h"

class StatusNotifierItem;

class LStatusTray : public LPPlugin{
	Q_OBJECT
public:
	LStatusTray(QWidget *parent = 0, QString id = "systemtray", bool horizontal = true);
	~LStatusTray();

private:
	QHash<StatusNotifierItem*, QToolButton*> buttons;

	StatusNotifierItem* itemForButton(QObject *button);
	void showMenu(StatusNotifierItem *item, QToolButton *button);
	void updateSizes();

private slots:
	void addItem(StatusNotifierItem *item);
	void removeItem(StatusNotifierItem *item);
	void itemChanged();
	void buttonClicked();
	void menuClosed();

protected:
	//For the right and middle mouse buttons on the item buttons
	bool eventFilter(QObject *object, QEvent *event) override;

public slots:
	void OrientationChange(){
	  if(this->layout()->direction()==QBoxLayout::LeftToRight){
	    this->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::MinimumExpanding);
	  }else{
	    this->setSizePolicy(QSizePolicy::MinimumExpanding, QSizePolicy::Preferred);
	  }
	  updateSizes();
	  this->layout()->update();
	}

	void ThemeChange(){
	  //Icons named by the icon theme have to be looked up again
	  const QList<StatusNotifierItem*> items = buttons.keys();
	  for(StatusNotifierItem *item : items){ refreshButton(item); }
	}

private:
	void refreshButton(StatusNotifierItem *item);
};

#endif
