#ifndef LTHEMEENGINE_H
#define LTHEMEENGINE_H

#define LTHEMEENGINE_VERSION_MAJOR 0
#define LTHEMEENGINE_VERSION_MINOR 33

#define LTHEMEENGINE_TOSTRING(s) #s
#define LTHEMEENGINE_STRINGIFY(s)         LTHEMEENGINE_TOSTRING(s)

#define LTHEMEENGINE_VERSION_INT (LTHEMEENGINE_VERSION_MAJOR<<8 | LTHEMEENGINE_VERSION_MINOR)
#define LTHEMEENGINE_VERSION_STR LTHEMEENGINE_STRINGIFY(LTHEMEENGINE_VERSION_MAJOR.LTHEMEENGINE_VERSION_MINOR)

#include <QString>
#include <QStringList>

class lthemeengine
{
public:
    static QStringList readFile(QString path);
    static QString configPath();
    static QString configFile();
    static QStringList iconPaths();
    //The icon theme used when none is configured (same name as LXDG::defaultIconTheme() in libLumina)
    static QString defaultIconTheme();
    //The given icon theme when it is installed, else the default icon theme.
    // (A configured theme can disappear: Lumina no longer installs the material-design themes.)
    static QString installedIconTheme(QString name);
    static QString userStyleSheetPath();
    static QStringList sharedStyleSheetPath();
    static QString userDesktopStyleSheetPath();
    static QStringList sharedDesktopStyleSheetPath();
    static QString userColorSchemePath();
    static QStringList sharedColorSchemePath();
    static QString systemLanguageID();
    //Base dirs searched for shared lthemeengine data, in priority order: $XDG_CONFIG_HOME, $XDG_CONFIG_DIRS,
    // $XDG_DATA_DIRS (each with the XDG spec default when unset), then the install data dir
    static QStringList searchBaseDirs();
    //Cursor Theme Management
    static QStringList availableSystemCursors();
    static QString currentCursor();
    static bool setCursorTheme(QString);


private:
    lthemeengine() {}
};

#endif // LTHEMEENGINE_H
