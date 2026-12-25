//===========================================
//  Lumina-DE source code
//  Copyright (c) 2016, Ken Moore
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
//  start-lumina-desktop has two roles:
//
//  1. Launcher (no arguments). Run by the login manager or from a console.
//     It prepares the environment and the user's Wayfire configuration and
//     then turns into the Wayfire compositor.
//  2. Supervisor (--session). Run by Wayfire from the [autostart] section
//     of that configuration. It starts the desktop process and stops the
//     compositor when the desktop process finishes.
//
//  Under X11 the order was the other way round: Lumina started first and
//  launched the window manager.
//===========================================
#include <QDebug>
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QString>

#include "session.h"
#include <LUtils.h>
#include <LDesktopUtils.h>
#include <LuminaOS.h>
#include <LuminaThemes.h>
#include <LuminaXDG.h>
#include <LWayfireConfig.h>

#include <unistd.h>

//Make sure the user has a copy of the Lumina Wayfire configuration.
// Returns the path of the user's file, or an empty string on failure.
static QString setupWayfireConfig(){
  QString confDir = QString(getenv("XDG_CONFIG_HOME"))+"/lumina-desktop";
  QString userFile = confDir+"/wayfire.ini";
  QString defaultFile = LOS::LuminaShare()+"/wayfire.ini";
  if(!QFile::exists(confDir)){ QDir dir; dir.mkpath(confDir); }
  bool needCopy = !QFile::exists(userFile) || (QFileInfo(userFile).size() < 1);
  if(needCopy){
    if(QFile::exists(userFile)){ QFile::remove(userFile); }
    if(!QFile::copy(defaultFile, userFile)){
      qDebug() << "[INCOMPLETE LUMINA INSTALLATION] cannot copy" << defaultFile << "to" << userFile;
      return "";
    }
    QFile::setPermissions(userFile, QFile::ReadOwner | QFile::WriteOwner | QFile::ReadUser | QFile::ReadOther | QFile::ReadGroup);
  }
  //Bring changes of Lumina's default configuration into the user's file (a new Lumina version may
  // add a plugin or an option). A copy of the default last used for this is kept next to the user's
  // file, so only what changed in the default since then is touched and the user's own changes stay.
  QString seenDefaultFile = confDir+"/wayfire-default.ini";
  QFile seenDefault(seenDefaultFile);
  QFile newDefault(defaultFile);
  bool defaultChanged = true;
  if(seenDefault.open(QIODevice::ReadOnly) && newDefault.open(QIODevice::ReadOnly)){
    defaultChanged = (seenDefault.readAll() != newDefault.readAll());
  }
  seenDefault.close();
  newDefault.close();
  if(defaultChanged){
    if(!needCopy){
      QStringList changes = LWayfireConfig::applyNewDefaults(defaultFile, seenDefaultFile);
      if(!changes.isEmpty()){ qDebug() << "Updated" << userFile << "from the new Lumina defaults:" << changes; }
    }
    if(QFile::exists(seenDefaultFile)){ QFile::remove(seenDefaultFile); }
    QFile::copy(defaultFile, seenDefaultFile);
    QFile::setPermissions(seenDefaultFile, QFile::ReadOwner | QFile::WriteOwner | QFile::ReadUser | QFile::ReadOther | QFile::ReadGroup);
  }
  return userFile;
}

//Replace this process with another program. Only returns on failure.
static int replaceProcess(const QStringList &command){
  QList<QByteArray> storage;
  for(const QString &part : command){ storage << part.toLocal8Bit(); }
  QList<char*> arguments;
  for(QByteArray &part : storage){ arguments << part.data(); }
  arguments << nullptr;
  execvp(arguments.first(), arguments.data());
  qDebug() << "Could not start" << command.first() << ":" << strerror(errno);
  return 1;
}

//Role 1: prepare the environment and become the compositor
static int launchCompositor(const QString &ownProgram){
  //A session needs a D-Bus session bus. Login managers normally provide one.
  // When there is none (a start from a text console), run again inside dbus-run-session.
  if(qEnvironmentVariableIsEmpty("DBUS_SESSION_BUS_ADDRESS") && LUtils::isValidBinary("dbus-run-session")){
    qDebug() << "No D-Bus session bus found: starting one";
    return replaceProcess(QStringList() << "dbus-run-session" << "--" << ownProgram);
  }

  //Environment for everything that runs in the session
  LTHEME::LoadCustomEnvSettings(); //also sets the default XDG_* variables
  setenv("DESKTOP_SESSION","Lumina",1);
  setenv("XDG_CURRENT_DESKTOP","Lumina",1);
  setenv("XDG_SESSION_TYPE","wayland",1);
  setenv("QT_QPA_PLATFORMTHEME","lthemeengine",1);
  setenv("QT_NO_GLIB", "1", 1); //Disable the glib event loop within Qt at runtime (performance hit + bugs)
  unsetenv("QT_AUTO_SCREEN_SCALE_FACTOR");

  QString config = setupWayfireConfig();
  if(config.isEmpty()){ return 1; }
  if(!LUtils::isValidBinary("wayfire")){
    qDebug() << "[INCOMPLETE LUMINA INSTALLATION] the wayfire binary is missing - cannot continue";
    return 1;
  }
  if(QFile::exists(QDir::tempPath()+"/.luminastopping")){
    QFile::remove(QDir::tempPath()+"/.luminastopping");
  }
  if(!qEnvironmentVariableIsEmpty("WAYLAND_DISPLAY") || !qEnvironmentVariableIsEmpty("DISPLAY")){
    qDebug() << "NOTE: a desktop is already running here. Wayfire will start nested, as a window inside it.";
    qDebug() << "      Start from a text console or the login manager for a full session.";
  }
  //The compositor keeps this process ID. The supervisor uses it to end the session.
  setenv("LUMINA_COMPOSITOR_PID", QByteArray::number(qint64(getpid())).constData(), 1);
  qDebug() << "Starting the Lumina desktop: wayfire -c" << config;
  return replaceProcess(QStringList() << "wayfire" << "-c" << config);
}

//Role 2: supervise the desktop process inside the compositor
static int runSupervisor(int argc, char **argv){
  if(qEnvironmentVariableIsEmpty("WAYLAND_DISPLAY")){
    qDebug() << "start-lumina-desktop --session must be started by the compositor (WAYLAND_DISPLAY is not set)";
    return 1;
  }
  qDebug() << "Starting the Lumina session on" << qgetenv("WAYLAND_DISPLAY");
  unsetenv("QT_QPA_PLATFORMTHEME"); //this process does not use the Lumina theme plugin
  QApplication a(argc, argv);
    setenv("QT_QPA_PLATFORMTHEME","lthemeengine",1); //for the processes started from here
  LSession sess;
    sess.checkFiles(); //Make sure user files are created/installed first
    sess.start();
  int retCode = a.exec();
  qDebug() << "Finished Closing Down Lumina";
  return retCode;
}

int main(int argc, char ** argv)
{
    bool supervisor = false;
    if (argc > 1) {
      if (QString(argv[1]) == QString("--version")){
        qDebug() << LDesktopUtils::LuminaDesktopVersion();
        return 0;
      }else if(QString(argv[1]) == QString("--session")){
        supervisor = true;
      }
    }
    if(!QFile::exists(LOS::LuminaShare())){
      qDebug() << "Lumina does not appear to be installed correctly. Cannot find: " << LOS::LuminaShare();
      return 1;
    }
    if(supervisor){ return runSupervisor(argc, argv); }
    //Find the absolute path of this program, for the D-Bus restart
    QString ownProgram = QString(argv[0]).section("/",-1);
    if(!LUtils::isValidBinary(ownProgram)){ ownProgram = QString(argv[0]); } //not in PATH: use it as it was called
    return launchCompositor(ownProgram);
}
