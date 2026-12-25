//===========================================
//  Lumina-DE source code
//  Copyright (c) 2015, Ken Moore
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#include "LScreenSaver.h"
#include <QScreen>
#include <QApplication>
#include <QMessageBox>
#include <QProcess>
#include <QFileInfo>
#include <QDir>
#include <QColor>
#include <QLocale>
#include <QRegularExpression>

#include <LSession.h>
#define DEBUG 0

LScreenSaver::LScreenSaver() : QObject(){
  suspendPending = false;
}

LScreenSaver::~LScreenSaver(){
  HideScreenSaver();
}

// ===========
//  PUBLIC SLOTS
// ===========
void LScreenSaver::start(){
  LWindowSystem *windowSystem = LSession::handle()->windowSystem;
  connect(windowSystem, SIGNAL(SessionIdle()), this, SLOT(ShowScreenSaver()), Qt::UniqueConnection);
  connect(windowSystem, SIGNAL(SessionActive()), this, SLOT(HideScreenSaver()), Qt::UniqueConnection);
  connect(windowSystem, SIGNAL(SessionIdleLock()), this, SLOT(idleLock()), Qt::UniqueConnection);
  //The delays can be changed while the session runs (lcc-screensaver)
  connect(DesktopSettings::instance(), SIGNAL(FileModified(DesktopSettings::File)), this, SLOT(settingsFileChanged(DesktopSettings::File)), Qt::UniqueConnection);
  reloadSettings(); //setup all the initial time frames
}

void LScreenSaver::settingsFileChanged(DesktopSettings::File file){
  if(file == DesktopSettings::ScreenSaver){ reloadSettings(); }
}

void LScreenSaver::reloadSettings(){
  int startMinutes = DesktopSettings::instance()->value(DesktopSettings::ScreenSaver, "timedelaymin",10).toInt();
  int lockMinutes = DesktopSettings::instance()->value(DesktopSettings::ScreenSaver, "lockdelaymin",1).toInt();
  //The animations start after the start delay. The screen is locked after the two delays together.
  // A start delay of 0 turns both off.
  int saverSeconds = qMax(0, startMinutes) * 60;
  int lockSeconds = (saverSeconds > 0) ? (saverSeconds + (qMax(0, lockMinutes) * 60)) : 0;
  //With no lock delay the lock comes at once: there is no time for the animations
  if(lockSeconds <= saverSeconds){ saverSeconds = 0; }
  LSession::handle()->windowSystem->WatchIdle(saverSeconds, lockSeconds);
}

void LScreenSaver::LockScreenNow(){
  if(!runLocker()){
    //The user asked for a lock and did not get one: say so on the screen
    QMessageBox::warning(0, tr("Screen Lock"), tr("The screen could not be locked. The screen locker program is not installed or could not be started."));
  }
}

void LScreenSaver::LockThenSuspend(){
  //The system must not go to sleep before the lock is on the screen: it would wake up showing the
  // desktop for a moment, or stay unlocked when the locker fails.
  if(suspendPending){ return; } //already on the way
  QString program;
  QStringList arguments;
  if(!lockerCommand(program, arguments)){ suspendUnlocked(); return; }
  HideScreenSaver();
  QProcess *locker = new QProcess(this);
  locker->setProcessChannelMode(QProcess::ForwardedChannels); //no pipes for the background locker to hold open
  locker->setStandardInputFile(QProcess::nullDevice());
  connect(locker, SIGNAL(finished(int, QProcess::ExitStatus)), this, SLOT(suspendLockerFinished(int, QProcess::ExitStatus)) );
  locker->start(program, arguments);
  if(!locker->waitForStarted(2000)){
    delete locker;
    suspendUnlocked();
    return;
  }
  suspendPending = true;
  //A locker which does not go to the background never reports. After this time it is taken as locked.
  QTimer::singleShot(3000, this, SLOT(suspendLockerTimeout()) );
}

// ===========
//  PRIVATE
// ===========
bool LScreenSaver::lockerCommand(QString &program, QStringList &arguments){
  //A real lock under Wayland needs the ext-session-lock protocol: the compositor then shows nothing but
  // the locker and gives it all the input. A window of this program cannot do that, so an external
  // locker program is used.
  //The command can be changed with "ScreenLockCommand" in the session settings.
  // The command should return once the screen is locked and leave the locker running in the
  // background ("-f" for swaylock): this is how a suspend knows that the lock is in place.
  QString command = LSession::handle()->sessionSettings()->value("ScreenLockCommand", "swaylock -f").toString();
  arguments = QProcess::splitCommand(command);
  if(arguments.isEmpty()){ return false; }
  program = arguments.takeFirst();
  if(!LUtils::isValidBinary(program)){
    qWarning() << "Screen lock: the locker program was not found:" << program << "- the screen was NOT locked";
    return false;
  }
  //swaylock alone shows a plain grey screen. Give it the Lumina look, unless the user has
  // an own swaylock configuration or names a configuration file in the command.
  bool isSwaylock = (QFileInfo(program).fileName()=="swaylock");
  bool configNamed = arguments.contains("-C") || arguments.contains("--config") || !arguments.filter(QRegularExpression("^--config=")).isEmpty();
  QString configHome = QString(getenv("XDG_CONFIG_HOME"));
  if(configHome.isEmpty()){ configHome = QDir::homePath()+"/.config"; }
  bool userConfig = QFile::exists(configHome+"/swaylock/config") || QFile::exists(QDir::homePath()+"/.swaylock/config");
  if(isSwaylock && !configNamed && !userConfig){
    QString lookFile = writeLockerLook( lockerHasClock(program) );
    if(!lookFile.isEmpty()){ arguments << "-C" << lookFile; }
  }
  return true;
}

bool LScreenSaver::lockerHasClock(QString program){
  //"swaylock-effects" is a variant of swaylock that installs under the same program name and can
  // show the time. The two are told apart by the help text: only the variant lists "--clock".
  QProcess help;
  help.setProcessChannelMode(QProcess::MergedChannels);
  help.start(program, QStringList() << "--help");
  if(!help.waitForFinished(2000)){ help.kill(); help.waitForFinished(500); return false; }
  return help.readAllStandardOutput().contains("--clock");
}

QString LScreenSaver::writeLockerLook(bool withClock){
  //The file is a swaylock configuration: one long option on each line, without the leading "--".
  // Only options which swaylock has had for years are used: an option it does not know would stop it from starting.
  //Colors are "rrggbb" or "rrggbbaa". The same colors as the lumina-icons: blue, yellow, red, orange.
  QString inside = "1b1d21cc"; //dark, a little see-through
  QString none = "00000000";
  QStringList lines;
  lines << "# Written by the Lumina desktop each time the screen is locked. Changes to this file are lost.";
  lines << "# For an own look create ~/.config/swaylock/config: Lumina then leaves the look to swaylock.";
  //The wallpaper of each screen as the background
  QString backColor = "1b1d21";
  const QStringList backgrounds = LSession::handle()->desktopBackgrounds();
  for(const QString &entry : backgrounds){
    QString output = entry.section("::::",0,0);
    QString background = entry.section("::::",1,-1);
    if(background.startsWith("rgb(")){
      QStringList parts = background.section(")",0,0).section("(",1,1).split(",");
      if(parts.length()>=3){ backColor = QColor(parts[0].trimmed().toInt(), parts[1].trimmed().toInt(), parts[2].trimmed().toInt()).name().remove("#"); }
    }else if(QFile::exists(background) && !output.isEmpty()){
      lines << "image="+output+":"+background;
    }
  }
  lines << "color="+backColor;
  lines << "scaling=fill";
  //The ring in the middle: always shown, so that the screen is seen to be locked
  lines << "indicator-idle-visible" << "indicator-caps-lock" << "show-failed-attempts" << "ignore-empty-password";
  if(withClock){
    //Time and date inside the ring (swaylock-effects only: plain swaylock would not start with these lines)
    bool twelveHour = QLocale::system().timeFormat(QLocale::ShortFormat).contains("a", Qt::CaseInsensitive);
    lines << "clock" << "indicator";
    lines << QString("timestr=") + (twelveHour ? "%I:%M %p" : "%H:%M");
    lines << "datestr=%a, %d %b";
    lines << "indicator-radius=120" << "indicator-thickness=10";
  }else{
    lines << "indicator-radius=90" << "indicator-thickness=10";
  }
  lines << "font="+QApplication::font().family();
  lines << "inside-color="+inside << "ring-color=0080ff" << "line-color="+none << "separator-color="+none << "text-color=ffffff";
  lines << "key-hl-color=ffffff" << "bs-hl-color=ff8600";
  //While the password is checked
  lines << "inside-ver-color="+inside << "ring-ver-color=369bff" << "line-ver-color="+none << "text-ver-color=ffffff";
  //Wrong password
  lines << "inside-wrong-color="+inside << "ring-wrong-color=ff001c" << "line-wrong-color="+none << "text-wrong-color=ffffff";
  //Input cleared
  lines << "inside-clear-color="+inside << "ring-clear-color=ffe300" << "line-clear-color="+none << "text-clear-color=ffffff";
  //Caps lock is on
  lines << "inside-caps-lock-color="+inside << "ring-caps-lock-color=ff8600" << "line-caps-lock-color="+none << "text-caps-lock-color=ffffff";

  QString filePath = QString(getenv("XDG_CONFIG_HOME"))+"/lumina-desktop/swaylock.conf";
  if(!LUtils::writeFile(filePath, lines, true)){ return ""; }
  return filePath;
}

bool LScreenSaver::runLocker(){
  QString program;
  QStringList arguments;
  if(!lockerCommand(program, arguments)){ return false; }
  HideScreenSaver(); //the locker covers the screen: nothing would be seen of the animations
  return QProcess::startDetached(program, arguments);
}

void LScreenSaver::suspendUnlocked(){
  qWarning() << "Suspend: the screen could not be locked";
  QMessageBox::StandardButton answer = QMessageBox::question(0, tr("Suspend"),
      tr("The screen could not be locked. The screen locker program is not installed or could not be started.\n\nSuspend the system without locking the screen?"),
      QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
  if(answer == QMessageBox::Yes){ LOS::systemSuspend(); }
}

// ===========
//  PRIVATE SLOTS
// ===========
void LScreenSaver::ShowScreenSaver(){
  if(!BASES.isEmpty()){ return; } //already running
  //Do not start over a fullscreen window (videos, presentations).
  // A program can also hold the idle time back itself with the idle-inhibit protocol.
  LWindowSystem *windowSystem = LSession::handle()->windowSystem;
  if(windowSystem->WindowIsFullscreen(windowSystem->ActiveWindow())){ return; }
  if(DEBUG){ qDebug() << "Showing Screen Saver:" << QDateTime::currentDateTime().toString(); }
  const QList<QScreen*> screens = QApplication::screens();
  for(QScreen *screen : screens){
    SSBaseWidget *base = new SSBaseWidget(screen);
    QString plugin = DesktopSettings::instance()->value(DesktopSettings::ScreenSaver, "plugin_"+screen->name(), "").toString();
    if(plugin.isEmpty()){ plugin = DesktopSettings::instance()->value(DesktopSettings::ScreenSaver, "default_plugin","random").toString(); }
    base->setPlugin(plugin);
    base->show();
    base->startPainting();
    BASES << base;
  }
}

void LScreenSaver::HideScreenSaver(){
  if(BASES.isEmpty()){ return; }
  if(DEBUG){ qDebug() << "Hiding Screen Saver:" << QDateTime::currentDateTime().toString(); }
  while(!BASES.isEmpty()){
    SSBaseWidget *base = BASES.takeFirst();
    base->stopPainting();
    base->hide();
    base->deleteLater();
  }
}

void LScreenSaver::idleLock(){
  if(DEBUG){ qDebug() << "Session idle: locking the screen"; }
  runLocker(); //a missing locker is logged. No dialog: nobody is at the screen.
}

void LScreenSaver::suspendLockerFinished(int exitCode, QProcess::ExitStatus status){
  sender()->deleteLater();
  if(!suspendPending){ return; } //the suspend already happened (a locker in the foreground, closed after wake-up)
  suspendPending = false;
  if(status == QProcess::NormalExit && exitCode == 0){ LOS::systemSuspend(); }
  else{ suspendUnlocked(); }
}

void LScreenSaver::suspendLockerTimeout(){
  if(!suspendPending){ return; }
  suspendPending = false;
  LOS::systemSuspend();
}
