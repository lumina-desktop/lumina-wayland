//===========================================
//  Lumina-DE source code
//  Copyright (c) 2016, Ken Moore
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#include "session.h"
#include <QElapsedTimer>

#include <QCoreApplication>
#include <QObject>
#include <QProcess>
#include <QProcessEnvironment>
#include <QDebug>
#include <QSettings>
#include <QDir>

#include <LUtils.h>
#include <LuminaOS.h>
#include <LDesktopUtils.h>
#include <LuminaSingleApplication.h>

#include <sys/types.h>
#include <signal.h>

void LSession::stopCompositor(){
  //The launcher records the process ID of the compositor before it starts it.
  // Asking that process to terminate ends the whole session.
  bool ok = false;
  qint64 compositorPid = qEnvironmentVariable("LUMINA_COMPOSITOR_PID").toLongLong(&ok);
  if(ok && compositorPid > 1){
    qDebug() << "Stopping the compositor, process" << compositorPid;
    ::kill(pid_t(compositorPid), SIGTERM);
  }else{
    qDebug() << "LUMINA_COMPOSITOR_PID is not set: the compositor is left running";
  }
}

void LSession::stopall(){
  stopping = true;
  //Ask everything to close cleanly first (SIGTERM), give the processes up to 2 seconds
  // in total, and only then force-kill what is left.
  for(int i=0; i<PROCS.length(); i++){
    if(PROCS[i]->state()!=QProcess::NotRunning){ PROCS[i]->terminate(); }
  }
  QElapsedTimer waited; waited.start();
  for(int i=0; i<PROCS.length(); i++){
    int remaining = 2000 - int(waited.elapsed());
    if(PROCS[i]->state()!=QProcess::NotRunning && remaining > 0){ PROCS[i]->waitForFinished(remaining); }
  }
  for(int i=0; i<PROCS.length(); i++){
    if(PROCS[i]->state()!=QProcess::NotRunning){ PROCS[i]->kill(); PROCS[i]->waitForFinished(500); }
  }
  stopCompositor();
  QCoreApplication::exit(0);
}

void LSession::procFinished(){
  if(stopping){ return; } //stopall() is already closing everything down
  for(int i=0; i<PROCS.length(); i++){
    if(PROCS[i]->state()!=QProcess::NotRunning){ continue; }
    if(PROCS[i]->objectName()=="runtime"){
      //The desktop process finished: this is a logout
      qDebug() << "Got Desktop Process Finished:" << PROCS[i]->exitCode();
      stopall();
      return;
    }
    //Any other process is a helper program: restart it, but give up after a few times
    // (it may not work on this system, or another program may already do its job)
    int restarts = PROCS[i]->property("restarts").toInt();
    if(restarts >= 3){ continue; }
    PROCS[i]->setProperty("restarts", restarts+1);
    qDebug() << "Restarting helper program:" << PROCS[i]->objectName();
    PROCS[i]->start(QIODevice::ReadOnly);
  }
}

void LSession::startHelper(QString ID, QString setting, QString defaultCommand){
  //A helper is an external program that provides a service Lumina does not have itself.
  // The command comes from the session settings; an empty command turns the helper off.
  QSettings sset("lumina-desktop", "sessionsettings");
  QStringList command = QProcess::splitCommand( sset.value(setting, defaultCommand).toString() );
  if(command.isEmpty()){ qDebug() << "Helper program turned off:" << ID; return; }
  QString program = command.takeFirst();
  if(!LUtils::isValidBinary(program)){ qDebug() << "Helper program not installed:" << program; return; }
  qDebug() << "Starting helper program:" << program << command;
  startProcess(ID, program, command);
}

void LSession::startProcess(QString ID, QString command, QStringList args){
  QString dir = QString(getenv("XDG_CONFIG_HOME"))+"/lumina-desktop/logs";
  QString display = QString(getenv("WAYLAND_DISPLAY"));
  if(!QFile::exists(dir)){ QDir tmp(dir); tmp.mkpath(dir); }
  QString logfile = dir+"/"+ID+"_"+display+".log";
  if(QFile::exists(logfile+".old")){ QFile::remove(logfile+".old"); }
  if(QFile::exists(logfile)){ QFile::rename(logfile,logfile+".old"); }

  QProcess *proc = new QProcess(this);
  proc->setProcessChannelMode(QProcess::MergedChannels);
  proc->setProcessEnvironment( QProcessEnvironment::systemEnvironment() );
  proc->setStandardOutputFile(logfile);
  proc->setObjectName(ID);
  if(ID=="runtime"){
    //Bypass for a hidden dbus file requirement for Qt itself (Qt 5.5.1+?)
    if(!QFile::exists("/etc/machine-id") && !QFile::exists("/var/db/dbus/machine-id")){
      if(LUtils::isValidBinary("dbus-uuidgen") && LUtils::runCmd("dbus-uuidgen --ensure")==0 ){ } //good - the UUID was created successfully
      else{
        qDebug() << "Could not find '/etc/machine-id' or '/var/db/dbus/machine-id': Qt will most likely crash. \nPlease run 'dbus-uuidgen --ensure' with root permissions to generate this file if Lumina does not start properly.";
      }
   }
  }
  proc->start(command, args, QIODevice::ReadOnly);
  connect(proc, SIGNAL(finished(int, QProcess::ExitStatus)), this, SLOT(procFinished()) );
  PROCS << proc;
}

void LSession::start(){
  QString runtime = "lumina-desktop";
  //First check for a valid installation
  if(!LUtils::isValidBinary(runtime) ){
    qDebug() << "[INCOMPLETE LUMINA INSTALLATION] cannot find the desktop binary:" << runtime;
    stopCompositor();
    exit(1);
  }
  if(LUtils::isValidBinary("xdg-user-dirs-update")){
    //Make sure the XDG user directories are created as needed first
    QProcess::execute("xdg-user-dirs-update", QStringList());
  }
  LSingleApplication::removeLocks("lumina-desktop");
  startProcess("runtime", runtime);
  //Optional helper programs, used when they are installed
  startHelper("notifications", "NotificationCommand", "mako"); //desktop notification service
  startHelper("clipboard", "ClipboardCommand", "wl-clip-persist --clipboard regular"); //keeps the clipboard after the source program closes
}

void LSession::checkFiles(){
//internal version conversion examples:
  //  [1.0.0 -> 1000000], [1.2.3 -> 1002003], [0.6.1 -> 6001]
  qDebug() << "[Lumina] Checking User Files";
  QSettings sset("lumina-desktop", "sessionsettings");
  QString OVS = sset.value("DesktopVersion","0").toString(); //Old Version String
  qDebug() << " - Old Version:" << OVS;
  qDebug() << " - Current Version:" << LDesktopUtils::LuminaDesktopVersion();
  bool changed = LDesktopUtils::checkUserFiles(OVS, LDesktopUtils::LuminaDesktopVersion());
  qDebug() << " - Made Changes:" << changed;
  if(changed){
    //Save the current version of the session to the settings file (for next time)
    sset.setValue("DesktopVersion", LDesktopUtils::LuminaDesktopVersion());
  }
  qDebug() << "Finished with user files check";
}
