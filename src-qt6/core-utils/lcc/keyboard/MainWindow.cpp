//===========================================
//  Lumina Desktop Source Code
//  Copyright (c) 2024, jt(q5sys)
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#include "MainWindow.h"
#include "ui_MainWindow.h"

//==========
//    PUBLIC
//==========
MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), ui(new Ui::MainWindow){
    ui->setupUi(this);
    loading = false;
    
    setupUI();
    updateIcons();
    LoadSettings();
}

MainWindow::~MainWindow(){
    delete ui;
}

//================
//    PUBLIC SLOTS
//================
void MainWindow::SaveSettings(){
    //Shortcuts are options in the Lumina Wayfire configuration. Wayfire applies a change as soon as the file is written.
    bool ok = true;
    if(ui->radio_simple->isChecked()){
        //Basic Editor: write the shortcuts which were changed
        for(int i=0; i<ui->tree_shortcut->topLevelItemCount(); i++){
            QTreeWidgetItem *it = ui->tree_shortcut->topLevelItem(i);
            QString binding = it->whatsThis(1); //Wayfire notation
            if(binding == it->data(1, Qt::UserRole).toString()){ continue; } //not changed
            int index = it->data(0, Qt::UserRole).toInt();
            if(index < 0 || index >= shortcutList.length()){ continue; }
            if(LWayfireKeys::setBinding(shortcutList[index], binding)){ it->setData(1, Qt::UserRole, binding); }
            else{ ok = false; }
        }
    }else{
        //advanced editor: the whole file
        ok = overwriteFile(LWayfireConfig::filePath(), ui->text_file->toPlainText().split("\n"));
    }
    if(!ok){
        qDebug() << "Warning: Could not save the keyboard shortcuts to" << LWayfireConfig::filePath();
        ui->statusbar->showMessage(tr("Error: Could not save keyboard shortcuts"), 3000);
    } else {
        ui->statusbar->showMessage(tr("Keyboard shortcuts saved successfully"), 3000);
    }
}

void MainWindow::LoadSettings(){
    loading = true;
    if(ui->radio_simple->isChecked()){
        ui->stackedWidget->setCurrentWidget(ui->page_simple); //ensure the proper page is visible
        //One line for each shortcut Lumina knows about (the list is shared with the other settings tools)
        ui->tree_shortcut->clear();
        shortcutList = LWayfireKeys::shortcuts();
        for(int i=0; i<shortcutList.length(); i++){
            QString binding = LWayfireKeys::binding(shortcutList[i]); //Wayfire notation
            QTreeWidgetItem *it = new QTreeWidgetItem();
            it->setText(0, shortcutList[i].label);
            it->setData(0, Qt::UserRole, i); //which shortcut this line is
            it->setText(1, LWayfireKeys::displayText(binding));
            it->setWhatsThis(1, binding);
            it->setData(1, Qt::UserRole, binding); //the saved binding, to see what changed
            ui->tree_shortcut->addTopLevelItem(it);
        }
    }else{
        //Advanced Editor: the whole Wayfire configuration file
        ui->stackedWidget->setCurrentWidget(ui->page_advanced);
        ui->text_file->setPlainText( readFile(LWayfireConfig::filePath()).join("\n") );
    }
    QApplication::processEvents();
    loading = false;
}

void MainWindow::updateIcons(){
    ui->tool_shortcut_set->setIcon( LXDG::findIcon("input-keyboard","") );
    ui->tool_shortcut_clear->setIcon( LXDG::findIcon("edit-clear","") );
}

//=================
//   PRIVATE
//=================
QString MainWindow::wayfireSyntaxHelp(){
    return tr("This is the Wayfire configuration of the Lumina session.\n"
              "A key binding is written as modifiers followed by a key name:\n"
              "  <alt> KEY_F4        <ctrl> <alt> KEY_T        <super> KEY_L\n"
              "Modifiers: <ctrl> <alt> <shift> <super>\n"
              "Key names: KEY_A to KEY_Z, KEY_0 to KEY_9, KEY_F1 to KEY_F12, KEY_ENTER, KEY_ESC, KEY_TAB, KEY_SPACE,\n"
              "  KEY_LEFT, KEY_RIGHT, KEY_UP, KEY_DOWN, KEY_VOLUMEUP, KEY_VOLUMEDOWN and others\n"
              "No binding: disabled\n"
              "A shortcut which runs a program is a pair of lines in the [command] section:\n"
              "  binding_name = <super> KEY_E\n"
              "  command_name = lumina-fm");
}

//Read/overwrite a text file
QStringList MainWindow::readFile(QString path){
    QStringList out;
    QFile file(path);
    if(file.open(QIODevice::ReadOnly | QIODevice::Text)){
        QTextStream txt(&file);
        while(!txt.atEnd()){
            out << txt.readLine();
        }
        file.close();
    }
    return out;
}

bool MainWindow::overwriteFile(QString path, QStringList contents){
    QFile file(path);
    if(file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)){
        QTextStream txt(&file);
        for(int i=0; i<contents.length(); i++){
            txt << contents[i]+"\n";
        }
        file.close();
        return true;
    }
    return false;
}

void MainWindow::setupUI(){
    // Connect signals and slots
    connect(ui->tool_shortcut_clear, SIGNAL(clicked()), this, SLOT(clearKeyBinding()) );
    connect(ui->tool_shortcut_set, SIGNAL(clicked()), this, SLOT(applyKeyBinding()) );
    connect(ui->tree_shortcut, SIGNAL(itemSelectionChanged()), this, SLOT(updateKeyConfig()) );
    connect(ui->text_file, SIGNAL(textChanged()), this, SLOT(settingChanged()) );
    connect(ui->radio_simple, SIGNAL(toggled(bool)), this, SLOT(switchEditor()) );
    connect(ui->group_keys, SIGNAL(toggled(bool)), this, SLOT(togglesyntaxgroup()) );
    
    // Connect menu actions
    connect(ui->actionSave, SIGNAL(triggered()), this, SLOT(SaveSettings()) );
    connect(ui->actionQuit, SIGNAL(triggered()), this, SLOT(close()) );
    connect(ui->actionAbout, SIGNAL(triggered()), this, SLOT(showAbout()) );
    
    // The syntax help of the advanced editor (the form still holds the Fluxbox text)
    ui->plainTextEdit->setPlainText(wayfireSyntaxHelp());

    // Set initial state
    ui->radio_simple->setChecked(true);
    ui->radio_advanced->setChecked(false);
    ui->group_shortcut_modify->setEnabled(false);
}

//=================
//    PRIVATE SLOTS
//=================
void MainWindow::clearKeyBinding(){
    if(ui->tree_shortcut->currentItem()==0){ return; }
    ui->tree_shortcut->currentItem()->setText(1,"");
    ui->tree_shortcut->currentItem()->setWhatsThis(1,"");
    settingChanged();
}

void MainWindow::applyKeyBinding(){
    QKeySequence seq = ui->keyEdit_shortcut->keySequence();
    //Nothing selected (e.g. after the tree was reloaded/cleared, or Return pressed in the key editor): nothing to apply
    if(ui->tree_shortcut->currentItem()==nullptr){ ui->keyEdit_shortcut->clear(); return; }
    if(seq.isEmpty()){ return; } //nothing typed (use the clear button to remove a shortcut)
    QString binding = LWayfireKeys::bindingFromSequence(seq); //Wayfire notation
    if(binding.isEmpty()){
        ui->statusbar->showMessage(tr("This key cannot be used for a shortcut: %1").arg(seq.toString(QKeySequence::NativeText)), 5000);
        ui->keyEdit_shortcut->clear();
        return;
    }
    QTreeWidgetItem *it = ui->tree_shortcut->currentItem();
    it->setText(1, LWayfireKeys::displayText(binding));
    it->setWhatsThis(1, binding);
    ui->keyEdit_shortcut->clear();
    settingChanged();
}

void MainWindow::updateKeyConfig(){
    ui->group_shortcut_modify->setEnabled(ui->tree_shortcut->currentItem()!=0);
    ui->keyEdit_shortcut->clear();
}

void MainWindow::switchEditor(){
    LoadSettings();
}

void MainWindow::togglesyntaxgroup(){
    ui->plainTextEdit->setVisible(ui->group_keys->isChecked());
}

void MainWindow::settingChanged(){
    if(!loading){ 
        // Enable save action when changes are made
        ui->actionSave->setEnabled(true);
    }
}

void MainWindow::showAbout(){
    QMessageBox::about(this, tr("About LCC Keyboard"),
        tr("<h3>LCC Keyboard Shortcuts</h3>"
           "<p>Configure keyboard shortcuts for the Lumina Desktop Environment.</p>"
           "<p>Copyright (c) 2024, jt(q5sys)<br>"
           "Available under the 3-clause BSD license</p>"
           "<p>Part of the Lumina Control Center (LCC) suite.</p>"));
}
