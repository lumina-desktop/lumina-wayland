//===========================================
//  Lumina Desktop Source Code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#include "MixerBackend-pactl.h"

#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QDebug>

#include <LUtils.h>

MixerBackend* MixerBackend::create(QObject *parent){
  return new PactlBackend(parent);
}

PactlBackend::PactlBackend(QObject *parent) : MixerBackend(parent){
  closing = false;
  changeTimer = new QTimer(this);
  changeTimer->setSingleShot(true);
  changeTimer->setInterval(150);
  connect(changeTimer, SIGNAL(timeout()), this, SIGNAL(changed()) );
  watcher = new QProcess(this);
  connect(watcher, SIGNAL(readyReadStandardOutput()), this, SLOT(watcherOutput()) );
  connect(watcher, SIGNAL(finished(int, QProcess::ExitStatus)), this, SLOT(watcherFinished()) );
  startWatcher();
}

PactlBackend::~PactlBackend(){
  closing = true;
  if(watcher->state()!=QProcess::NotRunning){
    watcher->kill();
    watcher->waitForFinished(500);
  }
}

// === PUBLIC ===
QString PactlBackend::problem(){
  if(!LUtils::isValidBinary("pactl")){
    return tr("The program \"pactl\" is not installed. It comes with PulseAudio, or with the PulseAudio support of PipeWire.");
  }
  bool ok = false;
  run(QStringList() << "info", &ok);
  if(!ok){ return tr("No sound server is running (PipeWire or PulseAudio)."); }
  return "";
}

QList<MixerItem> PactlBackend::items(Kind kind){
  QList<MixerItem> list;
  bool ok = false;
  QString listName = "sinks";
  if(kind==Input){ listName = "sources"; }
  else if(kind==Stream){ listName = "sink-inputs"; }
  QString text = run(QStringList() << "-f" << "json" << "list" << listName, &ok);
  if(!ok){ return list; }
  QString defaultName;
  if(kind==Output){ defaultName = run(QStringList() << "get-default-sink").simplified(); }
  else if(kind==Input){ defaultName = run(QStringList() << "get-default-source").simplified(); }

  QJsonArray entries = QJsonDocument::fromJson(text.toUtf8()).array();
  for(int i=0; i<entries.count(); i++){
    QJsonObject entry = entries[i].toObject();
    QJsonObject properties = entry.value("properties").toObject();
    MixerItem item;
    if(kind==Stream){
      item.id = QString::number( entry.value("index").toInt() );
      item.name = properties.value("application.name").toString();
      QString media = properties.value("media.name").toString();
      if(item.name.isEmpty()){ item.name = media; }
      else if(!media.isEmpty() && media!=item.name){ item.name.append(": "+media); }
      item.isDefault = false;
    }else{
      //Every output device also appears as an input device (its "monitor"): not a real input
      if(properties.value("device.class").toString()=="monitor"){ continue; }
      item.id = entry.value("name").toString();
      item.name = entry.value("description").toString();
      item.isDefault = (item.id==defaultName);
    }
    if(item.name.isEmpty()){ item.name = item.id; }
    item.muted = entry.value("mute").toBool();
    //The volume is given for each channel ("63%"): show the loudest one
    item.volume = 0;
    QJsonObject channels = entry.value("volume").toObject();
    const QStringList channelNames = channels.keys();
    for(const QString &channel : channelNames){
      QString percent = channels.value(channel).toObject().value("value_percent").toString();
      int value = percent.remove("%").simplified().toInt();
      if(value > item.volume){ item.volume = value; }
    }
    list << item;
  }
  return list;
}

void PactlBackend::setVolume(Kind kind, QString id, int percent){
  if(percent<0){ percent = 0; }
  run(QStringList() << "set-"+word(kind)+"-volume" << id << QString::number(percent)+"%");
}

void PactlBackend::setMuted(Kind kind, QString id, bool muted){
  run(QStringList() << "set-"+word(kind)+"-mute" << id << (muted ? "1" : "0") );
}

void PactlBackend::setDefault(Kind kind, QString id){
  if(kind==Stream){ return; }
  run(QStringList() << "set-default-"+word(kind) << id);
}

// === PRIVATE ===
QString PactlBackend::run(QStringList args, bool *ok){
  QProcess proc;
  proc.start("pactl", args);
  bool finished = proc.waitForFinished(3000);
  if(!finished){ proc.kill(); proc.waitForFinished(500); }
  bool good = finished && proc.exitStatus()==QProcess::NormalExit && proc.exitCode()==0;
  if(ok!=0){ *ok = good; }
  if(!good){ qDebug() << "pactl failed:" << args << proc.readAllStandardError(); }
  return QString::fromUtf8( proc.readAllStandardOutput() );
}

QString PactlBackend::word(Kind kind){
  if(kind==Input){ return "source"; }
  if(kind==Stream){ return "sink-input"; }
  return "sink";
}

// === PRIVATE SLOTS ===
void PactlBackend::startWatcher(){
  if(closing || watcher->state()!=QProcess::NotRunning){ return; }
  if(!LUtils::isValidBinary("pactl")){ return; }
  watcher->start("pactl", QStringList() << "subscribe");
}

void PactlBackend::watcherOutput(){
  watcher->readAllStandardOutput(); //the content does not matter, only that something changed
  if(!changeTimer->isActive()){ changeTimer->start(); }
}

void PactlBackend::watcherFinished(){
  //The sound server stopped or was restarted: tell the window and try again shortly
  if(closing){ return; }
  changeTimer->start();
  QTimer::singleShot(3000, this, SLOT(startWatcher()) );
}
