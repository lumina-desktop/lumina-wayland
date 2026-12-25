//===========================================
//  Lumina-DE source code
//  Copyright (c) 2016, Ken Moore
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#include <QProcess>
#include "ScreenSettings.h"
#include "WaylandOutputs.h"
#include <LUtils.h>
#include <LWayfireConfig.h>
#include <QDebug>
#include <QSettings>

//Reset current screen config to match previously-saved settings
void RRSettings::ApplyPrevious(){
  QList<ScreenInfo> screens;
  QSettings set("lumina-desktop","lumina-xconfig");
  if(set.allKeys().isEmpty()){ return; }
  QString profile = set.value("default_profile","").toString();
  if(profile.isEmpty() || !savedProfiles().contains(profile) ){ screens = PreviousSettings(); }
  else{ screens = PreviousSettings(profile); }
  //Now reset the display
  RRSettings::Apply(screens);
}

void RRSettings::ApplyProfile(QString profile){
  //Make sure the profile exists first
  if( !RRSettings::savedProfiles().contains(profile) ){ return; }
  //Now load/apply the profile
  QList<ScreenInfo> screens = RRSettings::PreviousSettings(profile);
  RRSettings::Apply(screens);
}

void RRSettings::MirrorAll(){
  QList<ScreenInfo> screens = RRSettings::CurrentScreens();
  //Now find the highest resolution supported by all connected monitors
  QStringList combined;
  bool starting = true;
  for(int i=0; i<screens.length(); i++){
    //qDebug() << "Got Screen:" << screens[i].ID << screens[i].isavailable << screens[i].isactive << screens[i].resList;
    if(!screens[i].isavailable){ continue; }
    if(combined.isEmpty() && starting){ combined = screens[i].resList; starting = false; }
    else{
      for(int j=0; j<combined.length(); j++){
        QString res = combined[j].section(" ",0,0, QString::SectionSkipEmpty);
        if( screens[i].resList.filter(res).isEmpty() ){
          combined.removeAt(j); j--;
        }
      }
    }
  }
  //Get the highest res in the combined list
  if(combined.isEmpty()){
    qDebug() << "Could not find any common resolutions between the available monitors!";
    return;
  }
  //qDebug() << "Got combined res list:" << combined;
  QSize max;
  for(int i=0; i<combined.length(); i++){
    QString res = combined[i].section(" ",0,0, QString::SectionSkipEmpty);
    QSize tmp(res.section("x",0,0).toInt(), res.section("x",1,1).toInt() );
    if(tmp.width()>=max.width() && tmp.height()>=max.height()){ max = tmp; }
  }
  qDebug() << "Detected max unified resolution:" << max;
  //Setup one monitor with that resolution, and mirror the rest of them
  // The output management protocol cannot mirror, so this goes through the Wayfire configuration:
  // the first screen gets the common resolution, every other screen gets "mode = mirror <first screen>".
  // Wayfire applies the change as soon as the file is written.
  QString source;
  for(int i=0; i<screens.length(); i++){
    if(!screens[i].isavailable){ continue; } //skip it, not available at the moment
    QString section = "output:"+screens[i].ID;
    if(source.isEmpty()){
      source = screens[i].ID;
      LWayfireConfig::setValue(section, "mode", QString::number(max.width())+"x"+QString::number(max.height()) );
      LWayfireConfig::setValue(section, "position", "0, 0");
      LWayfireConfig::setValue(section, "transform", "normal");
    }else{
      LWayfireConfig::setValue(section, "mode", "mirror "+source);
    }
  }
}

//Read the current screen config from the Wayland compositor
// (the X11 program "xrandr -q" was run and parsed here)
// Note: Wayland has no "primary" screen, so isprimary is only ever set from the saved settings
QList<ScreenInfo> RRSettings::CurrentScreens(){
  WaylandOutputs outputs;
  return outputs.screens(); //empty when there is no compositor or no output management protocol
}

QList<ScreenInfo> RRSettings::PreviousSettings(QString profile){
  QSettings set("lumina-desktop","lumina-xconfig");
  if(profile.isEmpty()){ set.beginGroup("MonitorSettings"); }
  else{ set.beginGroup("MonitorProfiles/"+profile); }
  //Setup a couple lists
  QStringList devs = set.childGroups(); //known/saved devices
  QList<ScreenInfo> screens = RRSettings::CurrentScreens();
  QStringList lastactive = set.value("lastActive",QStringList()).toStringList();
  //Now go through all the saved settings and put that info into the array
  QString primary;
  QStringList avail;
  for(int i=0; i<screens.length(); i++){
    if(devs.contains(screens[i].ID) && screens[i].isavailable){ //only load settings for monitors which are currently attached
      avail << screens[i].ID; //currently available
      set.beginGroup(screens[i].ID);
        screens[i].geom = set.value("geometry", QRect()).toRect();
        screens[i].isprimary = set.value("isprimary", false).toBool();
        if(screens[i].isprimary){ primary = screens[i].ID; }
        if(screens[i].isactive){ screens[i].applyChange = (lastactive.contains(screens[i].ID) ? 0 : 1); } //keep/disable
        else{ screens[i].applyChange = (lastactive.contains(screens[i].ID) ? 2 : 0); } //turn on a saved-active monitor that is off now
        screens[i].rotation = set.value("rotation",0).toInt();
      set.endGroup();
    }else if(screens[i].isactive){
      screens[i].applyChange = 1; //disable monitor - not enabled in the default settings
    }
  }

  //Quick checks for simple systems - just use current X config as-is
  if(devs.isEmpty() && (avail.filter("LVDS").isEmpty() || screens.length()==1) ){ return screens; }

  //Typical ID's: LVDS-[], DVI-I-[], DP-[], HDMI-[], VGA-[]
  //"LVDS" or "eDP" is the built-in laptop display normally
  if(primary.isEmpty()){
    QStringList priority; priority << "LVDS" << "eDP" << "DP" << "HDMI" << "DVI" << "VGA";
    for(int i=0; i<priority.length() && primary.isEmpty(); i++){
      QStringList filter = avail.filter(priority[i]);
      if(!filter.isEmpty()){ filter.sort(); primary = filter.first(); }
    }
    if(primary.isEmpty() && !avail.isEmpty()){ primary = avail.first(); }
  }
  //Ensure only one monitor is primary, and reset a few flags
  for(int i=0; i<screens.length(); i++){
    if(screens[i].ID!=primary){ screens[i].isprimary = false; }
  }
  return screens;
}

QStringList RRSettings::savedProfiles(){
  QSettings set("lumina-desktop","lumina-xconfig");
  set.beginGroup("MonitorProfiles");
  return set.childGroups();
}

void RRSettings::removeProfile(QString profile){
  QSettings set("lumina-desktop","lumina-xconfig");
  set.beginGroup("MonitorProfiles");
  QStringList known = set.childGroups();
  if(known.contains(profile) && !profile.isEmpty()){
    set.remove(profile);
  }
}

//Save the screen config for later
bool RRSettings::SaveScreens(QList<ScreenInfo> screens, QString profile){
  QSettings set("lumina-desktop","lumina-xconfig");
  if(profile.isEmpty()){ set.beginGroup("MonitorSettings"); }
  else{ set.beginGroup("MonitorProfiles/"+profile); }
  //Setup a couple lists
  QStringList olddevs = set.childGroups();
  QStringList active;
  //Now go through all the current screens and save that info
  for(int i=0; i<screens.length(); i++){
    olddevs.removeAll(screens[i].ID); //this is still a valid device
    if(screens[i].isactive){ active << screens[i].ID; }
    set.beginGroup(screens[i].ID);
      set.setValue("geometry", screens[i].geom);
      set.setValue("isprimary", screens[i].isprimary);
      set.setValue("rotation", screens[i].rotation);
    set.endGroup();
  }
  set.setValue("lastActive",active);
  //Clean up any old device settings (no longer available for this hardware)
  for(int i=0; i<olddevs.length(); i++){
    set.remove(olddevs[i]);
  }
  //The default layout (not a named profile) is also what the compositor starts with
  if(profile.isEmpty()){ SaveToCompositor(screens); }
  return true;
}

//Apply screen configuration
bool RRSettings::Apply(QList<ScreenInfo> screens){
  //Verify that there is at least 1 active/enabled monitor first
  bool foundactive = false;
  for(int i=0; i<screens.length() && !foundactive; i++){
    if(screens[i].isactive){ foundactive = (screens[i].applyChange!=1); } //make sure we are not turning it off
    else{ foundactive = (screens[i].applyChange==2); }
  }
  if(!foundactive){ return false; } //never disable all screens
  //Hand the layout to the compositor (the X11 program "xrandr" was run here)
  // A screen that is off and stays off is left alone, one with applyChange==2 is switched on with the
  // requested size (the recommended mode when no size is given), one with applyChange==1 is switched off
  WaylandOutputs outputs;
  return outputs.apply(screens);
}

//Write the layout into the Lumina Wayfire configuration: one [output:<name>] section per screen.
// Wayfire reads these when it starts, so the saved layout is in place before the desktop appears.
// Wayfire also applies them as soon as the file is written.
void RRSettings::SaveToCompositor(QList<ScreenInfo> screens){
  for(int i=0; i<screens.length(); i++){
    QString section = "output:"+screens[i].ID;
    bool active = (screens[i].applyChange==2) || (screens[i].isactive && screens[i].applyChange!=1);
    if(!active){
      LWayfireConfig::setValue(section, "mode", "off");
      continue;
    }
    if(screens[i].geom.size().isEmpty()){ LWayfireConfig::setValue(section, "mode", "auto"); }
    else{ LWayfireConfig::setValue(section, "mode", QString::number(screens[i].geom.width())+"x"+QString::number(screens[i].geom.height()) ); }
    LWayfireConfig::setValue(section, "position", QString::number(screens[i].geom.x())+", "+QString::number(screens[i].geom.y()) );
    //Wayfire transform names: a quarter turn to the left is "90", to the right is "270"
    QString transform = "normal";
    if(screens[i].rotation==-90){ transform = "90"; }
    else if(screens[i].rotation==90){ transform = "270"; }
    else if(screens[i].rotation==180){ transform = "180"; }
    LWayfireConfig::setValue(section, "transform", transform);
  }
}
