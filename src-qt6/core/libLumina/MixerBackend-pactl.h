//===========================================
//  Lumina Desktop Source Code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
//  Mixer backend for Linux. It runs the program "pactl", which talks to
//  PulseAudio and to PipeWire (through pipewire-pulse) alike.
//  No sound library is linked.
//===========================================
#ifndef _LUMINA_MIXER_BACKEND_PACTL_H
#define _LUMINA_MIXER_BACKEND_PACTL_H

#include "MixerBackend.h"

#include <QProcess>
#include <QTimer>
#include <QStringList>

class PactlBackend : public MixerBackend{
	Q_OBJECT
public:
	PactlBackend(QObject *parent);
	~PactlBackend();

	QString problem();
	QList<MixerItem> items(Kind kind);
	void setVolume(Kind kind, QString id, int percent);
	void setMuted(Kind kind, QString id, bool muted);
	void setDefault(Kind kind, QString id);

private:
	QProcess *watcher;   //"pactl subscribe": prints a line for every change
	QTimer *changeTimer; //collects a burst of changes into one signal
	bool closing;

	QString run(QStringList args, bool *ok = 0);
	QString word(Kind kind); //the name pactl uses in "set-<word>-volume"

private slots:
	void startWatcher();
	void watcherOutput();
	void watcherFinished();
};

#endif
