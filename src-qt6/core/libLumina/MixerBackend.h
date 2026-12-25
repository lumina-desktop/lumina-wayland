//===========================================
//  Lumina Desktop Source Code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
//  Interface between the mixer window and the sound system.
//  The window only uses this class. Each operating system has one
//  source file (MixerBackend-<name>.cpp) with a subclass and with
//  MixerBackend::create(); the build picks the file (see CMakeLists.txt).
//===========================================
#ifndef _LUMINA_MIXER_BACKEND_H
#define _LUMINA_MIXER_BACKEND_H

#include <QObject>
#include <QString>
#include <QList>

//One line in the mixer: a device, or an application that plays sound
struct MixerItem{
  QString id;      //what the backend needs to address the item
  QString name;    //text for the user
  int volume;      //percent
  bool muted;
  bool isDefault;  //devices only: the device new sound goes to (or comes from)
};

class MixerBackend : public QObject{
	Q_OBJECT
public:
	enum Kind{ Output, Input, Stream }; //output devices, input devices, applications playing sound

	MixerBackend(QObject *parent) : QObject(parent){}
	virtual ~MixerBackend(){}

	//Returns the backend for this operating system, or 0 when there is none
	static MixerBackend* create(QObject *parent);

	//Text for the user when the backend cannot work (nothing when all is well)
	virtual QString problem() = 0;

	virtual QList<MixerItem> items(Kind kind) = 0;
	virtual void setVolume(Kind kind, QString id, int percent) = 0;
	virtual void setMuted(Kind kind, QString id, bool muted) = 0;
	virtual void setDefault(Kind kind, QString id) = 0; //Output and Input only

signals:
	void changed(); //something changed in the sound system: read the items again
};

#endif
