//===========================================
//  Lumina Desktop Source Code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#include "MixerRow.h"

#include <QGridLayout>

#include <LuminaXDG.h>

MixerRow::MixerRow(QWidget *parent, bool isDevice) : QWidget(parent){
  nameLabel = new QLabel(this);
  nameLabel->setTextFormat(Qt::PlainText);
  //A long name must not make the window wider: it is cut off, and shown in full as the tool tip
  nameLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
  percentLabel = new QLabel(this);
  percentLabel->setMinimumWidth( percentLabel->fontMetrics().horizontalAdvance("100% ") );
  percentLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
  slider = new QSlider(Qt::Horizontal, this);
  slider->setRange(0, 100);
  slider->setPageStep(5);
  muteButton = new QToolButton(this);
  muteButton->setCheckable(true);
  muteButton->setAutoRaise(true);
  defaultButton = new QRadioButton(tr("Default"), this);
  defaultButton->setToolTip(tr("Use this device for new sound"));
  defaultButton->setVisible(isDevice);

  QGridLayout *grid = new QGridLayout(this);
  grid->addWidget(nameLabel, 0, 0, 1, 3);
  grid->addWidget(defaultButton, 0, 3);
  grid->addWidget(muteButton, 1, 0);
  grid->addWidget(slider, 1, 1, 1, 2);
  grid->addWidget(percentLabel, 1, 3);
  grid->setColumnStretch(1, 1);

  connect(slider, SIGNAL(valueChanged(int)), this, SLOT(sliderMoved(int)) );
  connect(muteButton, SIGNAL(clicked(bool)), this, SLOT(muteClicked(bool)) );
  connect(defaultButton, SIGNAL(clicked()), this, SLOT(defaultClicked()) );
  showMuted(false);
}

void MixerRow::setItem(MixerItem item){
  itemId = item.id;
  nameLabel->setText(item.name);
  nameLabel->setToolTip(item.name);
  percentLabel->setText( QString::number(item.volume)+"%" );
  //Do not pull the slider away from the user while it is being dragged
  if(!slider->isSliderDown()){
    slider->blockSignals(true);
    slider->setValue(item.volume); //a volume above 100% shows as a full slider; the number shows the real value
    slider->blockSignals(false);
  }
  muteButton->setChecked(item.muted);
  showMuted(item.muted);
  defaultButton->setChecked(item.isDefault);
}

void MixerRow::showMuted(bool muted){
  if(muted){
    muteButton->setIcon( LXDG::findIcon("audio-volume-muted", "audio-volume-off") );
    muteButton->setToolTip(tr("Muted. Click to switch the sound on"));
  }else{
    muteButton->setIcon( LXDG::findIcon("audio-volume-high", "audio-volume") );
    muteButton->setToolTip(tr("Click to mute"));
  }
}

void MixerRow::sliderMoved(int value){
  percentLabel->setText( QString::number(value)+"%" );
  emit volumeChosen(itemId, value);
}

void MixerRow::muteClicked(bool muted){
  showMuted(muted);
  emit muteChosen(itemId, muted);
}

void MixerRow::defaultClicked(){
  emit defaultChosen(itemId);
}
