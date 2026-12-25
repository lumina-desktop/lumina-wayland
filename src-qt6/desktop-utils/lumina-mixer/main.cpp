//===========================================
//  Lumina Desktop Source Code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#include <QApplication>
#include <QTranslator>
#include <QLocale>
#include <QCommandLineParser>

#include <LuminaThemes.h>
#include <LuminaSingleApplication.h>

#include "MainWindow.h"

int main(int argc, char ** argv)
{
    LTHEME::LoadCustomEnvSettings();
    LSingleApplication a(argc, argv, "lumina-mixer");
    if( !a.isPrimaryProcess() ){ return 0; } //Inputs forwarded on to the primary already

    QCommandLineParser parser;
    parser.setApplicationDescription("Lumina audio mixer");
    parser.addHelpOption();
    parser.addVersionOption();
    parser.process(a);

    //Load the translator
    QTranslator translator;
    QString locale = QLocale::system().name();
    QString dir = QCoreApplication::applicationDirPath() + "/../share/lumina-desktop/i18n/";
    if(locale != "C"){
        if(translator.load("lumina-mixer_" + locale, dir) || translator.load("lumina-mixer_" + locale.section("_",0,0), dir)){
            a.installTranslator(&translator);
        }
    }

    MainWindow w;
    w.show();
    //A second launch is forwarded here (and exits): bring this window up instead of doing nothing
    QObject::connect(&a, &LSingleApplication::InputsAvailable, &w, [&w](QStringList){ w.showNormal(); w.raise(); w.activateWindow(); });

    return a.exec();
}
