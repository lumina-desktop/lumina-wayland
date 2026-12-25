//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#include "LWayfireConfig.h"

#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QTextStream>

QString LWayfireConfig::filePath(){
  QString configHome = QString::fromLocal8Bit(qgetenv("XDG_CONFIG_HOME"));
  if(configHome.isEmpty()){ configHome = QDir::homePath()+"/.config"; }
  return configHome+"/lumina-desktop/wayfire.ini";
}

//Read a configuration file (the user's file when no name is given)
static bool readLines(QStringList &lines, const QString &fileName = ""){
  QFile file(fileName.isEmpty() ? LWayfireConfig::filePath() : fileName);
  if(!file.open(QIODevice::ReadOnly | QIODevice::Text)){ return false; }
  QTextStream stream(&file);
  while(!stream.atEnd()){ lines << stream.readLine(); }
  return true;
}

int LWayfireConfig::findKey(const QStringList &lines, const QString &section, const QString &key, int &sectionEnd){
  sectionEnd = -1;
  bool inSection = false;
  bool continued = false; //the previous line ended in a backslash: this line belongs to its value
  int found = -1;
  for(int i=0; i<lines.length(); i++){
    QString line = lines[i].trimmed();
    bool isContinuation = continued;
    continued = line.endsWith("\\");
    if(isContinuation){ continue; }
    if(line.startsWith("[") && line.endsWith("]")){
      if(inSection){ sectionEnd = i; return found; } //the next section starts here
      inSection = (line == "["+section+"]");
      continue;
    }
    if(!inSection || line.startsWith("#") || !line.contains("=")){ continue; }
    if(found < 0 && line.section("=",0,0).trimmed() == key){ found = i; }
  }
  if(inSection){ sectionEnd = lines.length(); } //the section runs to the end of the file
  return found;
}

QString LWayfireConfig::value(QString section, QString key, QString defaultValue, QString file){
  QStringList lines;
  if(!readLines(lines, file)){ return defaultValue; }
  int sectionEnd = -1;
  int index = findKey(lines, section, key, sectionEnd);
  if(index < 0){ return defaultValue; }
  QString text = lines[index].section("=",1,-1).trimmed();
  //Join the following lines while the value is continued with a backslash
  while(text.endsWith("\\") && (index+1) < lines.length()){
    text.chop(1);
    index++;
    text = text.trimmed() + " " + lines[index].trimmed();
  }
  return text.trimmed();
}

QStringList LWayfireConfig::sections(QString file){
  QStringList lines, found;
  if(!readLines(lines, file)){ return found; }
  bool continued = false; //the previous line ended in a backslash: this line belongs to a value
  for(int i=0; i<lines.length(); i++){
    QString line = lines[i].trimmed();
    bool isContinuation = continued;
    continued = line.endsWith("\\");
    if(isContinuation){ continue; }
    if(line.startsWith("[") && line.endsWith("]")){ found << line.mid(1, line.length()-2); }
  }
  return found;
}

QStringList LWayfireConfig::applyNewDefaults(QString newDefaultFile, QString oldDefaultFile){
  QStringList changes;
  const QString missing = QString(QChar(0)); //no option has this value: marks "not in the file"
  QStringList sectionNames = sections(newDefaultFile);
  for(const QString &section : sectionNames){
    QStringList keyNames = keys(section, newDefaultFile);
    for(const QString &key : keyNames){
      QString newDefault = value(section, key, "", newDefaultFile);
      QString oldDefault = value(section, key, missing, oldDefaultFile);
      if(newDefault == oldDefault){ continue; } //this default did not change
      QString current = value(section, key, missing);
      QString wanted;
      if(section == "core" && key == "plugins" && current != missing){
        //Add the plugins which are new in the default list
        QStringList oldPlugins = (oldDefault == missing) ? QStringList() : oldDefault.split(" ", Qt::SkipEmptyParts);
        QStringList plugins = current.split(" ", Qt::SkipEmptyParts);
        bool added = false;
        for(const QString &plugin : newDefault.split(" ", Qt::SkipEmptyParts)){
          if(!oldPlugins.contains(plugin) && !plugins.contains(plugin)){ plugins << plugin; added = true; }
        }
        if(!added){ continue; }
        wanted = "\\\n  " + plugins.join(" \\\n  "); //one plugin on each line
      }else if(current == missing || current == oldDefault){
        wanted = newDefault; //not in the user's file, or never changed by the user
      }else{
        continue; //the user's own value stays
      }
      if(setValue(section, key, wanted)){ changes << section+"/"+key; }
    }
  }
  return changes;
}

QStringList LWayfireConfig::keys(QString section, QString file){
  QStringList lines, found;
  if(!readLines(lines, file)){ return found; }
  bool inSection = false;
  bool continued = false; //the previous line ended in a backslash: this line belongs to its value
  for(int i=0; i<lines.length(); i++){
    QString line = lines[i].trimmed();
    bool isContinuation = continued;
    continued = line.endsWith("\\");
    if(isContinuation){ continue; }
    if(line.startsWith("[") && line.endsWith("]")){ inSection = (line == "["+section+"]"); continue; }
    if(!inSection || line.startsWith("#") || !line.contains("=")){ continue; }
    found << line.section("=",0,0).trimmed();
  }
  return found;
}

bool LWayfireConfig::setValue(QString section, QString key, QString value){
  QStringList lines;
  if(!readLines(lines)){ return false; }
  int sectionEnd = -1;
  int index = findKey(lines, section, key, sectionEnd);
  QString newLine = key+" = "+value;
  if(index >= 0){
    //Replace the option, together with any lines its old value was continued on
    bool continued = lines[index].trimmed().endsWith("\\");
    while(continued && (index+1) < lines.length()){
      continued = lines[index+1].trimmed().endsWith("\\");
      lines.removeAt(index+1);
    }
    lines[index] = newLine;
  }else if(sectionEnd >= 0){
    //Add the option at the end of its section, above the blank lines which close the section
    int insertAt = sectionEnd;
    while(insertAt > 0 && lines[insertAt-1].trimmed().isEmpty()){ insertAt--; }
    lines.insert(insertAt, newLine);
  }else{
    //Add the section at the end of the file
    if(!lines.isEmpty() && !lines.last().trimmed().isEmpty()){ lines << ""; }
    lines << "["+section+"]" << newLine;
  }
  //Write through a temporary file, so the compositor never reads a half-written file
  QSaveFile file(filePath());
  if(!file.open(QIODevice::WriteOnly | QIODevice::Text)){ return false; }
  QTextStream stream(&file);
  for(const QString &line : lines){ stream << line << "\n"; }
  stream.flush();
  return file.commit();
}
