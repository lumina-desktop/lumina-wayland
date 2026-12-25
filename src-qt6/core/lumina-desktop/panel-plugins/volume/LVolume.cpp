//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#include "LVolume.h"

#include <QTimer>
#include <QWidgetAction>
#include <QVBoxLayout>
#include <QHBoxLayout>

#include <LuminaXDG.h>
#include <LuminaOS.h>

LVolumePlugin::LVolumePlugin(QWidget *parent, QString id, bool horizontal) : LPPlugin(parent, id, horizontal){
  haveDevice = false;
  volume = 0;
  muted = false;
  backend = MixerBackend::create(this);

  button = new LTBWidget(this);
    button->setToolButtonStyle(Qt::ToolButtonIconOnly);
    connect(button, SIGNAL(wheelScroll(int)), this, SLOT(wheelScrolled(int)) );
  menu = new QMenu(button);
    connect(menu, SIGNAL(aboutToHide()), this, SIGNAL(MenuClosed()) );
    connect(menu, SIGNAL(aboutToShow()), this, SLOT(readDevice()) );
  //The controls are one widget inside the menu: device name above, then mute button, slider and number
  QWidget *controls = new QWidget(menu);
    deviceLabel = new QLabel(controls);
    muteButton = new QToolButton(controls);
      muteButton->setAutoRaise(true);
    slider = new QSlider(Qt::Horizontal, controls);
      slider->setRange(0, 100);
      slider->setPageStep(5);
      slider->setMinimumWidth(180);
    percentLabel = new QLabel(controls);
      percentLabel->setMinimumWidth( percentLabel->fontMetrics().horizontalAdvance("100%") );
      percentLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    QHBoxLayout *line = new QHBoxLayout();
      line->addWidget(muteButton);
      line->addWidget(slider);
      line->addWidget(percentLabel);
    QVBoxLayout *box = new QVBoxLayout(controls);
      box->setContentsMargins(6,6,6,6);
      box->addWidget(deviceLabel);
      box->addLayout(line);
  QWidgetAction *controlsAction = new QWidgetAction(menu);
    controlsAction->setDefaultWidget(controls);
  menu->addAction(controlsAction);
  menu->addSeparator();
  mixerAction = menu->addAction("");
    mixerAction->setVisible( LOS::hasMixerUtility() );
  button->setMenu(menu);
  //valueChanged also covers the keyboard and a click beside the handle; showState() blocks it for its own changes
  connect(slider, SIGNAL(valueChanged(int)), this, SLOT(sliderMoved(int)) );
  connect(muteButton, SIGNAL(clicked()), this, SLOT(muteClicked()) );
  connect(mixerAction, SIGNAL(triggered()), this, SLOT(startMixer()) );
  if(backend!=0){ connect(backend, SIGNAL(changed()), this, SLOT(readDevice()) ); }

  this->layout()->setContentsMargins(0,0,0,0);
  this->layout()->addWidget(button);
  LocaleChange();
  ThemeChange();
  QTimer::singleShot(0, this, SLOT(OrientationChange()) ); //the size is known once the panel has placed the plugin
  QTimer::singleShot(0, this, SLOT(readDevice()) ); //after the panel is up: the sound system is asked through a program
}

LVolumePlugin::~LVolumePlugin(){
}

// === PRIVATE ===
void LVolumePlugin::showState(){
  QString iconName = "audio-volume-high";
  if(!haveDevice || muted || volume<1){ iconName = "audio-volume-muted"; }
  else if(volume<33){ iconName = "audio-volume-low"; }
  else if(volume<66){ iconName = "audio-volume-medium"; }
  button->setIcon( LXDG::findIcon(iconName, "audio-volume-high") );
  muteButton->setIcon( LXDG::findIcon( (muted ? "audio-volume-muted" : "audio-volume-high"), "") );
  muteButton->setToolTip( muted ? tr("Turn sound on") : tr("Mute") );

  slider->setEnabled(haveDevice);
  muteButton->setEnabled(haveDevice);
  if(!haveDevice){
    QString text = (backend==0) ? tr("Volume control is not available on this system") : tr("No sound output found");
    deviceLabel->setText(text);
    percentLabel->setText("");
    button->setToolTip(text);
    return;
  }
  deviceLabel->setText(deviceName);
  percentLabel->setText( QString::number(volume)+"%" );
  if(muted){ button->setToolTip( QString(tr("Volume: %1% (muted)")).arg(QString::number(volume)) ); }
  else{ button->setToolTip( QString(tr("Volume: %1%")).arg(QString::number(volume)) ); }
  //The slider is not touched while the user holds it
  if(!slider->isSliderDown()){
    slider->blockSignals(true);
    slider->setValue( volume>100 ? 100 : volume );
    slider->blockSignals(false);
  }
}

// === PRIVATE SLOTS ===
void LVolumePlugin::readDevice(){
  haveDevice = false;
  if(backend!=0){
    //The default output device, or the first one when none is marked as default
    const QList<MixerItem> devices = backend->items(MixerBackend::Output);
    for(int i=0; i<devices.length(); i++){
      if(devices[i].isDefault || !haveDevice){
        haveDevice = true;
        deviceId = devices[i].id;
        deviceName = devices[i].name;
        volume = devices[i].volume;
        muted = devices[i].muted;
      }
    }
  }
  showState();
}

void LVolumePlugin::sliderMoved(int percent){
  if(!haveDevice){ return; }
  volume = percent;
  backend->setVolume(MixerBackend::Output, deviceId, volume);
  //Moving the slider up from a muted device turns the sound on, as a hardware volume key does
  if(muted && volume>0){
    muted = false;
    backend->setMuted(MixerBackend::Output, deviceId, false);
  }
  showState();
}

void LVolumePlugin::muteClicked(){
  if(!haveDevice){ return; }
  muted = !muted;
  backend->setMuted(MixerBackend::Output, deviceId, muted);
  showState();
}

void LVolumePlugin::wheelScrolled(int steps){
  if(!haveDevice || steps==0){ return; }
  int percent = volume + (steps*5);
  if(percent<0){ percent = 0; }
  if(percent>100){ percent = 100; }
  sliderMoved(percent);
}

void LVolumePlugin::startMixer(){
  LOS::startMixerUtility();
}

// === PUBLIC SLOTS ===
void LVolumePlugin::LocaleChange(){
  mixerAction->setText(tr("Audio Mixer"));
  showState();
}

void LVolumePlugin::ThemeChange(){
  mixerAction->setIcon( LXDG::findIcon("preferences-desktop-sound","multimedia-volume-control") );
  showState();
}

void LVolumePlugin::OrientationChange(){
  if(this->layout()->direction()==QBoxLayout::LeftToRight){
    this->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::MinimumExpanding);
    button->setIconSize( QSize(this->height(), this->height()) );
  }else{
    this->setSizePolicy(QSizePolicy::MinimumExpanding, QSizePolicy::Preferred);
    button->setIconSize( QSize(this->width(), this->width()) );
  }
  this->layout()->update();
}
