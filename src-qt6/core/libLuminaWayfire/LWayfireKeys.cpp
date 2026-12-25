//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#include "LWayfireKeys.h"
#include "LWayfireConfig.h"

#include <QCoreApplication>
#include <QHash>
#include <QStringList>

//Translate a label in the context of this class
static QString label(const char *text){
  return QCoreApplication::translate("LWayfireKeys", text);
}

//Qt keys and their names in Wayfire notation (the Linux input key names).
// Letters, digits and function keys are handled by rule and are not in this table.
struct KeyName { int qtKey; const char *name; const char *display; };
static const KeyName keyNames[] = {
  { Qt::Key_Return, "KEY_ENTER", "Enter" },
  { Qt::Key_Enter, "KEY_KPENTER", "Keypad Enter" },
  { Qt::Key_Escape, "KEY_ESC", "Esc" },
  { Qt::Key_Tab, "KEY_TAB", "Tab" },
  { Qt::Key_Backtab, "KEY_TAB", "Tab" }, //what Qt reports for Shift+Tab
  { Qt::Key_Backspace, "KEY_BACKSPACE", "Backspace" },
  { Qt::Key_Space, "KEY_SPACE", "Space" },
  { Qt::Key_Delete, "KEY_DELETE", "Delete" },
  { Qt::Key_Insert, "KEY_INSERT", "Insert" },
  { Qt::Key_Home, "KEY_HOME", "Home" },
  { Qt::Key_End, "KEY_END", "End" },
  { Qt::Key_PageUp, "KEY_PAGEUP", "PgUp" },
  { Qt::Key_PageDown, "KEY_PAGEDOWN", "PgDown" },
  { Qt::Key_Left, "KEY_LEFT", "Left" },
  { Qt::Key_Right, "KEY_RIGHT", "Right" },
  { Qt::Key_Up, "KEY_UP", "Up" },
  { Qt::Key_Down, "KEY_DOWN", "Down" },
  { Qt::Key_Print, "KEY_SYSRQ", "Print" },
  { Qt::Key_Pause, "KEY_PAUSE", "Pause" },
  { Qt::Key_Minus, "KEY_MINUS", "-" },
  { Qt::Key_Equal, "KEY_EQUAL", "=" },
  { Qt::Key_Comma, "KEY_COMMA", "," },
  { Qt::Key_Period, "KEY_DOT", "." },
  { Qt::Key_Slash, "KEY_SLASH", "/" },
  { Qt::Key_Backslash, "KEY_BACKSLASH", "\\" },
  { Qt::Key_Semicolon, "KEY_SEMICOLON", ";" },
  { Qt::Key_Apostrophe, "KEY_APOSTROPHE", "'" },
  { Qt::Key_BracketLeft, "KEY_LEFTBRACE", "[" },
  { Qt::Key_BracketRight, "KEY_RIGHTBRACE", "]" },
  { Qt::Key_QuoteLeft, "KEY_GRAVE", "`" },
  { Qt::Key_VolumeUp, "KEY_VOLUMEUP", "Volume Up" },
  { Qt::Key_VolumeDown, "KEY_VOLUMEDOWN", "Volume Down" },
  { Qt::Key_VolumeMute, "KEY_MUTE", "Mute" },
  { Qt::Key_MonBrightnessUp, "KEY_BRIGHTNESSUP", "Brightness Up" },
  { Qt::Key_MonBrightnessDown, "KEY_BRIGHTNESSDOWN", "Brightness Down" },
  { Qt::Key_MediaPlay, "KEY_PLAYPAUSE", "Play" },
  { Qt::Key_MediaStop, "KEY_STOPCD", "Stop" },
  { Qt::Key_MediaNext, "KEY_NEXTSONG", "Next Track" },
  { Qt::Key_MediaPrevious, "KEY_PREVIOUSSONG", "Previous Track" }
};

QList<LWayfireKeys::Shortcut> LWayfireKeys::shortcuts(){
  QList<Shortcut> list;
  //Shortcuts which run a program: a pair of options in the [command] section
  list << Shortcut{ label("Open Terminal"), "command", "binding_terminal", "command_terminal", "lumina-open -terminal" };
  list << Shortcut{ label("Search"), "command", "binding_search", "command_search", "lumina-search" };
  list << Shortcut{ label("Lock Screen"), "command", "binding_lock", "command_lock", "lumina-desktop --lock" };
  list << Shortcut{ label("Take Screenshot"), "command", "binding_screenshot", "command_screenshot", "lumina-screenshot" };
  list << Shortcut{ label("Audio Volume Up"), "command", "binding_volumeup", "command_volumeup", "lumina-open -volumeup" };
  list << Shortcut{ label("Audio Volume Down"), "command", "binding_volumedown", "command_volumedown", "lumina-open -volumedown" };
  list << Shortcut{ label("Screen Brightness Up"), "command", "binding_brightnessup", "command_brightnessup", "lumina-open -brightnessup" };
  list << Shortcut{ label("Screen Brightness Down"), "command", "binding_brightnessdown", "command_brightnessdown", "lumina-open -brightnessdown" };
  //Window actions: options of the compositor and its plugins
  list << Shortcut{ label("Close Window"), "core", "close_top_view", "", "" };
  list << Shortcut{ label("Minimize Window"), "wm-actions", "minimize", "", "" };
  list << Shortcut{ label("Maximize Window"), "wm-actions", "toggle_maximize", "", "" };
  list << Shortcut{ label("Fullscreen Window"), "wm-actions", "toggle_fullscreen", "", "" };
  list << Shortcut{ label("Next Window"), "switcher", "next_view", "", "" };
  list << Shortcut{ label("Previous Window"), "switcher", "prev_view", "", "" };
  //One for each workspace of the grid
  int columns = qMax(1, LWayfireConfig::value("core", "vwidth", "1").toInt());
  int rows = qMax(1, LWayfireConfig::value("core", "vheight", "1").toInt());
  for(int number = 1; number <= (columns * rows); number++){
    list << Shortcut{ label("Workspace %1").arg(number), "vswitch", "binding_"+QString::number(number), "", "" };
  }
  //Any other program shortcut the user's file holds
  QStringList known;
  for(const Shortcut &shortcut : list){
    if(shortcut.section == "command"){ known << shortcut.bindingKey; }
  }
  const QStringList commandKeys = LWayfireConfig::keys("command");
  for(const QString &key : commandKeys){
    if(!key.startsWith("binding_") || known.contains(key)){ continue; }
    QString commandKey = "command_"+key.mid(8);
    QString command = LWayfireConfig::value("command", commandKey, "");
    if(command.isEmpty()){ continue; }
    list << Shortcut{ label("Run %1").arg(command), "command", key, commandKey, command };
  }
  return list;
}

QString LWayfireKeys::binding(const Shortcut &shortcut){
  QString current = LWayfireConfig::value(shortcut.section, shortcut.bindingKey, "");
  if(current == "disabled" || current == "none"){ return ""; }
  return current;
}

bool LWayfireKeys::setBinding(const Shortcut &shortcut, QString binding){
  //Wayfire's word for "no binding"
  if(binding.isEmpty()){ binding = "disabled"; }
  //A program shortcut needs its command as well
  if(!shortcut.commandKey.isEmpty() && LWayfireConfig::value(shortcut.section, shortcut.commandKey, "").isEmpty()){
    if(!LWayfireConfig::setValue(shortcut.section, shortcut.commandKey, shortcut.command)){ return false; }
  }
  return LWayfireConfig::setValue(shortcut.section, shortcut.bindingKey, binding);
}

QString LWayfireKeys::bindingFromSequence(const QKeySequence &sequence){
  if(sequence.isEmpty()){ return ""; }
  QKeyCombination combination = sequence[0];
  int key = combination.key();
  QString name;
  if(key >= Qt::Key_A && key <= Qt::Key_Z){ name = "KEY_"+QString(QChar('A' + (key - Qt::Key_A))); }
  else if(key >= Qt::Key_0 && key <= Qt::Key_9){ name = "KEY_"+QString::number(key - Qt::Key_0); }
  else if(key >= Qt::Key_F1 && key <= Qt::Key_F24){ name = "KEY_F"+QString::number(key - Qt::Key_F1 + 1); }
  else{
    for(const KeyName &entry : keyNames){
      if(entry.qtKey == key){ name = entry.name; break; }
    }
  }
  if(name.isEmpty()){ return ""; }
  QStringList parts;
  Qt::KeyboardModifiers modifiers = combination.keyboardModifiers();
  if(modifiers & Qt::ControlModifier){ parts << "<ctrl>"; }
  if(modifiers & Qt::AltModifier){ parts << "<alt>"; }
  if(modifiers & Qt::ShiftModifier){ parts << "<shift>"; }
  if(modifiers & Qt::MetaModifier){ parts << "<super>"; }
  parts << name;
  return parts.join(" ");
}

QString LWayfireKeys::displayText(QString binding){
  if(binding.isEmpty() || binding == "disabled" || binding == "none"){ return ""; }
  //A binding can list several alternatives, separated by "|"
  QStringList shown;
  const QStringList alternatives = binding.split("|", Qt::SkipEmptyParts);
  for(const QString &alternative : alternatives){
    QStringList parts;
    const QStringList words = alternative.simplified().split(" ", Qt::SkipEmptyParts);
    for(const QString &word : words){
      if(word == "<ctrl>"){ parts << "Ctrl"; }
      else if(word == "<alt>"){ parts << "Alt"; }
      else if(word == "<shift>"){ parts << "Shift"; }
      else if(word == "<super>"){ parts << "Meta"; }
      else if(word.startsWith("KEY_")){
        QString text = word.mid(4); //letters, digits and function keys read well as they are
        for(const KeyName &entry : keyNames){
          if(word == entry.name){ text = entry.display; break; }
        }
        parts << text;
      }
      else{ parts << word; } //mouse buttons and anything else: show as written
    }
    shown << parts.join("+");
  }
  return shown.join(" | ");
}
