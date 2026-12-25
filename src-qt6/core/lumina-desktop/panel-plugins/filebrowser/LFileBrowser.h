//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
//  Panel plugin "filebrowser": a button with a menu for walking through the
//  file system. The menu has the same two starting points as the entries
//  of the desktop right-click menu: the home directory and the root directory.
//===========================================
#ifndef _LUMINA_DESKTOP_PANEL_FILE_BROWSER_PLUGIN_H
#define _LUMINA_DESKTOP_PANEL_FILE_BROWSER_PLUGIN_H

#include <QMenu>
#include <QToolButton>

#include "../LPPlugin.h"

class DirMenu;

class LFileBrowserPlugin : public LPPlugin{
	Q_OBJECT
public:
	LFileBrowserPlugin(QWidget *parent = 0, QString id = "filebrowser", bool horizontal=true);
	~LFileBrowserPlugin();

private:
	QToolButton *button;
	QMenu *menu;
	DirMenu *homeMenu, *rootMenu;

public slots:
	void LocaleChange(); //set the texts
	void ThemeChange(); //set the icons
	void OrientationChange(); //fit the button to the panel
};

#endif
