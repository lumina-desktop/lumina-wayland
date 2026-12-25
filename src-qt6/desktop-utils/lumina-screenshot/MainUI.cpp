//===========================================
//  Lumina-DE source code
//  Copyright (c) 2014-2015, Ken Moore
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#include "MainUI.h"
#include "ui_MainUI.h"

#include <QMessageBox>
#include <QClipboard>
#include <QtGlobal>

MainUI::MainUI()
  : QMainWindow(), ui(new Ui::MainUI),
    mousegrabbed(false),
    picSaved(false),
    closeOnSave(false)
{
  ui->setupUi(this); //load the designer file
  screenCapture = new ScreenCapture();
  IMG = new ImageEditor(this);
  ui->scrollArea->setWidget(IMG);
  areaOverlay = 0;
  ui->label_zoom_percent->setMinimumWidth( ui->label_zoom_percent->fontMetrics().horizontalAdvance("200%") );
  setupIcons();
  ui->spin_monitor->setMaximum(QGuiApplication::screens().count());
  if(ui->spin_monitor->maximum()<2){
    ui->spin_monitor->setEnabled(false);
    ui->radio_monitor->setEnabled(false);
  }
  scaleTimer = new QTimer(this);
    scaleTimer->setSingleShot(true);
    scaleTimer->setInterval(200); //~1/5 second
  tabbar = new QTabBar(this);
    tabbar->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
  ui->tabLayout->insertWidget(0,tabbar, Qt::AlignLeft | Qt::AlignBottom);
    tabbar->addTab(LXDG::findIcon("view-preview",""), tr("View"));
    tabbar->addTab(LXDG::findIcon("preferences-other",""), tr("Settings"));
  ui->stackedWidget->setCurrentWidget(ui->page_current);
  //Add a spacer in the Toolbar
  QWidget *spacer = new QWidget(this);
    spacer->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Preferred);
  ui->toolBar->insertWidget(ui->actionClose, spacer);
  //Setup the connections
  //connect(ui->tool_save, SIGNAL(clicked()), this, SLOT(saveScreenshot()) );
  connect(ui->actionSave_As, SIGNAL(triggered()), this, SLOT(saveScreenshot()) );
  connect(ui->tool_quicksave, SIGNAL(clicked()), this, SLOT(quicksave()) );
  connect(ui->actionQuick_Save, SIGNAL(triggered()), this, SLOT(quicksave()) );
  connect(ui->actionClose, SIGNAL(triggered()), this, SLOT(closeApplication()) );
  //connect(ui->push_snap, SIGNAL(clicked()), this, SLOT(startScreenshot()) );
  connect(ui->actionTake_Screenshot, SIGNAL(triggered()), this, SLOT(startScreenshot()) );
  connect(ui->tool_crop, SIGNAL(clicked()), IMG, SLOT(cropImage()) );
  connect(ui->tool_copy_to_clipboard, SIGNAL(clicked()), this, SLOT(copyToClipboard()) );
  connect(IMG, SIGNAL(selectionChanged(bool)), this, SLOT(imgselchanged(bool)) );
  connect(IMG, SIGNAL(scaleFactorChanged(int)), this, SLOT(imgScalingChanged(int)) );
  connect(ui->slider_zoom, SIGNAL(valueChanged(int)),  this, SLOT(sliderChanged()) );
  connect(scaleTimer, SIGNAL(timeout()), this, SLOT(imgScalingChanged()) );
  connect(tabbar, SIGNAL(currentChanged(int)), this, SLOT(tabChanged(int)) );
  connect(ui->check_show_popups, SIGNAL(toggled(bool)), this, SLOT(showPopupsChanged(bool)) );
  settings = LUtils::openSettings("lumina-desktop", "lumina-screenshot",this);
  ppath = settings->value("previous-path", QDir::homePath()).toString();
  //UNDER WAYLAND a program cannot see where other windows are, and cannot follow the pointer outside of
  // its own window. Two of the X11 targets depended on that:
  // - "window": clicking on another window to pick it. The compositor would have to offer capture of a
  //   single window (the toplevel capture source), which Wayfire 0.11 does not. Switched off.
  // - "area": dragging a rectangle over the whole screen. Done in another way: the screens are captured
  //   whole, the still picture is shown over each screen, and the user drags the area on it (AreaSelector).
  ui->radio_window->setEnabled(false);
  ui->radio_window->setToolTip(tr("Not available under Wayland."));
  ui->check_frame->setEnabled(false);
  ui->radio_area->setToolTip(tr("The screen is shown as a still picture. Drag with the mouse to select the area."));
  ui->radio_all->setChecked(true);
  ui->spin_delay->setValue(settings->value("screenshot-delay", 0).toInt());
  ui->check_show_popups->setChecked( settings->value("showPopupWarnings",true).toBool() );

  ui->tool_resize->setVisible(false); //not implemented yet
  this->show();
  IMG->setDefaultSize(ui->scrollArea->maximumViewportSize());
  IMG->LoadImage( screenCapture->captureAll() ); //initial screenshot
  if(!screenCapture->errorText.isEmpty()){ showSBMessage(tr("Could not take a screenshot: %1").arg(screenCapture->errorText), 10); }
  lastScreenShot = QDateTime::currentDateTime();

  // Shortcuts
  quitShortcut = new QShortcut(QKeySequence(int(Qt::CTRL) | int(Qt::Key_Q)), this);
  connect(quitShortcut, SIGNAL(activated()), this, SLOT(quitShortcut_activated()) );
  openShortcut = new QShortcut(QKeySequence(int(Qt::CTRL) | int(Qt::Key_O)), this);
  connect(openShortcut, SIGNAL(activated()), this, SLOT(quicksave()) );

  //ui->label_screenshot->setPixmap( cpic.scaled(ui->label_screenshot->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation) );
}

MainUI::~MainUI(){
  if(areaOverlay!=0){ areaOverlay->deleteLater(); }
}

void MainUI::setupIcons(){
  //Setup the icons
  ui->tool_quicksave->setIcon( LXDG::findIcon("document-edit","") );
  ui->actionSave_As->setIcon( LXDG::findIcon("document-save-as","") );
  ui->actionQuick_Save->setIcon( LXDG::findIcon("document-save","") );
  ui->actionClose->setIcon( LXDG::findIcon("application-exit","") );
  ui->tool_copy_to_clipboard->setIcon( LXDG::findIcon("insert-image","") );
  ui->actionTake_Screenshot->setIcon( LXDG::findIcon("camera-web","") );
  ui->tool_crop->setIcon( LXDG::findIcon("transform-crop","") );
  ui->tool_resize->setIcon( LXDG::findIcon("transform-scale","") );
  this->setWindowIcon( LXDG::findIcon("camera-web","") );
}

void MainUI::showSaveError(QString path){
  QMessageBox::warning(this, tr("Could not save screenshot"), tr("The screenshot could not be saved. Please check directory permissions or pick a different directory")+"\n\n"+path);
}

QRect MainUI::pointsToRect(QPoint pt1, QPoint pt2){
  QRect rec;
  if(pt1.x() < pt2.x()){ rec.setLeft(pt1.x()); rec.setRight(pt2.x()); }
  else{ rec.setLeft(pt2.x()); rec.setRight(pt1.x()); }
  if(pt1.y() < pt2.y()){ rec.setTop(pt1.y()); rec.setBottom(pt2.y()); }
  else{ rec.setTop(pt2.y()); rec.setBottom(pt1.y()); }
  return rec;
}

void MainUI::showSBMessage(QString msg, int secs){
  //Show statusbar message (for designated time)
  ui->statusBar->showMessage("----> "+msg, secs*1000);
}

//==============
//  PRIVATE SLOTS
//==============
void MainUI::saveScreenshot(){
  if(mousegrabbed){ return; }
  QString filepath = QFileDialog::getSaveFileName(this, tr("Save Screenshot"), ppath+"/"+QString( "Screenshot-%1.png" ).arg( lastScreenShot.toString("yyyy-MM-dd-hh-mm-ss")), tr("PNG Files (*.png);;AllFiles (*)") );
  if(filepath.isEmpty()){
    closeOnSave = false;
    return;
  }
  if(!filepath.endsWith(".png")){ filepath.append(".png"); }
  if( !IMG->image().save(filepath, "png") ){
    closeOnSave = false;
    showSaveError(filepath);
  }else{
    picSaved = true;
    ppath = filepath.section("/",0,-2); //just the directory
    settings->setValue("previous-path", ppath);
    if (closeOnSave) {
      // We came here from close, now we need to close *after* handling
      // the current screen event.
      QTimer::singleShot(0, this, SLOT(close()));
    }
  }
}

void MainUI::quicksave(){
  if(mousegrabbed){ return; }
    QString savedir = QDir::homePath()+"/";
    if(QFile::exists(savedir + "Pictures/")){ savedir.append("Pictures/"); }
    else if(QFile::exists(savedir + "Images/")){ savedir.append("Images/"); }

    QString path = savedir + QString( "Screenshot-%1.png" ).arg( lastScreenShot.toString("yyyy-MM-dd-hh-mm-ss") );
    if(IMG->image().save(path, "png") ){
      picSaved = true;
      QProcess::startDetached("lumina-open", QStringList() << "-select" << path); //argument list - the quoted command string broke on names containing a quote
    }else{
      showSaveError(path);
    }

}
void MainUI::copyToClipboard(){
  //qDebug() << "Copy Image to clipboard";
  QClipboard *clipboard = QApplication::clipboard();
  clipboard->setImage(IMG->image());
  showSBMessage(tr("Image copied to clipboard"), 10);
  //qDebug() << " - Success:" << !clipboard->image().isNull();
}

void MainUI::startScreenshot(){
  if(mousegrabbed){ return; }
  lastgeom = this->geometry();
  if( !getWindow() ){ return; }
  this->hide();
  //300 ms for the compositor to take this window off the screen before the picture is made
  QTimer::singleShot(300+ui->spin_delay->value()*1000, this, SLOT(getPixmap()));
}

void MainUI::imgselchanged(bool hassel){
  ui->tool_crop->setEnabled(hassel);
  ui->tool_resize->setEnabled(hassel);
}

void MainUI::imgScalingChanged(int percent){
  //qDebug() << "Scale Changed:" << percent;
  if(percent<0){
    //Changed by user interaction
    IMG->setScaling(ui->slider_zoom->value());
  }else{
    ui->slider_zoom->setValue(percent);
  }
  ui->label_zoom_percent->setText( QString::number(ui->slider_zoom->value())+"%");
}

void MainUI::sliderChanged(){
  ui->label_zoom_percent->setText( QString::number(ui->slider_zoom->value())+"%");
  scaleTimer->start();
}

void MainUI::tabChanged(int tab){
  if(tab==0){ ui->stackedWidget->setCurrentWidget(ui->page_current); }
  else{ ui->stackedWidget->setCurrentWidget(ui->page_settings); }
  ui->frame_modify->setVisible(tab==0);
}

void MainUI::showPopupsChanged(bool show){
  settings->setValue("showPopupWarnings", show);
}

bool MainUI::getWindow(){
  snapArea = QRect();
  //Save all the current settings for later
  settings->setValue("screenshot-delay", ui->spin_delay->value());
  if(!ui->radio_monitor->isChecked()){ settings->setValue("screenshot-target", "desktop"); }
  //Nothing is picked with the mouse before the picture is made (see the constructor); an area is picked afterwards
  return true;
}

void MainUI::showAfterCapture(){
  this->showNormal();
  this->setGeometry(lastgeom);
  lastScreenShot = QDateTime::currentDateTime();
}

void MainUI::closeAreaSelectors(){
  for(int i=0; i<areaSelectors.length(); i++){
    areaSelectors[i]->close();
    areaSelectors[i]->deleteLater();
  }
  areaSelectors.clear();
}

void MainUI::areaSelected(QImage area){
  closeAreaSelectors();
  showAfterCapture();
  picSaved = false;
  IMG->LoadImage(area);
  tabbar->setCurrentIndex(0);
}

void MainUI::areaCancelled(){
  //The picture shown before stays as it is
  closeAreaSelectors();
  showAfterCapture();
}

void MainUI::getPixmap(){
  //The compositor makes the picture (see ScreenCapture). This window was hidden before the delay started.
  QImage picture;
  const QList<QScreen*> screens = QGuiApplication::screens();
  if(ui->radio_area->isChecked()){
    //An area: every screen is captured and shown as a still picture for the user to drag the area on.
    // This window comes back when an area is chosen or the choice is cancelled.
    for(int i=0; i<screens.length(); i++){
      QImage screenPicture = screenCapture->capture(screens.at(i));
      if(screenPicture.isNull()){ continue; }
      AreaSelector *selector = new AreaSelector(screens.at(i), screenPicture);
      connect(selector, SIGNAL(selected(QImage)), this, SLOT(areaSelected(QImage)) );
      connect(selector, SIGNAL(cancelled()), this, SLOT(areaCancelled()) );
      areaSelectors << selector;
    }
    if(areaSelectors.isEmpty()){
      showAfterCapture();
      showSBMessage(tr("Could not take a screenshot: %1").arg(screenCapture->errorText), 10);
      return;
    }
    for(int i=0; i<areaSelectors.length(); i++){ areaSelectors[i]->start(); }
    return;
  }
  int monitor = ui->spin_monitor->value() - 1;
  if(ui->radio_monitor->isChecked() && monitor >= 0 && monitor < screens.length()){
    picture = screenCapture->capture(screens.at(monitor)); //one screen
  }else{
    picture = screenCapture->captureAll(); //every screen
  }
  showAfterCapture();
  if(picture.isNull()){
    showSBMessage(tr("Could not take a screenshot: %1").arg(screenCapture->errorText), 10);
    return;
  }
  //Now display the picture on the label as well
  picSaved = false;
  IMG->LoadImage( picture );
  tabbar->setCurrentIndex(0);
}
void MainUI::mousePressEvent(QMouseEvent *ev){
  if(mousegrabbed && ui->radio_area->isChecked()){
    pt_click = ev->globalPosition().toPoint();
    if(areaOverlay == 0){
      areaOverlay =  new QWidget(0, Qt::Window | Qt::BypassWindowManagerHint | Qt::WindowStaysOnTopHint);
      areaOverlay->setWindowOpacity(0.5);
      areaOverlay->setStyleSheet("background-color: rgba(150,150,150,120)");
    }
  }
  QMainWindow::mousePressEvent(ev); //(was forwarded to mouseMoveEvent)
}

void MainUI::mouseMoveEvent(QMouseEvent *ev){
  if(mousegrabbed && ui->radio_area->isChecked()){
    //Not used yet - do something to paint the area so the user can see which area is selected
    QRect area = pointsToRect(pt_click, ev->globalPosition().toPoint());
    areaOverlay->setGeometry(area);
    areaOverlay->show();
  }else{
    QMainWindow::mouseMoveEvent(ev);
  }
}

void MainUI::mouseReleaseEvent(QMouseEvent *ev){
  if(mousegrabbed){
    mousegrabbed = false;
    this->centralWidget()->setEnabled(true);
    this->releaseMouse();
    this->setWindowOpacity(1);
    if(ui->radio_area->isChecked()){
      //Need to determind the rectange which covers the area selected
      areaOverlay->hide();
      snapArea = pointsToRect(pt_click, ev->globalPosition().toPoint());
    }
    //(the X11 code looked up the window under the click here: not possible under Wayland, see the constructor)
    this->hide();
    QTimer::singleShot(300+ui->spin_delay->value()*1000, this, SLOT(getPixmap()));
  }else{
    QMainWindow::mouseReleaseEvent(ev); //normal processing
  }
}

void MainUI::resizeEvent(QResizeEvent*){
  IMG->setDefaultSize( ui->scrollArea->maximumViewportSize() );
}

void MainUI::closeEvent(QCloseEvent *ev){
  //qDebug() << "Close Event:" << ui->check_show_popups->isChecked() << picSaved;
  if(ui->check_show_popups->isChecked() && !picSaved){
    //Ask what to do about the unsaved changed
    QMessageBox dialog( QMessageBox::Warning, tr("Unsaved Screenshot"),
            tr("The current screenshot has not been saved yet. Do you want to save or discard your changes?"),
            QMessageBox::Discard | QMessageBox::Save | QMessageBox::Cancel, this);
    dialog.setDefaultButton(QMessageBox::Cancel);
    dialog.button(QMessageBox::Save)->setText(tr("Save"));
    dialog.button(QMessageBox::Discard)->setText(tr("Discard"));
    dialog.button(QMessageBox::Cancel)->setText(tr("Cancel"));
    switch (dialog.exec()) {
    case QMessageBox::Discard:
      // Just close, we don't care about the file.
      break;
    case QMessageBox::Save:
      closeOnSave = true;
      saveScreenshot();
      // fall through
    case QMessageBox::Cancel:
      ev->ignore();
      return;
    }
  }
  QMainWindow::closeEvent(ev);
}

void MainUI::quitShortcut_activated(){
    QApplication::quit();
}
