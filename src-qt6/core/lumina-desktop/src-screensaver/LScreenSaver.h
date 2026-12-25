//===========================================
//  Lumina-DE source code
//  Copyright (c) 2015, Ken Moore
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
//  Screensaver animations, automatic screen lock, and lock before suspend.
//
//  Under Wayland:
//  - Idle time comes from the compositor (ext-idle-notify protocol, through
//    the window system class). A Wayland client cannot see the input of
//    other programs, so nothing is polled here.
//  - The animations run in one overlay window for each screen (SSBaseWidget).
//    They are decoration only: they do not lock anything.
//  - The lock is an external locker program using the session lock protocol.
//  - Display power saving is done by the compositor (Wayfire's idle plugin,
//    option idle/dpms_timeout in the Lumina wayfire.ini).
//===========================================
#ifndef _LUMINA_DESKTOP_SCREEN_SAVER_H
#define _LUMINA_DESKTOP_SCREEN_SAVER_H

#include "global-includes.h"
#include <QProcess>

#include "SSBaseWidget.h"

class LScreenSaver : public QObject{
	Q_OBJECT
public:
	LScreenSaver();
	~LScreenSaver();

private:
	QList<SSBaseWidget*> BASES; //one for each screen while the animations run
	bool suspendPending; //the locker was started for a suspend, and the suspend has not happened yet

	bool lockerCommand(QString &program, QStringList &arguments); //the screen locker to run. Returns false if there is none
	bool lockerHasClock(QString program); //true for swaylock-effects, which can show the time
	QString writeLockerLook(bool withClock); //write the look of the lock screen for swaylock. Returns the file, or nothing if it could not be written
	bool runLocker(); //start the external screen locker. Returns false if it could not be started
	void suspendUnlocked(); //the lock failed: ask whether to suspend anyway

public slots:
	void start();
	void reloadSettings();
	void settingsFileChanged(DesktopSettings::File file); //a desktop settings file was changed by another program
	void LockScreenNow();
	void LockThenSuspend(); //lock the screen, and suspend the system once the lock is in place

private slots:
	void ShowScreenSaver(); //the session was idle for the screensaver delay
	void HideScreenSaver(); //input returned
	void idleLock(); //the session was idle for the screensaver delay and the lock delay
	void suspendLockerFinished(int exitCode, QProcess::ExitStatus status);
	void suspendLockerTimeout();
};

#endif
