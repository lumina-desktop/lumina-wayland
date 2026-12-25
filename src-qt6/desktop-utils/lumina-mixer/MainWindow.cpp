//===========================================
//  Lumina Desktop Source Code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#include "MainWindow.h"

#include <QScrollArea>
#include <QStringList>

#include <LuminaXDG.h>

MainWindow::MainWindow() : QWidget(){
  this->setWindowTitle(tr("Audio Mixer"));
  this->setWindowIcon( LXDG::findIcon("lumina-mixer", "audio-volume-high") );
  this->resize(480, 420);

  problemLabel = new QLabel(this);
  problemLabel->setWordWrap(true);
  problemLabel->setAlignment(Qt::AlignCenter);
  tabs = new QTabWidget(this);
  QVBoxLayout *layout = new QVBoxLayout(this);
  layout->addWidget(problemLabel);
  layout->addWidget(tabs);

  addPage(MixerBackend::Output, tr("Output Devices"), tr("No output device was found."));
  addPage(MixerBackend::Input, tr("Input Devices"), tr("No input device was found."));
  addPage(MixerBackend::Stream, tr("Applications"), tr("No application is playing sound."));

  backend = MixerBackend::create(this);
  if(backend!=0){ connect(backend, SIGNAL(changed()), this, SLOT(refresh()) ); }
  refresh();
}

void MainWindow::addPage(MixerBackend::Kind kind, QString title, QString emptyText){
  QWidget *content = new QWidget();
  QVBoxLayout *contentLayout = new QVBoxLayout(content);
  emptyLabels[kind] = new QLabel(emptyText, content);
  emptyLabels[kind]->setAlignment(Qt::AlignCenter);
  contentLayout->addWidget(emptyLabels[kind]);
  rowLayouts[kind] = new QVBoxLayout();
  contentLayout->addLayout(rowLayouts[kind]);
  contentLayout->addStretch(1);
  QScrollArea *scroll = new QScrollArea(tabs);
  scroll->setWidgetResizable(true);
  scroll->setFrameShape(QFrame::NoFrame);
  scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  scroll->setWidget(content);
  tabs->addTab(scroll, title);
}

void MainWindow::updatePage(MixerBackend::Kind kind){
  QList<MixerItem> items = backend->items(kind);
  //The lines are made again only when the set of items changed, so that a slider
  // which is being dragged is not replaced under the pointer.
  QStringList newIds, oldIds;
  for(int i=0; i<items.length(); i++){ newIds << items[i].id; }
  for(int i=0; i<rows[kind].length(); i++){ oldIds << rows[kind][i]->id(); }
  if(newIds!=oldIds){
    for(int i=0; i<rows[kind].length(); i++){ rows[kind][i]->deleteLater(); }
    rows[kind].clear();
    for(int i=0; i<items.length(); i++){
      MixerRow *row = new MixerRow(this, kind!=MixerBackend::Stream);
      connect(row, &MixerRow::volumeChosen, this, [this, kind](QString id, int percent){ backend->setVolume(kind, id, percent); });
      connect(row, &MixerRow::muteChosen, this, [this, kind](QString id, bool muted){ backend->setMuted(kind, id, muted); });
      connect(row, &MixerRow::defaultChosen, this, [this, kind](QString id){ backend->setDefault(kind, id); });
      rowLayouts[kind]->addWidget(row);
      rows[kind] << row;
    }
  }
  for(int i=0; i<items.length(); i++){ rows[kind][i]->setItem(items[i]); }
  emptyLabels[kind]->setVisible(items.isEmpty());
}

void MainWindow::refresh(){
  QString problem;
  if(backend==0){ problem = tr("The audio mixer does not support the sound system of this operating system yet."); }
  else{ problem = backend->problem(); }
  problemLabel->setText(problem);
  problemLabel->setVisible(!problem.isEmpty());
  tabs->setVisible(problem.isEmpty());
  if(!problem.isEmpty()){ return; }
  updatePage(MixerBackend::Output);
  updatePage(MixerBackend::Input);
  updatePage(MixerBackend::Stream);
}
