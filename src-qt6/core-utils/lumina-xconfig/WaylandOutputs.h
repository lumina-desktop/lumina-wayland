//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
//  Read and change the monitor layout of the running Wayland compositor
//  with the wlr-output-management protocol (zwlr_output_manager_v1).
//  This replaces the calls to the X11 program "xrandr".
//
//  The class opens its own connection to the compositor, so it also works
//  from the command line options that run before any QApplication exists.
//  Create one, use it, and let it go out of scope: the monitor list is read
//  once in the constructor.
//===========================================
#ifndef _LUMINA_SCREEN_SETTINGS_WAYLAND_OUTPUTS_H
#define _LUMINA_SCREEN_SETTINGS_WAYLAND_OUTPUTS_H

#include <QList>
#include <QString>

#include "ScreenSettings.h"

struct wl_display;
struct wl_registry;
struct zwlr_output_manager_v1;
struct zwlr_output_head_v1;
struct zwlr_output_mode_v1;

//One video mode of a monitor
class OutputMode{
public:
	zwlr_output_mode_v1 *handle = nullptr;
	int width = 0;
	int height = 0;
	int refresh = 0; //mHz
	bool preferred = false;
};

//One monitor connector as the compositor reports it
class OutputHead{
public:
	zwlr_output_head_v1 *handle = nullptr;
	QString name; //connector name, such as "eDP-1"
	bool enabled = false;
	QList<OutputMode*> modes;
	zwlr_output_mode_v1 *currentMode = nullptr;
	int x = 0;
	int y = 0;
	int transform = 0; //wl_output transform value
	double scale = 1.0;
};

class WaylandOutputs{
public:
	WaylandOutputs();
	~WaylandOutputs();

	//False when there is no Wayland compositor or it does not offer the protocol
	bool isValid();

	//The monitors in the format used by the rest of this program
	QList<ScreenInfo> screens();

	//Change the layout. Returns true when the compositor accepted it.
	bool apply(QList<ScreenInfo> screens);

	//Filled in by the protocol event handlers (public for those handlers only)
	wl_display *display = nullptr;
	wl_registry *registry = nullptr;
	zwlr_output_manager_v1 *manager = nullptr;
	QList<OutputHead*> heads;
	quint32 serial = 0;
	bool gotDone = false;
	int applyResult = 0; //0: waiting, 1: succeeded, 2: failed, 3: cancelled

private:
	//The mode of this size with the highest refresh rate (the preferred mode for an empty size)
	OutputMode* findMode(OutputHead *head, QSize size);
};

#endif
