#include <QTranslator>
#include <QApplication>
#include <QDebug>
#include <QFile>

#include "MainUI.h"
#include <LuminaOS.h>
#include <LuminaThemes.h>
#include <LUtils.h>
#include <LuminaSingleApplication.h>

int main(int argc, char ** argv)
{
    LTHEME::LoadCustomEnvSettings();
    //Make sure Qt5 auto-scaling is disabled for this application (need exact pixel measurements)
    unsetenv("QT_AUTO_SCREEN_SCALE_FACTOR");
    //The area selection covers a whole screen with a layer surface, which needs the Lumina
    // shell-integration plugin. Normal windows still go through xdg-shell, and when the
    // plugin is not installed Qt uses xdg-shell alone (the second name in the list).
    bool shellSet = qEnvironmentVariableIsEmpty("QT_WAYLAND_SHELL_INTEGRATION");
    if(shellSet){ setenv("QT_WAYLAND_SHELL_INTEGRATION", "lumina-layer-shell;xdg-shell", 1); }
    LSingleApplication a(argc, argv, "l-screenshot");
    if(shellSet){ unsetenv("QT_WAYLAND_SHELL_INTEGRATION"); } //for this process only, not for programs started from it
    if(!a.isPrimaryProcess()){ return 0; }
    //LuminaThemeEngine theme(&a);
    a.setApplicationName("Take Screenshot");

    MainUI w;
    //QObject::connect(&theme,SIGNAL(updateIcons()), &w, SLOT(setupIcons()) );
    w.show();

    return a.exec();
}
