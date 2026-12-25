//===========================================
//  Lumina Desktop Source Code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
//  Settings for what happens when the session is idle:
//  - screensaver start time and animation   desktop settings (screensaver.conf)
//  - time until the screen is locked        desktop settings (screensaver.conf)
//  - screen locker command                  session settings (ScreenLockCommand)
//  - time until the displays switch off     Lumina Wayfire configuration (idle/dpms_timeout)
//  A change is saved shortly after it is made. The running desktop and the
//  compositor watch their files and apply it without a new login.
//===========================================
#ifndef _LUMINA_CONFIG_SCREENSAVER_H
#define _LUMINA_CONFIG_SCREENSAVER_H

#include <QMainWindow>
#include <QString>
#include <QTimer>

namespace Ui{
    class MainWindow;
};

class MainWindow : public QMainWindow{
    Q_OBJECT
public:
    MainWindow(QWidget *parent = 0);
    ~MainWindow();

private slots:
    void saveSettings();
    void settingsChanged(); //a control was changed: save soon
    void animationChanged(); //show the description of the chosen animation
    void resetToDefaults();

private:
    Ui::MainWindow *ui;
    QTimer *saveTimer;
    bool loading; //the controls are being filled: do not save
    int loadedDisplayMinutes; //display switch-off time as it was read, to write it only when changed

    void loadAnimations(); //fill the list of animations
    void loadSettings();
    void updateEnabled(); //the lock time has no meaning while the screensaver is off
};

#endif
