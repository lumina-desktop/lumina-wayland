//===========================================
//  Lumina Desktop Source Code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#include "MainWindow.h"
#include "ui_MainWindow.h"

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>

#include <DesktopSettings.h>
#include <LuminaXDG.h>
#include <LWayfireConfig.h>

//Defaults. They match the values lumina-desktop uses when nothing is set (LScreenSaver.cpp)
// and the default Lumina wayfire.ini.
static const int defaultStartMinutes = 10;
static const int defaultLockMinutes = 1;
static const int defaultDisplayMinutes = 15;
static const QString defaultAnimation = "random";
static const QString defaultLockCommand = "swaylock -f";

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), ui(new Ui::MainWindow){
    ui->setupUi(this);
    loading = false;
    loadedDisplayMinutes = 0;
    this->setWindowIcon(LXDG::findIcon("lcc-screensaver", "preferences-desktop-screensaver"));

    // A change is saved a moment after the last one, so a spin box held down writes once
    saveTimer = new QTimer(this);
    saveTimer->setSingleShot(true);
    saveTimer->setInterval(500);
    connect(saveTimer, SIGNAL(timeout()), this, SLOT(saveSettings()));

    loadAnimations();
    loadSettings();

    connect(ui->spin_start, SIGNAL(valueChanged(int)), this, SLOT(settingsChanged()));
    connect(ui->spin_lock, SIGNAL(valueChanged(int)), this, SLOT(settingsChanged()));
    connect(ui->spin_display, SIGNAL(valueChanged(int)), this, SLOT(settingsChanged()));
    connect(ui->combo_animation, SIGNAL(currentIndexChanged(int)), this, SLOT(settingsChanged()));
    connect(ui->combo_animation, SIGNAL(currentIndexChanged(int)), this, SLOT(animationChanged()));
    connect(ui->line_locker, SIGNAL(editingFinished()), this, SLOT(settingsChanged()));
    connect(ui->push_defaults, SIGNAL(clicked()), this, SLOT(resetToDefaults()));
    connect(ui->push_close, SIGNAL(clicked()), this, SLOT(close()));
}

MainWindow::~MainWindow(){
    // Do not lose a change made just before closing
    if(saveTimer->isActive()){ saveTimer->stop(); saveSettings(); }
    delete ui;
}

void MainWindow::loadAnimations(){
    ui->combo_animation->clear();
    // The item data is the value stored in the settings, the tool tip is the description
    ui->combo_animation->addItem(tr("Random"), "random");
    ui->combo_animation->setItemData(0, tr("A different animation every time, changed every two minutes"), Qt::ToolTipRole);
    ui->combo_animation->addItem(tr("None (black screen)"), "none");
    ui->combo_animation->setItemData(1, tr("The screen turns black"), Qt::ToolTipRole);
    // The installed animations: one JSON file each, in the same directories lumina-desktop searches
    QStringList dirs;
    dirs << QString(getenv("XDG_DATA_HOME")) << QString(getenv("XDG_DATA_DIRS")).split(":");
    QStringList found;
    for(const QString &base : dirs){
        QDir dir(base+"/lumina-desktop/screensavers");
        if(base.isEmpty() || !dir.exists()){ continue; }
        const QStringList files = dir.entryList(QStringList() << "*.json", QDir::Files, QDir::Name);
        for(const QString &fileName : files){
            QString id = fileName.section(".json",0,0);
            if(found.contains(id)){ continue; } //an earlier directory wins, as in lumina-desktop
            QFile file(dir.absoluteFilePath(fileName));
            if(!file.open(QIODevice::ReadOnly)){ continue; }
            QJsonObject data = QJsonDocument::fromJson(file.readAll()).object();
            if(data.isEmpty() || data.value("disabled").toBool(false)){ continue; }
            QString name = data.value("name").toObject().value("default").toString();
            if(name.isEmpty()){ name = id; }
            found << id;
            ui->combo_animation->addItem(name, id);
            ui->combo_animation->setItemData(ui->combo_animation->count()-1, data.value("description").toObject().value("default").toString(), Qt::ToolTipRole);
        }
    }
}

void MainWindow::loadSettings(){
    loading = true;
    DesktopSettings *desktop = DesktopSettings::instance();
    ui->spin_start->setValue( qMax(0, desktop->value(DesktopSettings::ScreenSaver, "timedelaymin", defaultStartMinutes).toInt()) );
    ui->spin_lock->setValue( qMax(0, desktop->value(DesktopSettings::ScreenSaver, "lockdelaymin", defaultLockMinutes).toInt()) );

    // Older settings may hold the name in another case
    QString animation = desktop->value(DesktopSettings::ScreenSaver, "default_plugin", defaultAnimation).toString();
    int index = ui->combo_animation->findData(animation, Qt::UserRole, Qt::MatchFixedString); //not case sensitive
    ui->combo_animation->setCurrentIndex( (index >= 0) ? index : 0 );

    QSettings session("lumina-desktop", "sessionsettings");
    ui->line_locker->setText( session.value("ScreenLockCommand", defaultLockCommand).toString() );

    // Wayfire holds the time in seconds; -1 (or 0) turns the power saving off
    if(QFile::exists(LWayfireConfig::filePath())){
        int seconds = LWayfireConfig::value("idle", "dpms_timeout", "-1").toInt();
        loadedDisplayMinutes = (seconds > 0) ? ((seconds + 59) / 60) : 0;
        ui->spin_display->setValue(loadedDisplayMinutes);
        if(!LWayfireConfig::value("core", "plugins").split(" ", Qt::SkipEmptyParts).contains("idle")){
            ui->spin_display->setToolTip(tr("The \"idle\" plugin is not in the plugin list of the Wayfire configuration: the displays are not switched off"));
        }
    }else{
        // Not a Lumina Wayfire session: there is nothing to write this to
        ui->spin_display->setEnabled(false);
        ui->spin_display->setToolTip(tr("Not available: the Lumina Wayfire configuration was not found"));
    }
    loading = false;
    updateEnabled();
    animationChanged();
}

void MainWindow::updateEnabled(){
    // The screen is locked a time after the screensaver starts: without a start time there is no automatic lock
    ui->spin_lock->setEnabled(ui->spin_start->value() > 0);
}

void MainWindow::animationChanged(){
    ui->label_description->setText( ui->combo_animation->currentData(Qt::ToolTipRole).toString() );
}

void MainWindow::settingsChanged(){
    if(loading){ return; }
    updateEnabled();
    saveTimer->start();
}

void MainWindow::saveSettings(){
    if(loading){ return; }
    bool ok = true;
    // Only changed values are written: every write makes the desktop restart its idle timers
    DesktopSettings *desktop = DesktopSettings::instance();
    if(desktop->value(DesktopSettings::ScreenSaver, "timedelaymin", defaultStartMinutes).toInt() != ui->spin_start->value()){
        if(!desktop->setValue(DesktopSettings::ScreenSaver, "timedelaymin", ui->spin_start->value())){ ok = false; }
    }
    if(desktop->value(DesktopSettings::ScreenSaver, "lockdelaymin", defaultLockMinutes).toInt() != ui->spin_lock->value()){
        if(!desktop->setValue(DesktopSettings::ScreenSaver, "lockdelaymin", ui->spin_lock->value())){ ok = false; }
    }
    QString animation = ui->combo_animation->currentData().toString();
    if(desktop->value(DesktopSettings::ScreenSaver, "default_plugin", defaultAnimation).toString() != animation){
        if(!desktop->setValue(DesktopSettings::ScreenSaver, "default_plugin", animation)){ ok = false; }
    }

    // An empty command means the default locker
    QString command = ui->line_locker->text().simplified();
    QSettings session("lumina-desktop", "sessionsettings");
    if(command.isEmpty() || command == defaultLockCommand){
        if(session.contains("ScreenLockCommand")){ session.remove("ScreenLockCommand"); }
        if(command.isEmpty()){ ui->line_locker->setText(defaultLockCommand); }
    }else if(session.value("ScreenLockCommand").toString() != command){
        session.setValue("ScreenLockCommand", command);
    }
    session.sync();

    // Wayfire applies this as soon as its file is written
    int displayMinutes = ui->spin_display->value();
    if(ui->spin_display->isEnabled() && displayMinutes != loadedDisplayMinutes){
        QString seconds = (displayMinutes > 0) ? QString::number(displayMinutes * 60) : "-1";
        if(LWayfireConfig::setValue("idle", "dpms_timeout", seconds)){ loadedDisplayMinutes = displayMinutes; }
        else{ ok = false; }
    }

    if(ok){ ui->statusbar->showMessage(tr("Settings saved"), 2000); }
    else{ ui->statusbar->showMessage(tr("Some settings could not be saved"), 5000); }
}

void MainWindow::resetToDefaults(){
    loading = true;
    ui->spin_start->setValue(defaultStartMinutes);
    ui->spin_lock->setValue(defaultLockMinutes);
    ui->combo_animation->setCurrentIndex( ui->combo_animation->findData(defaultAnimation) );
    ui->line_locker->setText(defaultLockCommand);
    if(ui->spin_display->isEnabled()){ ui->spin_display->setValue(defaultDisplayMinutes); }
    loading = false;
    updateEnabled();
    animationChanged();
    saveSettings();
}
