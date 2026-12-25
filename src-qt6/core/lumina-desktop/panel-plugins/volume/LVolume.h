//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
//  Panel plugin "volume": a button that shows the volume of the default
//  output device. Its menu has a slider, a mute button and an entry that
//  starts the audio mixer. The mouse wheel over the button changes the volume.
//  The sound system is reached through MixerBackend (libLumina), the same
//  class the audio mixer program uses.
//===========================================
#ifndef _LUMINA_DESKTOP_PANEL_VOLUME_PLUGIN_H
#define _LUMINA_DESKTOP_PANEL_VOLUME_PLUGIN_H

#include <QMenu>
#include <QSlider>
#include <QLabel>
#include <QToolButton>
#include <QAction>

#include <MixerBackend.h>

#include "../LPPlugin.h"
#include "../LTBWidget.h"

class LVolumePlugin : public LPPlugin{
	Q_OBJECT
public:
	LVolumePlugin(QWidget *parent = 0, QString id = "volume", bool horizontal=true);
	~LVolumePlugin();

private:
	MixerBackend *backend; //0 on a system without a mixer backend
	LTBWidget *button;
	QMenu *menu;
	QLabel *deviceLabel, *percentLabel;
	QSlider *slider;
	QToolButton *muteButton;
	QAction *mixerAction;

	//The default output device, as last read
	bool haveDevice;
	QString deviceId, deviceName;
	int volume; //percent
	bool muted;

	void showState(); //icons, texts and slider from the values above

private slots:
	void readDevice(); //ask the sound system for the default output device
	void sliderMoved(int percent);
	void muteClicked();
	void wheelScrolled(int steps);
	void startMixer();

public slots:
	void LocaleChange(); //set the texts
	void ThemeChange(); //set the icons
	void OrientationChange(); //fit the button to the panel
};

#endif
