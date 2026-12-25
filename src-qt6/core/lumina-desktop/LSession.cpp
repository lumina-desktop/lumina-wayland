//===========================================
//  Lumina-DE source code
//  Copyright (c) 2012-2015, Ken Moore
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#include "LSession.h"
#include <LuminaOS.h>

#include <QTime>
#include <QScreen>
#include <QtConcurrent>
#include <QMimeData>
#include <QtGlobal>
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QAudioOutput>
#endif
#include "BootSplash.h"
#include "statusnotifier/StatusNotifierWatcher.h"
#include "statusnotifier/StatusNotifierHost.h"

#include <LUtils.h>
#include <ExternalProcess.h>
#include <LIconCache.h>

#include <unistd.h> //for usleep() usage
#define DEBUG 0

LIconCache *ICONS = 0;

LSession::LSession(int &argc, char ** argv) : LSingleApplication(argc, argv, "lumina-desktop"){
 windowSystem = 0;
 trayWatcher = 0;
 trayItems = 0;
 if(this->isPrimaryProcess()){
  //Fixed application ID for the desktop's own windows (the window system filters them out of the task manager)
  this->setDesktopFileName("lumina-desktop");
  connect(this, SIGNAL(InputsAvailable(QStringList)), this, SLOT(NewCommunication(QStringList)) );
  this->setApplicationName("Lumina Desktop Environment");
  this->setApplicationVersion( LDesktopUtils::LuminaDesktopVersion() );
  this->setOrganizationName("LuminaDesktopEnvironment");
  this->setQuitOnLastWindowClosed(false); //since the LDesktop's are not necessarily "window"s
  //Enabled a few of the simple effects by default
  this->setEffectEnabled( Qt::UI_AnimateMenu, true);
  this->setEffectEnabled( Qt::UI_AnimateCombo, true);
  this->setEffectEnabled( Qt::UI_AnimateTooltip, true);
  //this->setAttribute(Qt::AA_UseDesktopOpenGL);
  //this->setStyle( new MenuProxyStyle); //QMenu icon size override
  sysWindow = 0;
  lastActiveWin = 0;
  cleansession = true;
  ICONS = new LIconCache(this);
  screenTimer = new QTimer(this);
    screenTimer->setSingleShot(true);
    screenTimer->setInterval(50);
    connect(screenTimer, SIGNAL(timeout()), this, SLOT(updateDesktops()) );
  winListTimer = new QTimer(this);
    winListTimer->setSingleShot(true);
    winListTimer->setInterval(20);
    connect(winListTimer, SIGNAL(timeout()), this, SLOT(updateWindowList()) );
  for(int i=1; i<argc; i++){
    if( QString::fromLocal8Bit(argv[i]) == "--noclean" ){ cleansession = false; break; }
  }
  windowSystem = new LWindowSystem(this); //need access to the window list right away
  connect(windowSystem, SIGNAL(WindowListChanged()), this, SLOT(windowListChanged()) );
  connect(windowSystem, SIGNAL(WorkspaceChanged()), this, SIGNAL(WorkspaceChanged()) );
  //initialize the empty internal pointers to 0
  appmenu = 0;
  settingsmenu = 0;
  currTranslator=0;
  mediaObj=0;
  sessionsettings=0;
  ScreenSaver=0;
  connect(this, SIGNAL(screenAdded(QScreen*)), this, SLOT(screensChanged()) );
  connect(this, SIGNAL(screenRemoved(QScreen*)), this, SLOT(screensChanged()) );
  connect(this, SIGNAL(primaryScreenChanged(QScreen*)), this, SLOT(screensChanged()) );

  //NOTE: the clipboard is no longer kept alive here. Under Wayland a program only sees clipboard
  // changes while it has keyboard focus, so the session supervisor starts an external
  // program for it (wl-clip-persist). Two programs doing this would take the clipboard from each other.
 } //end check for primary process
}

LSession::~LSession(){
 if(this->isPrimaryProcess()){
  //WM->stopWM();
  for(int i=0; i<DESKTOPS.length(); i++){
    DESKTOPS[i]->deleteLater();
  }
  //delete WM;
  settingsmenu->deleteLater();
  appmenu->deleteLater();
  if(ScreenSaver!=0){ ScreenSaver->deleteLater(); }
  delete currTranslator;
  if(mediaObj!=0){delete mediaObj;}
 }
}

//Static function so everything can get the same icon name
QString LSession::batteryIconName(int charge, bool charging){
  int icon = -1;

  // Old code with only a few different battery levels shown
  //if (charge > 90) { icon = 4; }
  //else if (charge > 70) { icon = 3; }
  //else if (charge > 20) { icon = 2; }
  //else if (charge > 5) { icon = 1; }
  //else if (charge > 0 ) { icon = 0; }

  // New code with battery levels for every 10% difference shown
  // Add 5% in order to round to nearest 10%
  // E.g. 85% to 94% will show 90% icon
  // Note: icon is an arbitrary integer used in a case statement later
  // 0 - 10 are for discharging states, 11+ are for charging
  icon = (charge + 5) / 10;

  if(charging){ icon += 11; }

  // Some icons may not be available for some themes, so build a list
  // of alternatives
  QStringList iconList;
    switch (icon) {

      // Draining
      case 0:
        iconList << "battery-00" << "battery-000" << "battery-empty" << "battery-caution";
        break;
      case 1:
        iconList << "battery-10" << "battery-010" << "battery-low" << "battery-caution";
        break;
      case 2:
        iconList << "battery-20" << "battery-020" << "battery-low" << "battery-caution";
        break;
      case 3:
        iconList << "battery-30" << "battery-030" << "battery-low" << "battery-caution";
        break;
      case 4:
        iconList << "battery-40" << "battery-040" << "battery-good";
        break;
      case 5:
        iconList << "battery-50" << "battery-050" << "battery-good";
        break;
      case 6:
        iconList << "battery-60" << "battery-060" << "battery-good";
        break;
      case 7:
        iconList << "battery-70" << "battery-070" << "battery-good";
        break;
      case 8:
        iconList << "battery-80" << "battery-080" << "battery-good";
        break;
      case 9:
      case 10:
        iconList << "battery-100" << "battery-full";
        break;

      // Charging
      case 11:
        iconList << "battery-00-charging" << "battery-000-charging" << "battery-empty-charging" << "battery-caution-charging"
		<< "battery-charging-00" << "battery-charging-000" << "battery-charging-empty" << "battery-charging-caution";
        break;
      case 12:
        iconList << "battery-01-charging" << "battery-010-charging" << "battery-empty-charging" << "battery-caution-charging"
		<< "battery-charging-01" << "battery-charging-010" << "battery-charging-empty" << "battery-charging-caution";
        break;
      case 13:
        iconList << "battery-20-charging" << "battery-020-charging" << "battery-empty-charging" << "battery-caution-charging"
		<< "battery-charging-20" << "battery-charging-020" << "battery-charging-empty" << "battery-charging-caution";
        break;
      case 14:
        iconList << "battery-30-charging" << "battery-030-charging" << "battery-low-charging" << "battery-caution-charging"
		<< "battery-charging-30" << "battery-charging-030" << "battery-charging-low" << "battery-charging-caution";
        break;
      case 15:
        iconList << "battery-40-charging" << "battery-040-charging" << "battery-low-charging" << "battery-caution-charging"
		<< "battery-charging-40" << "battery-charging-040" << "battery-charging-low" << "battery-charging-caution";
        break;
      case 16:
        iconList << "battery-50-charging" << "battery-050-charging" << "battery-low-charging" << "battery-caution-charging"
		<< "battery-charging-50" << "battery-charging-050" << "battery-charging-low" << "battery-charging-caution";
        break;
      case 17:
        iconList << "battery-60-charging" << "battery-060-charging" << "battery-good-charging"
		<< "battery-charging-60" << "battery-charging-060" << "battery-charging-good";
        break;
      case 18:
        iconList << "battery-70-charging" << "battery-070-charging" << "battery-good-charging"
		<< "battery-charging-70" << "battery-charging-070" << "battery-charging-good";
        break;
      case 19:
        iconList << "battery-80-charging" << "battery-080-charging" << "battery-good-charging"
		<< "battery-charging-80" << "battery-charging-080" << "battery-charging-good";
        break;
      case 20:
      case 21:
        if(charge==100){ iconList << "battery-full-charged"; }
        iconList << "battery-100-charging" << "battery-full-charging"
		<< "battery-charging-100" << "battery-charging-full";
        break;
      default:
        iconList << "battery-unknown" << "battery-missing";
        break;
    }
    iconList << "battery"; //generic battery icon
    for(int i=0; i<iconList.length(); i++){
      if( QIcon::hasThemeIcon(iconList[i]) ){ return iconList[i]; }
    }
    return ""; //no icon found
}

void LSession::setupSession(){
  //Seed random number generator (if needed)
  // QRandomGenerator is auto-seeded, no manual seeding needed

  currTranslator = LUtils::LoadTranslation(this, "lumina-desktop");
  BootSplash splash;
    splash.showScreen("init");
  qDebug() << "Initializing Session";
  if(QFile::exists("/tmp/.luminastopping")){ QFile::remove("/tmp/.luminastopping"); }
  QElapsedTimer* timer = 0;
  if(DEBUG){ timer = new QElapsedTimer(); timer->start(); qDebug() << " - Init srand:" << timer->elapsed();}

  //Setup the QSettings default paths
    splash.showScreen("settings");
  if(DEBUG){ qDebug() << " - Init QSettings:" << timer->elapsed();}
  sessionsettings = new QSettings("lumina-desktop", "sessionsettings");
  DPlugSettings = new QSettings("lumina-desktop","pluginsettings/desktopsettings");
  //Load the proper translation files
  if(sessionsettings->value("ForceInitialLocale",false).toBool()){
    //Some system locale override it in place - change the env first
    LUtils::setLocaleEnv( sessionsettings->value("InitLocale/LANG","").toString(), \
				sessionsettings->value("InitLocale/LC_MESSAGES","").toString(), \
				sessionsettings->value("InitLocale/LC_TIME","").toString(), \
				sessionsettings->value("InitLocale/LC_NUMERIC","").toString(), \
				sessionsettings->value("InitLocale/LC_MONETARY","").toString(), \
				sessionsettings->value("InitLocale/LC_COLLATE","").toString(), \
				sessionsettings->value("InitLocale/LC_CTYPE","").toString() );
  }
//use the system settings
  //Setup the user's lumina settings directory as necessary
    //splash.showScreen("user");
  //if(DEBUG){ qDebug() << " - Init User Files:" << timer->elapsed();}
  //checkUserFiles(); //adds these files to the watcher as well

  //Initialize the internal variables
  DESKTOPS.clear();

  //Start the system tray before the panels are created
  // - the watcher is the D-Bus service where programs announce their tray icons
  //   (if another program already provides it, that one is used)
  // - the host follows the watcher and holds the announced items for the panel plugins
    splash.showScreen("systray");
  if(DEBUG){ qDebug() << " - Init System Tray:" << timer->elapsed();}
  trayWatcher = new StatusNotifierWatcher(this);
  trayWatcher->start();
  trayItems = new StatusNotifierHost(this);
  trayItems->start();

  //Initialize the global menus
  qDebug() << " - Initialize system menus";
    splash.showScreen("apps");
  if(DEBUG){ qDebug() << " - Init AppMenu:" << timer->elapsed();}
  appmenu = new AppMenu();

    splash.showScreen("menus");
  if(DEBUG){ qDebug() << " - Init SettingsMenu:" << timer->elapsed();}
  settingsmenu = new SettingsMenu();
  if(DEBUG){ qDebug() << " - Init SystemWindow:" << timer->elapsed();}
  sysWindow = new SystemWindow();

  //Initialize the desktops
    splash.showScreen("desktop");
  if(DEBUG){ qDebug() << " - Init Desktops:" << timer->elapsed();}
  desktopFiles = QDir(LUtils::standardDirectory(LUtils::Desktop)).entryInfoList(QDir::NoDotAndDotDot | QDir::Files | QDir::Dirs, QDir::Name | QDir::IgnoreCase | QDir::DirsFirst);
  updateDesktops();
  //if(DEBUG){ qDebug() << " - Process Events (6x):" << timer->elapsed();}
  //for(int i=0; i<6; i++){ LSession::processEvents(); } //Run through this a few times so the interface systems get up and running

  //Now setup the system watcher for changes
    splash.showScreen("final");
  //qDebug() << " - Initialize file system watcher";
  if(DEBUG){ qDebug() << " - Init QFileSystemWatcher:" << timer->elapsed();}
  watcher = new QFileSystemWatcher(this);
    QString confdir = sessionsettings->fileName().section("/",0,-2);
    watcherChange(sessionsettings->fileName() );
    watcherChange( confdir+"/desktopsettings.conf" );
    watcherChange( confdir+"/favorites.list" );
    //Try to watch the localized desktop folder too
    watcherChange( LUtils::standardDirectory(LUtils::Desktop) );
    //And watch the /media directory, and /run/media/USERNAME directory
   if(QFile::exists("/media")){  watcherChange("/media"); }
   QString userMedia = QString("/run/media/%1").arg(QDir::homePath().split("/").takeLast());
   if (QFile::exists(userMedia)) { watcherChange(userMedia); }
   if(!QFile::exists("/tmp/.autofs_change")){ system("touch /tmp/.autofs_change"); }
   watcherChange("/tmp/.autofs_change");
  //connect internal signals/slots
  connect(watcher, SIGNAL(directoryChanged(QString)), this, SLOT(watcherChange(QString)) );
  connect(watcher, SIGNAL(fileChanged(QString)), this, SLOT(watcherChange(QString)) );
  if(DEBUG){ qDebug() << " - Start screensaver:" << timer->elapsed(); }
  ScreenSaver = new LScreenSaver();
  ScreenSaver->start();
  //if(DEBUG){ qDebug() << " - Process Events (4x):" << timer->elapsed();}
  //for(int i=0; i<4; i++){ LSession::processEvents(); } //Again, just a few event loops here so thing can settle before we close the splash screen
  if(DEBUG){ qDebug() << " - Launch Startup Apps:" << timer->elapsed();}
  //launchStartupApps();
  QTimer::singleShot(500, this, SLOT(launchStartupApps()) );
  //if(DEBUG){ qDebug() << " - Hide Splashscreen:" << timer->elapsed();}
  //splash.hide();
  //LSession::processEvents();
  if(DEBUG){ qDebug() << " - Close Splashscreen:" << timer->elapsed();}
  splash.close();
  //LSession::processEvents();
  if(DEBUG){ qDebug() << " - Init Finished:" << timer->elapsed(); delete timer;}
}

void LSession::CleanupSession(){
  //Close any running applications and tray utilities (Make sure to keep the UI interactive)
  LSession::processEvents();
  QDateTime time = QDateTime::currentDateTime();
  qDebug() << "Start closing down the session: " << QLocale::system().toString(time, QLocale::ShortFormat);
  //Create a temporary flag to prevent crash dialogs from opening during cleanup
  LUtils::writeFile("/tmp/.luminastopping",QStringList() << "yes", true);
  //Start the logout chimes (if necessary)
  int vol = LOS::audioVolume();
  if(vol>=0){ sessionsettings->setValue("last_session_state/audio_volume", vol); }
  bool playaudio = sessionsettings->value("PlayLogoutAudio",true).toBool();
  if( playaudio ){
      QString sfile = sessionsettings->value("audiofiles/logout", "").toString();
       if(sfile.isEmpty() || !QFile::exists(sfile)){ sfile = LOS::LuminaShare()+"Logout.ogg"; }
      playAudioFile(sfile);
  }
  //Now perform any other cleanup
  if(cleansession){
    //Ask every open window to close. A program which does not close is ended by the
    // compositor when the session stops: a Wayland client cannot kill another client.
    QList<WId> WL = windowSystem->WindowList();
    for(int i=0; i<WL.length(); i++){
      qDebug() << " - Closing window:" << windowSystem->WindowClass(WL[i]);
      windowSystem->CloseWindow(WL[i]);
      LSession::processEvents();
    }
    //Now wait a moment for things to close down before quitting
    for(int i=0; i<20; i++){ LSession::processEvents(); usleep(25000); } //1/2 second pause
  }
  //Now close down the desktop
  qDebug() << " - Closing down the desktop elements";
  for(int i=0; i<DESKTOPS.length(); i++){
    DESKTOPS[i]->prepareToClose();
    //don't actually close them yet - that will happen when the session exits
    // this will leave the wallpapers up for a few moments (preventing black screens)
  }
  //Now wait a moment for things to close down before quitting
  if(playaudio && mediaObj!=0){
    //wait a max of 5 seconds for audio to finish
    bool waitmore = true;
    for(int i=0; i<100 && waitmore; i++){
      usleep(50000); //50ms = 50000 us
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
      waitmore = (mediaObj->state()==QMediaPlayer::PlayingState);
#else
      waitmore = (mediaObj->playbackState()==QMediaPlayer::PlayingState);
#endif
      LSession::processEvents();
    }
    if(waitmore){ mediaObj->stop(); } //timed out
  }else{
    for(int i=0; i<20; i++){ LSession::processEvents(); usleep(25000); } //1/2 second pause
  }
  //Clean up the temporary flag
  if(QFile::exists("/tmp/.luminastopping")){ QFile::remove("/tmp/.luminastopping"); }
}

int LSession::VersionStringToNumber(QString version){
  version = version.section("-",0,0); //trim any extra labels off the end
  int maj, mid, min; //major/middle/minor version numbers (<Major>.<Middle>.<Minor>)
  maj = mid = min = 0;
  bool ok = true;
  maj = version.section(".",0,0).toInt(&ok);
  if(ok){ mid = version.section(".",1,1).toInt(&ok); }else{ maj = 0; }
  if(ok){ min = version.section(".",2,2).toInt(&ok); }else{ mid = 0; }
  if(!ok){ min = 0; }
  //Now assemble the number
  //NOTE: This format allows numbers to be anywhere from 0->999 without conflict
  return (maj*1000000 + mid*1000 + min);
}

void LSession::NewCommunication(QStringList list){
  if(DEBUG){ qDebug() << "New Communications:" << list; }
  for(int i=0; i<list.length(); i++){
    if(list[i]=="--check-geoms"){
      screensChanged();
    }else if(list[i]=="--show-start"){
      emit StartButtonActivated();
    }else if(list[i]=="--lock"){
      QTimer::singleShot(10, ScreenSaver, SLOT(LockScreenNow()) );
    }else if(list[i]=="--logout"){ QTimer::singleShot(1000, this, SLOT(StartLogout()));}
  }
}

void LSession::launchStartupApps(){
  //First start any system-defined startups, then do user defined
  qDebug() << "Launching startup applications";
  //NOTE: The "EnableNumlock" setting used to run the X11 program "numlockx" here. Under Wayland this is
  // the compositor option input/kb_numlock_default_state, which the settings tools need to write (WL-12).
  int tmp = LOS::ScreenBrightness();
  if(tmp>0){
    LOS::setScreenBrightness( tmp );
    qDebug() << " - - Screen Brightness:" << QString::number(tmp)+"%";
  }
  //LUtils::startDetached("nice lumina-open -autostart-apps");
  ExternalProcess::launch("lumina-open", QStringList() << "-autostart-apps", false);

  //Re-load the screen brightness and volume settings from the previous session
  // Wait until after the XDG-autostart functions, since the audio system might be started that way
  qDebug() << " - Loading previous settings";
  tmp = sessionsettings->value("last_session_state/audio_volume",50).toInt();
  if(tmp>=0){ LOS::setAudioVolume(tmp); }
  qDebug() << " - - Audio Volume:" << QString::number(tmp)+"%";

  //Now play the login music since we are finished
  if(sessionsettings->value("PlayStartupAudio",true).toBool()){
     QString sfile = sessionsettings->value("audiofiles/login", "").toString();
     if(sfile.isEmpty() || !QFile::exists(sfile)){ sfile = LOS::LuminaShare()+"Login.ogg"; }
     playAudioFile(sfile);
  }
  //qDebug() << "[DESKTOP INIT FINISHED]";
}

void LSession::StartLogout(){
  CleanupSession();
  QCoreApplication::exit(0);
}

void LSession::StartShutdown(bool skipupdates){
  CleanupSession();
  LOS::systemShutdown(skipupdates);
  QCoreApplication::exit(0);
}

void LSession::StartReboot(bool skipupdates){
  CleanupSession();
  LOS::systemRestart(skipupdates);
  QCoreApplication::exit(0);
}

void LSession::LockScreen(){
  QTimer::singleShot(10, ScreenSaver, SLOT(LockScreenNow()) );
}

void LSession::SuspendSystem(){
  //Locks the screen first, and suspends once the lock is in place
  QTimer::singleShot(10, ScreenSaver, SLOT(LockThenSuspend()) );
}

void LSession::reloadIconTheme(){
  //Wait a moment for things to settle before sending out the signal to the interfaces
  QApplication::processEvents();
  QApplication::processEvents();
  emit IconThemeChanged();
}

void LSession::watcherChange(QString changed){
  if(DEBUG){ qDebug() << "Session Watcher Change:" << changed; }
  if(changed.endsWith("sessionsettings.conf") ){
    sessionsettings->sync();
    //qDebug() << "Session Settings Changed";
    if(sessionsettings->contains("Qt5_theme_engine")){
      QString engine = sessionsettings->value("Qt5_theme_engine","").toString();
      //qDebug() << "Set Qt5 theme engine: " << engine;
      if(engine.isEmpty()){ unsetenv("QT_QPA_PLATFORMTHEME"); }
      else{ setenv("QT_QPA_PLATFORMTHEME", engine.toUtf8().data(),1); }
    }else{
      setenv("QT_QPA_PLATFORMTHEME", "lthemeengine",1); //ensure the lumina theme engine is always enabled
    }
    emit SessionConfigChanged();
  }else if(changed.endsWith("desktopsettings.conf") ){ emit DesktopConfigChanged(); }
  else if(changed == LUtils::standardDirectory(LUtils::Desktop) ){
    desktopFiles = QDir(changed).entryInfoList(QDir::NoDotAndDotDot | QDir::Files | QDir::Dirs ,QDir::Name | QDir::IgnoreCase | QDir::DirsFirst);
    if(DEBUG){ qDebug() << "New Desktop Files:" << desktopFiles.length(); }
    emit DesktopFilesChanged();
  }else if(changed.toLower() == "/media" || changed.toLower().startsWith("/run/media/") || changed == "/tmp/.autofs_change" ){
    emit MediaFilesChanged();
  }else if(changed.endsWith("favorites.list")){ emit FavoritesChanged(); }
  //Now ensure this file was not removed from the watcher
  if(!watcher->files().contains(changed) && !watcher->directories().contains(changed)){
    if(!QFile::exists(changed)){
      //Create the file really quick to ensure it can be watched
      //TODO
    }
    watcher->addPath(changed);
  }
}

void LSession::screensChanged(){
  qDebug() << "Screen Number Changed";
  if(screenTimer->isActive()){ screenTimer->stop(); }
  screenTimer->start();
}

void LSession::screenResized(int scrn){
  qDebug() << "Screen Resized:" << scrn;
  if(screenTimer->isActive()){ screenTimer->stop(); }
  screenTimer->start();
}

bool LSession::checkUserFiles(){
  //internal version conversion examples:
  //  [1.0.0 -> 1000000], [1.2.3 -> 1002003], [0.6.1 -> 6001]
  qDebug() << "Check User Files";
    //char tmp[] = "junk\0";
    //int tmpN = 0;
  //QApplication A(tmpN, (char **)&tmp);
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
  //delete A;
  return changed;
}

void LSession::updateDesktops(){
  qDebug() << " - Update Desktops";
  QList<QScreen*> screens = QGuiApplication::screens();
  int sC = screens.count();
  qDebug() << "  Screen Count:" << sC;
  qDebug() << "  DESKTOPS Length:" << DESKTOPS.length();
  if(sC<1){ return; } //stop here - no screens available temporarily (displayport/4K issue)
  screenRect = QRect(); //clear it
  QList<QScreen*>::const_iterator it;
  int i = 0;
  for(it = screens.constBegin(); it != screens.constEnd(); ++it, ++i) {
    screenRect = screenRect.united((*it)->geometry());
    qDebug() << " -- Screen["+QString::number(i)+"]:" << (*it)->geometry();
  }

  bool firstrun = (DESKTOPS.length()==0);
  QSettings dset("lumina-desktop", "desktopsettings");
  if(firstrun && sC==1){
    //Sanity check - ensure the monitor ID did not change between sessions for single-monitor setups
    QString name = QApplication::screens().at(0)->name();
    if(!dset.contains("desktop-"+name+"/screen/lastHeight")){
      //Empty Screen - find the previous one and migrate the settings over
      QStringList old = dset.allKeys().filter("desktop-").filter("/screen/lastHeight");
	QStringList lastused = dset.value("last_used_screens").toStringList();
      QString oldname;
      for(int i=0; i<old.length(); i++){
        QString tmp = old[i].section("/",0,0).section("-",1,-1); //old desktop ID
        if(lastused.contains(tmp)){
          oldname = tmp; break; //use the first screen that was last used
        }
      }
      if(!oldname.isEmpty()){ LDesktopUtils::MigrateDesktopSettings(&dset, oldname, name); }
    }
  }

  // If the screen count is changing on us
  if ( sC != QGuiApplication::screens().count() ) {
    qDebug() << "Screen Count changed while running";
    return;
  }

  //First clean up any current desktops
  QList<int> dnums; //keep track of which screens are already managed
  QList<QRect> geoms;
  for(int i=0; i<DESKTOPS.length(); i++){
    //NOTE: look the geometry up by the desktop's own screen index - DESKTOPS[i] is not screens[i]
    // (the order differs once a screen is inserted ahead of an existing one, e.g. a new primary)
    int ds = DESKTOPS[i]->Screen();
    if ( ds < 0 || ds >= sC || geoms.contains(screens.at(ds)->geometry())) {
        //qDebug() << " - Close desktop:" << i;
        qDebug() << " - Close desktop on screen:" << DESKTOPS[i]->Screen();
        DESKTOPS[i]->prepareToClose();
        DESKTOPS.takeAt(i)->deleteLater();
        i--;
      } else {
        //qDebug() << " - Show desktop:" << i;
        qDebug() << " - Show desktop on screen:" << DESKTOPS[i]->Screen();
        DESKTOPS[i]->UpdateGeometry();
        DESKTOPS[i]->show();
	dnums << ds;
	geoms << screens.at(ds)->geometry();
      }
  }

  //Now add any new desktops
  QStringList allNames;
  QList<QScreen*> scrns = QApplication::screens();
  for(int i=0; i<sC; i++){
    allNames << scrns.at(i)->name();
    if(!dnums.contains(i) && !geoms.contains(screens.at(i)->geometry()) ){
      //Start the desktop on this screen
      qDebug() << " - Start desktop on screen:" << i;
      DESKTOPS << new LDesktop(i);
      geoms << screens.at(i)->geometry();
    }
  }
  dset.setValue("last_used_screens", allNames);
  //Determine if any High-DPI screens are available and enable auto-scaling as needed
  /*for(int i=0; i<scrns.length(); i++){
    qDebug() << "Check Screen DPI:" << scrns[i]->name();
    qDebug() << " -- Physical DPI:" << scrns[i]->physicalDotsPerInchX() << "x" << scrns[i]->physicalDotsPerInchY();
    qDebug() << " -- Logical DPI:" << scrns[i]->logicalDotsPerInchX() << "x" << scrns[i]->logicalDotsPerInchY();
    if(scrns[i]->logicalDotsPerInchX() > 110 || scrns[i]->logicalDotsPerInchY()>110){ //4K is ~196, 3K is ~150
      setenv("QT_AUTO_SCREEN_SCALE_FACTOR","1",true); //Enable the automatic Qt5 DPI scaling for apps
      break;
    }else if(i==(scrns.length()-1)){
      unsetenv("QT_AUTO_SCREEN_SCALE_FACTOR");
    }
  }*/
}

//NOTE: adjustWindowGeom() was removed with the X11 code. It moved new windows out from under the panels,
// because Fluxbox ignored the reserved space. A Wayland compositor places the windows and honors the
// exclusive zone of each panel, and a client cannot move the window of another client.

QStringList LSession::desktopBackgrounds(){
  QStringList list;
  for(int i=0; i<DESKTOPS.length(); i++){
    list << DESKTOPS[i]->screenName()+"::::"+DESKTOPS[i]->currentBackground();
  }
  return list;
}

//===============
//  SYSTEM ACCESS
//===============
void LSession::LaunchApplication(QString cmd){
  //LSession::setOverrideCursor(QCursor(Qt::BusyCursor));
  ExternalProcess::launch(cmd, QStringList(), true);
  //LUtils::startDetached(cmd);
}

void LSession::LaunchApplication(QString program, QStringList args){
  //(building "prog \"path\"" strings broke on paths containing quotes: the command splitter re-parses them)
  ExternalProcess::launch(program, args, true); //(callers always pass arguments, so this never goes through startCommand())
}

QFileInfoList LSession::DesktopFiles(){
  return desktopFiles;
}

QRect LSession::screenGeom(int num){
  QList<QScreen *> screens = QGuiApplication::screens();
  if(num < 0 || num >= screens.count() ){ return QRect(); }
  QRect geom = screens.at(num)->geometry();
  return geom;
}

AppMenu* LSession::applicationMenu(){
  return appmenu;
}

SettingsMenu* LSession::settingsMenu(){
  return settingsmenu;
}

QSettings* LSession::sessionSettings(){
  return sessionsettings;
}

QSettings* LSession::DesktopPluginSettings(){
  return DPlugSettings;
}

LScreenSaver* LSession::screenSaver(){
  return ScreenSaver;
}

WId LSession::activeWindow(){
  //Check the last active window pointer first
  WId active = windowSystem->ActiveWindow();
  //qDebug() << "Check Active Window:" << active << lastActiveWin;
  if(RunningApps.contains(active)){ lastActiveWin = active; }
  else if(RunningApps.contains(lastActiveWin) && windowSystem->WindowState(lastActiveWin) >= LWindowSystem::VISIBLE){} //no change needed
  else if(RunningApps.contains(lastActiveWin) && RunningApps.length()>1){
    int start = RunningApps.indexOf(lastActiveWin);
    if(start<1){ lastActiveWin = RunningApps.last(); } //wrap around to the last item (was assigning the index, not the window ID)
    else{ lastActiveWin = RunningApps[start-1]; }
  }else{
    //Need to change the last active window - find the first one which is visible
    lastActiveWin = 0; //fallback value - nothing active
    for(int i=0; i<RunningApps.length(); i++){
      if(windowSystem->WindowState(RunningApps[i]) >= LWindowSystem::VISIBLE){
        lastActiveWin = RunningApps[i];
	break;
      }
    }
    //qDebug() << " -- New Last Active Window:" << lastActiveWin;
  }
  return lastActiveWin;
}

//Temporarily change the session locale (nothing saved between sessions)
void LSession::switchLocale(QString localeCode){
  currTranslator = LUtils::LoadTranslation(this, "lumina-desktop", localeCode, currTranslator);
  if(currTranslator!=0 || localeCode=="en_US"){
    LUtils::setLocaleEnv(localeCode); //will set everything to this locale (no custom settings)
  }
  emit LocaleChanged();
}

void LSession::systemWindow(){
  if(sysWindow==0){ sysWindow = new SystemWindow(); }
  else{ sysWindow->updateWindow(); }
  sysWindow->show();
  //LSession::processEvents();
}

//Play System Audio
void LSession::playAudioFile(QString filepath){
  if( !QFile::exists(filepath) ){ return; }
  //Setup the audio output systems for the desktop
  if(DEBUG){ qDebug() << "Play Audio File"; }
  if(mediaObj==0){   qDebug() << " - Initialize media player"; mediaObj = new QMediaPlayer(); }
  if(mediaObj !=0 ){
    if(DEBUG){ qDebug() << " - starting playback:" << filepath; }
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    mediaObj->setVolume(100);
    mediaObj->setMedia(QUrl::fromLocalFile(filepath));
#else
    if(!mediaObj->audioOutput()){
      QAudioOutput *audioOut = new QAudioOutput(mediaObj);
      audioOut->setVolume(1.0);
      mediaObj->setAudioOutput(audioOut);
    }
    mediaObj->setSource(QUrl::fromLocalFile(filepath));
#endif
    mediaObj->play();
    LSession::processEvents();
  }
  if(DEBUG){ qDebug() << " - Done with Audio File"; }
}
// =======================
//  WINDOW LIST FUNCTIONS
// =======================
void LSession::windowListChanged(){
  //The window system reports every title, state and focus change. Collect them into one update at most
  // every 20 ms (not restarted on each event, so a long burst still updates).
  if(!winListTimer->isActive()){ winListTimer->start(); }
}

void LSession::updateWindowList(){
  if(DEBUG){ qDebug() << "Window List Update"; }
  //Save the list and send out the event
  RunningApps = windowSystem->WindowList();
  emit WindowListEvent();
}

//======================
//   SYSTEM TRAY
//======================
//The X11 tray embedded the windows of other programs (XEmbed), which does not exist under Wayland.
// The tray is now a StatusNotifierItem host over D-Bus: see the statusnotifier/ directory.
StatusNotifierHost* LSession::trayHost(){
  return trayItems;
}


//=========================
//  START MENU FUNCTIONS
//=========================
bool LSession::registerStartButton(QString ID){
  if(StartButtonID.isEmpty()){ StartButtonID = ID; }
  return (StartButtonID==ID);
}

void LSession::unregisterStartButton(QString ID){
  if(StartButtonID == ID){
    StartButtonID.clear();
    emit StartButtonAvailable();
  }
}
