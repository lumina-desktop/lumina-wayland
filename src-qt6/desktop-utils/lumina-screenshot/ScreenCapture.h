//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
//  Takes a picture of a screen under Wayland.
//  A Wayland client cannot read the screen by itself: it asks the compositor
//  for a copy through the ext-image-copy-capture-v1 protocol (with
//  ext-image-capture-source-v1 to name the screen).
//
//  The class keeps its own event queue on the application's Wayland
//  connection, so a capture can wait for the compositor's answer without
//  running the Qt event loop.
//===========================================
#ifndef _LUMINA_SCREENSHOT_SCREEN_CAPTURE_H
#define _LUMINA_SCREENSHOT_SCREEN_CAPTURE_H

#include <QImage>
#include <QList>
#include <QScreen>
#include <QString>

struct wl_display;
struct wl_event_queue;
struct wl_registry;
struct wl_shm;
struct ext_output_image_capture_source_manager_v1;
struct ext_image_copy_capture_manager_v1;

class ScreenCapture{
public:
	ScreenCapture();
	~ScreenCapture();

	//False when the session is not Wayland or the compositor does not offer the protocols
	bool isAvailable() const;

	//A picture of one screen. Returns a null image on failure, with the reason in errorText.
	QImage capture(QScreen *screen, bool withCursor = false);

	//A picture of all the screens, placed as they are arranged
	QImage captureAll(bool withCursor = false);

	QString errorText;

	//Used by the protocol listeners
	void registryGlobal(wl_registry *registry, uint32_t name, const char *interface);
	uint32_t bufferWidth, bufferHeight;
	QList<uint32_t> shmFormats;
	bool sessionDone, sessionStopped, frameReady, frameFailed;

private:
	wl_display *display;
	wl_event_queue *queue;
	wl_registry *registry;
	wl_shm *shm;
	ext_output_image_capture_source_manager_v1 *sourceManager;
	ext_image_copy_capture_manager_v1 *captureManager;
};

#endif
