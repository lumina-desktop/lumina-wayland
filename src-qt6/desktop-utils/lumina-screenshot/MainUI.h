//===========================================
//  Lumina-DE source code
//  Copyright (c) 2014-2015, Ken Moore
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#ifndef _LUMINA_SCREENSHOT_DIALOG_H
#define _LUMINA_SCREENSHOT_DIALOG_H

#include <QMainWindow>
#include <QString>
#include <QFileDialog>
#include <QPixmap>
#include <QTimer>
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
#include <QDesktopWidget>
#endif
#include <QDir>
#include <QInputDialog>
#include <QSettings>
#include <QAction>
#include <QScreen>
#include <QTabBar>
#include <QShortcut>

#include <LuminaXDG.h>
#include <LUtils.h>
#include "ScreenCapture.h"
#include "AreaSelector.h"

#include "ImageEditor.h"

namespace Ui{
	class MainUI;
};

class MainUI : public QMainWindow{
	Q_OBJECT
public:
	MainUI();
	~MainUI();

public slots:
	void setupIcons();

private:
	Ui::MainUI *ui;
	bool mousegrabbed, picSaved, closeOnSave;
	QRect lastgeom, snapArea;
	QPoint pt_click; //used for area click/release mapping to a snapArea
	QWidget *areaOverlay;
	QString ppath; //previous file path
	QSettings *settings;
	ScreenCapture *screenCapture; //asks the compositor for a picture of a screen
	QTimer *scaleTimer;
	QTabBar *tabbar;

	//Image Editor widget
	ImageEditor *IMG;
	QDateTime lastScreenShot;

	QList<AreaSelector*> areaSelectors; //one for each screen while the user picks an area
	void showAfterCapture(); //bring this window back
	void closeAreaSelectors();

	void showSaveError(QString path);

	QRect pointsToRect(QPoint pt1, QPoint pt2);

	QShortcut *quitShortcut, *openShortcut;
	void showSBMessage(QString msg, int secs);

private slots:
	//Button Slots
	void closeApplication(){
	  this->close();
	}
	void saveScreenshot();
	void quicksave();
	void copyToClipboard();

	void startScreenshot();

	void imgselchanged(bool hassel);
	void imgScalingChanged(int percent = -1);
	void sliderChanged();

	void tabChanged(int);
	void showPopupsChanged(bool);

	//Utility functions to perform a screenshot
	bool getWindow(); //save the chosen target. Always true: nothing has to be picked with the mouse
	void getPixmap(); //take the screenshot and show it
	void areaSelected(QImage area); //the user picked an area on an AreaSelector
	void areaCancelled();

	void quitShortcut_activated();

protected:
	void mousePressEvent(QMouseEvent *ev);
	void mouseMoveEvent(QMouseEvent *ev);
	void mouseReleaseEvent(QMouseEvent *ev);
	void resizeEvent(QResizeEvent *ev);
	void closeEvent( QCloseEvent *ev);
};

#endif
