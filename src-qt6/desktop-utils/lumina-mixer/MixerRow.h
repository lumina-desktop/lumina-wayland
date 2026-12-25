//===========================================
//  Lumina Desktop Source Code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
//  One line of the mixer window: name, mute button, volume slider,
//  and for a device the "Default" choice.
//===========================================
#ifndef _LUMINA_MIXER_ROW_H
#define _LUMINA_MIXER_ROW_H

#include <QWidget>
#include <QLabel>
#include <QSlider>
#include <QToolButton>
#include <QRadioButton>

#include "MixerBackend.h"

class MixerRow : public QWidget{
	Q_OBJECT
public:
	MixerRow(QWidget *parent, bool isDevice);
	~MixerRow(){}

	QString id(){ return itemId; }
	void setItem(MixerItem item); //show the values from the sound system

private:
	QString itemId;
	QLabel *nameLabel, *percentLabel;
	QSlider *slider;
	QToolButton *muteButton;
	QRadioButton *defaultButton;

	void showMuted(bool muted);

private slots:
	void sliderMoved(int value);
	void muteClicked(bool muted);
	void defaultClicked();

signals:
	void volumeChosen(QString id, int percent);
	void muteChosen(QString id, bool muted);
	void defaultChosen(QString id);
};

#endif
