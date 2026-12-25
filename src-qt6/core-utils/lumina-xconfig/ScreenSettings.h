//===========================================
//  Lumina-DE source code
//  Copyright (c) 2016, Ken Moore
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#ifndef _LUMINA_SCREEN_SETTINGS_BACKEND_H
#define _LUMINA_SCREEN_SETTINGS_BACKEND_H

#include <QString>
#include <QList>
#include <QRect>
#include <QSize>
#include <QStringList>

class ScreenInfo{
  public:
	QString ID;
	QRect geom; //screen geometry
        bool isprimary;
	bool isactive;
	bool isavailable;
	int applyChange; //[<=0: do nothing, 1: deactivate, 2: activate]
	QStringList resList;
	int rotation; //possible values: [-90, 0, 90, 180]
	double scale; //output scale set in the compositor (not changed by this program)

	//The space the screen takes in the monitor layout: the resolution divided by the
	// scale, with width and height swapped when the screen is rotated a quarter turn
	QSize layoutSize() const{
	  double factor = (scale > 0) ? scale : 1.0;
	  QSize size( qRound(geom.width()/factor), qRound(geom.height()/factor) );
	  if(rotation==90 || rotation==-90){ size.transpose(); }
	  return size;
	}

	//Initial Defaults
	ScreenInfo(){
	  applyChange = -1; //initial value is invalid
          isprimary = false;
          isactive = false;
	  isavailable = false;
	  rotation = 0; //no rotation by default
	  scale = 1.0;
	}
	~ScreenInfo(){}
};

class RRSettings{
public:
	//Reset current screen config to match previously-saved settings
	static void ApplyPrevious();
	static void ApplyProfile(QString profile);
	//Setup all the connected monitors as a single mirror
	static void MirrorAll();

	//Read the current screen config from the Wayland compositor
	static QList<ScreenInfo> CurrentScreens();
	static QList<ScreenInfo> PreviousSettings(QString profile="");
	static QStringList savedProfiles();
	static void removeProfile(QString profile);

	//Save the screen config for later
	static bool SaveScreens(QList<ScreenInfo> screens, QString profile = "");

	//Apply screen configuration (false when the compositor refused it)
	static bool Apply(QList<ScreenInfo> screens);

private:
	//Write the layout into the Lumina Wayfire configuration, so the compositor starts with it
	static void SaveToCompositor(QList<ScreenInfo> screens);
};

#endif
