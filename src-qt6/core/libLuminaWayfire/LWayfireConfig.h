//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
//  Read and change single options in the user's Lumina Wayfire configuration
//    $XDG_CONFIG_HOME/lumina-desktop/wayfire.ini
//  This is how the Lumina settings tools change compositor behavior:
//  input devices, key bindings, window behavior. Wayfire watches the file
//  and applies a change as soon as the file is written.
//
//  The file is edited line by line, so comments, blank lines and the order
//  of the options are kept. (QSettings would rewrite the whole file and does
//  not understand Wayfire's line continuations.)
//===========================================
#ifndef _LUMINA_LIBRARY_WAYFIRE_CONFIG_H
#define _LUMINA_LIBRARY_WAYFIRE_CONFIG_H

#include <QString>
#include <QStringList>

class LWayfireConfig{
public:
	//Full path of the user's configuration file
	static QString filePath();

	//The value of one option, or defaultValue when the option or the file does not exist.
	// A value written over several lines (ending in a backslash) is returned as one line.
	// "file" names another Wayfire configuration file to read; empty means the user's file.
	static QString value(QString section, QString key, QString defaultValue = "", QString file = "");

	//The names of all the options in one section, in file order
	static QStringList keys(QString section, QString file = "");

	//The names of all the sections, in file order
	static QStringList sections(QString file = "");

	//Change one option, adding the option or the section when missing.
	// Returns false when the file could not be read or written.
	static bool setValue(QString section, QString key, QString value);

	//Bring what changed in Lumina's default configuration into the user's file.
	// newDefaultFile is the default installed now. oldDefaultFile is the default the user's
	// file was last brought up to date with (it may be missing: then every default counts as new).
	// For each option whose default changed or which is new:
	//  - the user's file does not have it: it is added
	//  - the user's file still has the old default: it gets the new default
	//  - the user changed it: it is left alone
	// For the plugin list (core/plugins) the plugins new in the default are added to the user's list.
	// Nothing is ever removed from the user's file.
	// Returns the changes made, as "section/key" (empty when there were none).
	static QStringList applyNewDefaults(QString newDefaultFile, QString oldDefaultFile);
private:
	//Index of the line holding "key = ..." inside the section, or -1.
	// sectionEnd is set to the index of the first line after the section (-1 when the section is missing).
	static int findKey(const QStringList &lines, const QString &section, const QString &key, int &sectionEnd);
};

#endif
