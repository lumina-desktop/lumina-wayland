//===========================================
//  Lumina-DE source code
//  Copyright (c) 2012-2015, Ken Moore
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#ifndef _LUMINA_DESKTOP_SESSION_H
#define _LUMINA_DESKTOP_SESSION_H

#include <QApplication>
#include <QDebug>
#include <QString>
#include <QEvent>
#include <QTranslator>
#include <QSettings>
#include <QProxyStyle>
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
#include <QDesktopWidget>
#endif
#include <QList>
#include <QThread>
#include <QMediaPlayer>
#include <QThread>
#include <QUrl>
#include <QClipboard>

#include "Globals.h"
#include "AppMenu.h"
#include "SettingsMenu.h"
#include "SystemWindow.h"
#include "LDesktop.h"
//#include "WMProcess.h"
//#include "BootSplash.h"
#include <LScreenSaver.h>

#include "LWindowSystem.h"
#include <LuminaSingleApplication.h>

class StatusNotifierWatcher;
class StatusNotifierHost;

/*class MenuProxyStyle : public QProxyStyle{
public:
	int pixelMetric(PixelMetric metric, const QStyleOption *option=0, const QWidget *widget=0) const{
	  if(metric==PM_SmallIconSize){ return 22; } //override QMenu icon size (make it larger)
	  else{ return QProxyStyle::pixelMetric(metric, option, widget); } //use the current style for everything else
	}
};*/

class LSession : public LSingleApplication{
	Q_OBJECT
public:
	LSession(int &argc, char **argv);
	~LSession();

	static QString batteryIconName(int charge, bool charging);

	static bool checkUserFiles();
	//Functions to be called during startup
	void setupSession();

	//The wallpaper of each screen: one "<output name>::::<image file or rgb(r,g,b)>" entry for each desktop
	QStringList desktopBackgrounds();

	//Public start menu buttons
	bool registerStartButton(QString ID);
	void unregisterStartButton(QString ID);

	//System Access
	//Return a pointer to the current session
	static LSession* handle(){
	  return static_cast<LSession*>(LSession::instance());
	}

	static void LaunchApplication(QString cmd); //cmd is re-split on spaces/quotes - only for fixed commands
	static void LaunchApplication(QString program, QStringList args); //arguments passed through verbatim (use for file paths)
	static void LaunchOpen(QString file){ LaunchApplication("lumina-open", QStringList() << file); }
	static void LaunchOpenAction(QString actionID, QString file){ LaunchApplication("lumina-open", QStringList() << "-action" << actionID << file); }
	QFileInfoList DesktopFiles();

	QRect screenGeom(int num);

	AppMenu* applicationMenu();
	void systemWindow();
	SettingsMenu* settingsMenu();
	LWindowSystem *windowSystem; //windows and workspaces of the session
	StatusNotifierHost* trayHost(); //the system tray items of the session (0 before setupSession())

	QSettings* sessionSettings();
	QSettings* DesktopPluginSettings();
	LScreenSaver* screenSaver();

	//Keep track of which non-desktop window should be treated as active
	WId activeWindow(); //This will return the last active window if a desktop element is currently active

	//Temporarily change the session locale (nothing saved between sessions)
	void switchLocale(QString localeCode);

	//Play System Audio
	void playAudioFile(QString filepath);

private:
	QList<LDesktop*> DESKTOPS;
	QFileSystemWatcher *watcher;
	QTimer *screenTimer;
	QTimer *winListTimer; //coalesces bursts of window events into one task manager update
	QRect screenRect;

	//Internal variable for global usage
	AppMenu *appmenu;
	SettingsMenu *settingsmenu;
	SystemWindow *sysWindow;
	QTranslator *currTranslator;
	QMediaPlayer *mediaObj;
	QSettings *sessionsettings, *DPlugSettings;
	bool cleansession;
	LScreenSaver *ScreenSaver;
	//QList<QRect> savedScreens;

	//Start Button Variables
	QString StartButtonID;

	//System Tray (StatusNotifierItem over D-Bus)
	StatusNotifierWatcher *trayWatcher; //the service where programs announce their tray icons
	StatusNotifierHost *trayItems; //the tray icons which were announced

	//Task Manager Variables
	WId lastActiveWin;
	QList<WId> RunningApps;
	QFileInfoList desktopFiles;

	void CleanupSession();

	int VersionStringToNumber(QString version);

public slots:
	void StartLogout();
	void StartShutdown(bool skipupdates = false);
	void StartReboot(bool skipupdates = false);
	void LockScreen();
	void SuspendSystem(); //lock the screen, then suspend

	void reloadIconTheme();

private slots:
	void NewCommunication(QStringList);
	void launchStartupApps(); //used during initialization
	void watcherChange(QString);
	void screensChanged();
	void screenResized(int);
	void windowListChanged(); //from the window system
	void updateWindowList();

	//Internal simplification functions
	void updateDesktops();

signals:
	//Start Button signals
	void StartButtonAvailable();
	void StartButtonActivated();
	//Task Manager Signals
	void WindowListEvent(WId);
	void WindowListEvent();
	//General Signals
	void LocaleChanged();
	void IconThemeChanged();
	void DesktopConfigChanged();
	void SessionConfigChanged();
	void FavoritesChanged();
	void DesktopFilesChanged();
	void MediaFilesChanged();
	void WorkspaceChanged();

};

#endif
