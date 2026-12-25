//===========================================
//  Lumina Desktop Source Code
//  Copyright (c) 2024, jt(q5sys)
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details 
//===========================================
#include "MainWindow.h"
#include "ui_MainWindow.h"

#include <LuminaXDG.h>
#include <LuminaOS.h>
#include <LWayfireConfig.h>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    loading = false;
    
    // Set window properties
    this->setWindowTitle(tr("Window Manager Settings"));
    this->setWindowIcon(LXDG::findIcon("preferences-system-windows", ""));
    
    // Setup UI
    setupMenus();
    setupConnections();
    
    // Load current settings
    loadSettings();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::setupMenus()
{
    // File menu
    QMenu *fileMenu = ui->menubar->addMenu(tr("&File"));
    
    QAction *saveAction = fileMenu->addAction(tr("&Save Settings"));
    saveAction->setShortcut(QKeySequence::Save);
    saveAction->setIcon(LXDG::findIcon("document-save", ""));
    connect(saveAction, &QAction::triggered, this, &MainWindow::saveSettings);
    
    fileMenu->addSeparator();
    
    QAction *quitAction = fileMenu->addAction(tr("&Quit"));
    quitAction->setShortcut(QKeySequence::Quit);
    quitAction->setIcon(LXDG::findIcon("application-exit", ""));
    connect(quitAction, &QAction::triggered, this, &QWidget::close);
    
    // Help menu
    QMenu *helpMenu = ui->menubar->addMenu(tr("&Help"));
    
    QAction *aboutAction = helpMenu->addAction(tr("&About"));
    aboutAction->setIcon(LXDG::findIcon("help-about", ""));
    connect(aboutAction, &QAction::triggered, this, &MainWindow::showAbout);
}

void MainWindow::setupConnections()
{
    // Connect UI signals to slots
    connect(ui->combo_session_wfocus, QOverload<int>::of(&QComboBox::currentIndexChanged), 
            this, &MainWindow::settingChanged);
    connect(ui->combo_session_wloc, QOverload<int>::of(&QComboBox::currentIndexChanged), 
            this, &MainWindow::settingChanged);
    connect(ui->combo_session_wtheme, QOverload<int>::of(&QComboBox::currentIndexChanged), 
            this, &MainWindow::sessionThemeChanged);
    connect(ui->spin_session_wkspaces, QOverload<int>::of(&QSpinBox::valueChanged), 
            this, &MainWindow::settingChanged);
    connect(ui->text_file, &QPlainTextEdit::textChanged, 
            this, &MainWindow::settingChanged);
    connect(ui->radio_simple, &QRadioButton::toggled, 
            this, &MainWindow::switchEditor);
}

void MainWindow::loadSettings()
{
    loading = true;
    
    if(ui->radio_simple->isChecked()) {
        ui->stackedWidget->setCurrentWidget(ui->page_simple);
        
        // The window manager is the Wayfire compositor. These settings are options in the Lumina
        // Wayfire configuration, and Wayfire applies them as soon as the file is written.

        // Focus policy: Wayfire itself only has click to focus
        ui->combo_session_wfocus->clear();
        ui->combo_session_wfocus->addItem(tr("Click To Focus"), "click");
        ui->combo_session_wfocus->setEnabled(false);
        ui->combo_session_wfocus->setToolTip(tr("The compositor only offers click to focus."));

        // Window placement: the modes of Wayfire's "place" plugin
        ui->combo_session_wloc->clear();
        ui->combo_session_wloc->addItem(tr("Center of the Screen"), "center");
        ui->combo_session_wloc->addItem(tr("Cascade"), "cascade");
        ui->combo_session_wloc->addItem(tr("Underneath Mouse"), "pointer");
        ui->combo_session_wloc->addItem(tr("Maximized"), "maximize");
        ui->combo_session_wloc->addItem(tr("Random"), "random");

        // Window themes: the list used to hold Fluxbox styles. Window frames are now drawn by Wayfire's
        // decoration plugin. Choosing a frame style here waits for the Lumina window styles
        // (LUMINA_DESIGN_LANGUAGE_SPEC.md, section 9).
        ui->combo_session_wtheme->clear();
        ui->combo_session_wtheme->setEnabled(false);
        ui->combo_session_wtheme->setToolTip(tr("Window frames are drawn by the compositor. No themes can be chosen yet."));
        ui->label_session_wpreview->setText(tr("No Preview Available"));

        // Window placement
        int index = ui->combo_session_wloc->findData( LWayfireConfig::value("place", "mode", "center") );
        if(index < 0) index = 0;
        ui->combo_session_wloc->setCurrentIndex(index);

        // Number of workspaces: Wayfire has a grid of workspaces (columns x rows)
        int columns = qMax(1, LWayfireConfig::value("core", "vwidth", "1").toInt());
        int rows = qMax(1, LWayfireConfig::value("core", "vheight", "1").toInt());
        ui->spin_session_wkspaces->setValue(columns * rows);

    } else {
        // Advanced editor: the whole Wayfire configuration file
        ui->stackedWidget->setCurrentWidget(ui->page_advanced);
        ui->text_file->setPlainText(readFile(LWayfireConfig::filePath()).join("\n"));
    }
    
    QApplication::processEvents();
    loading = false;
}

void MainWindow::saveSettings()
{
    bool ok = true;

    if(ui->radio_simple->isChecked()) {
        // Window placement
        QString mode = ui->combo_session_wloc->itemData(ui->combo_session_wloc->currentIndex()).toString();
        if(!LWayfireConfig::setValue("place", "mode", mode)) ok = false;

        // Number of workspaces. Written as one row of that many columns, unless the grid
        // in the file already has that many workspaces (a grid set by hand is then kept).
        int columns = qMax(1, LWayfireConfig::value("core", "vwidth", "1").toInt());
        int rows = qMax(1, LWayfireConfig::value("core", "vheight", "1").toInt());
        int wanted = ui->spin_session_wkspaces->value();
        if(wanted != (columns * rows)) {
            if(!LWayfireConfig::setValue("core", "vwidth", QString::number(wanted))) ok = false;
            if(!LWayfireConfig::setValue("core", "vheight", "1")) ok = false;
        }

    } else {
        // Advanced editor: the whole file
        ok = overwriteFile(LWayfireConfig::filePath(), ui->text_file->toPlainText().split("\n"));
    }

    if(ok) {
        showStatusMessage(tr("Settings saved successfully"));
    } else {
        showStatusMessage(tr("Error: Could not save the compositor configuration"));
        qDebug() << "Warning: Could not save" << LWayfireConfig::filePath();
    }
}


void MainWindow::showAbout()
{
    QMessageBox::about(this, tr("About Window Manager Settings"),
        tr("<h3>Window Manager Settings</h3>"
           "<p>Configure window manager behavior, themes, and workspace settings.</p>"
           "<p>Part of the Lumina Control Center (LCC) suite.</p>"
           "<p><b>Version:</b> 1.0<br>"
           "<b>Copyright:</b> 2024, jt(q5sys)<br>"
           "<b>License:</b> 3-clause BSD</p>"));
}

void MainWindow::settingChanged()
{
    if(!loading) {
        // Settings have been modified
        showStatusMessage(tr("Settings modified - remember to save"));
    }
}

void MainWindow::sessionThemeChanged()
{
    // No window themes can be chosen yet (see loadSettings)
    ui->label_session_wpreview->setText(tr("No Preview Available"));
    settingChanged();
}

void MainWindow::switchEditor()
{
    loadSettings();
}

void MainWindow::updateIcons()
{
    // Update icons when theme changes
    this->setWindowIcon(LXDG::findIcon("preferences-system-windows", ""));
}

void MainWindow::showStatusMessage(const QString &message, int timeout)
{
    ui->statusbar->showMessage(message, timeout);
}

// File operations
QStringList MainWindow::readFile(QString path)
{
    QStringList out;
    QFile file(path);
    if(file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream txt(&file);
        while(!txt.atEnd()) {
            out << txt.readLine();
        }
        file.close();
    }
    return out;
}

bool MainWindow::overwriteFile(QString path, QStringList contents)
{
    QFile file(path);
    if(file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        QTextStream txt(&file);
        for(int i = 0; i < contents.length(); i++) {
            txt << contents[i] + "\n";
        }
        file.close();
        return true;
    }
    return false;
}
