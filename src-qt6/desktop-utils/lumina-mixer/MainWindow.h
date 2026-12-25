//===========================================
//  Lumina Desktop Source Code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
//  The mixer window: three pages (output devices, input devices,
//  applications), each a list of MixerRow lines.
//===========================================
#ifndef _LUMINA_MIXER_MAIN_WINDOW_H
#define _LUMINA_MIXER_MAIN_WINDOW_H

#include <QWidget>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QLabel>
#include <QList>

#include "MixerBackend.h"
#include "MixerRow.h"

class MainWindow : public QWidget{
	Q_OBJECT
public:
	MainWindow();
	~MainWindow(){}

private:
	MixerBackend *backend;
	QLabel *problemLabel;
	QTabWidget *tabs;
	//One entry for each MixerBackend::Kind (Output, Input, Stream)
	QVBoxLayout *rowLayouts[3];
	QLabel *emptyLabels[3];
	QList<MixerRow*> rows[3];

	void addPage(MixerBackend::Kind kind, QString title, QString emptyText);
	void updatePage(MixerBackend::Kind kind);

private slots:
	void refresh();
};

#endif
