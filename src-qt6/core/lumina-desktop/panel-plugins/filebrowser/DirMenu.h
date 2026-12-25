//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
//  A menu which shows the contents of one directory.
//  Sub-directories are menus of the same kind, so the file system can be
//  walked through the menu. A directory is only read when its menu opens.
//===========================================
#ifndef _LUMINA_DESKTOP_DIRECTORY_MENU_H
#define _LUMINA_DESKTOP_DIRECTORY_MENU_H

#include <QMenu>
#include <QString>

class DirMenu : public QMenu{
	Q_OBJECT
public:
	DirMenu(QString directory, QWidget *parent = 0);
	~DirMenu();

private:
	QString dirPath;

private slots:
	void updateMenu(); //read the directory again (the menu is about to be shown)
	void itemTriggered(QAction *act); //open the file or directory behind an entry
};

#endif
