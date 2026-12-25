//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
//  Access to the windows and workspaces of the Wayland session.
//  This class replaces the LXCB class from the X11 desktop and keeps the
//  names of the functions the desktop uses.
//
//  Windows: the wlr-foreign-toplevel-management protocol.
//  Workspaces: the standard ext-workspace-v1 protocol when the compositor
//    offers it (Wayfire 0.12 and newer), else the Wayfire IPC socket.
//    The IPC socket is the only Wayfire-specific part.
//
//  A window is identified by a WId, as before. Under Wayland the value is an
//  opaque key handed out by this class. It is not a window ID of the display
//  server and has no meaning outside this process.
//===========================================
#ifndef _LUMINA_DESKTOP_WINDOW_SYSTEM_H
#define _LUMINA_DESKTOP_WINDOW_SYSTEM_H

#include <QObject>
#include <QList>
#include <QString>
#include <QIcon>
#include <QWidget> //for WId

#include "wayland/ToplevelTracker.h"
#include "wayland/WorkspaceTracker.h"
#include "wayland/IdleTracker.h"
#include "wayland/WayfireIpc.h"

struct wl_registry;
struct wl_seat;

class LWindowSystem : public QObject{
	Q_OBJECT
public:
	//Note that this is in order of priority
	enum WINDOWVISIBILITY {IGNORE, INVISIBLE, VISIBLE, ACTIVE, ATTENTION};

	LWindowSystem(QObject *parent = 0);
	~LWindowSystem();

	//Window information
	QList<WId> WindowList(); //all the windows of other programs, on every workspace
	WId ActiveWindow(); //the window which has the keyboard focus (0 for none)
	QString WindowClass(WId win); //the application ID
	QString WindowName(WId win); //the window title
	QIcon WindowIcon(WId win); //icon for the application ID (may be null)
	WINDOWVISIBILITY WindowState(WId win);
	bool WindowIsMaximized(WId win);
	bool WindowIsFullscreen(WId win);

	//Window actions
	void ActivateWindow(WId win);
	void MinimizeWindow(WId win);
	void RestoreWindow(WId win); //un-minimize and bring to the front
	void MaximizeWindow(WId win); //toggles between maximized and normal
	void CloseWindow(WId win);

	//Workspaces (numbered from 0, row by row through the compositor's grid)
	int NumberOfWorkspaces();
	int CurrentWorkspace(); //-1 if unknown
	void SetCurrentWorkspace(int number);

	//Idle detection (ext-idle-notify-v1 protocol)
	// SessionIdle() is emitted after saverSeconds without input (time for the screensaver),
	// SessionIdleLock() after lockSeconds (time to lock the screen). 0 turns one off.
	void WatchIdle(int saverSeconds, int lockSeconds);

	//Used by the registry listener
	void registryGlobal(wl_registry *registry, uint32_t name, const char *interface, uint32_t version);

signals:
	void WindowListChanged(); //a window was added, removed or changed
	void WorkspaceChanged(); //the current workspace changed, whoever changed it
	void SessionIdle(); //no input for the first time given to WatchIdle()
	void SessionIdleLock(); //no input for the second time given to WatchIdle()
	void SessionActive(); //input returned after SessionIdle()

private slots:
	void wayfireEventData(); //new data on the Wayfire event connection
	void protocolWorkspacesChanged(); //from the standard workspace protocol

private:
	ToplevelWindow* findWindow(WId win); //0 if the window no longer exists
	bool readWorkspaceGrid(); //fills the four values below from the compositor
	void watchWayfireEvents(); //ask Wayfire to report workspace changes

	bool useWorkspaceProtocol(); //true when the standard protocol has delivered a workspace list

	ToplevelTracker *toplevels;
	WorkspaceTracker *workspaces; //standard workspace protocol (may never become available)
	IdleTracker *idleTracker; //screensaver time
	IdleTracker *lockIdleTracker; //lock time (a tracker has one timeout)
	WayfireIpc wayfire; //for requests which are answered at once
	QLocalSocket *eventSocket; //second connection: Wayfire sends events on it at any time
	QByteArray eventBuffer;
	wl_registry *registry;
	wl_seat *seat;
	QString ownAppId;
	int gridWidth, gridHeight, gridX, gridY;
	qint64 outputId;
};

#endif
