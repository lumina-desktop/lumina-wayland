//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
//  Keyboard shortcuts of the Lumina session under Wayfire.
//  Under X11 these lived in the Fluxbox "keys" file. Under Wayland a client
//  cannot grab keys: shortcuts are options in the compositor configuration.
//
//  This class knows which shortcuts Lumina offers, where each one is stored
//  in the Wayfire configuration, and how to turn a Qt key sequence into
//  Wayfire's notation ("<alt> KEY_F4") and back into readable text ("Alt+F4").
//  The settings tools use it, so they all show the same list.
//===========================================
#ifndef _LUMINA_LIBRARY_WAYFIRE_KEYS_H
#define _LUMINA_LIBRARY_WAYFIRE_KEYS_H

#include <QKeySequence>
#include <QList>
#include <QString>

class LWayfireKeys{
public:
	struct Shortcut{
	  QString label; //text for the user
	  QString section; //section of the Wayfire configuration
	  QString bindingKey; //option which holds the key binding
	  QString commandKey; //for a shortcut which runs a program: option which holds the command
	  QString command; //for a shortcut which runs a program: the command to write when it is missing
	};

	//Every shortcut the settings tools show: the ones Lumina defines, one for each workspace,
	// and any other program shortcut found in the [command] section of the user's file
	static QList<Shortcut> shortcuts();

	//The current binding of a shortcut in Wayfire notation ("" when it has none)
	static QString binding(const Shortcut &shortcut);

	//Set the binding of a shortcut. An empty binding switches the shortcut off.
	// Returns false when the configuration could not be written.
	static bool setBinding(const Shortcut &shortcut, QString binding);

	//Wayfire notation for a Qt key sequence, for example "<alt> KEY_F4".
	// Only the first key combination is used. Returns "" for a key which has no name here.
	static QString bindingFromSequence(const QKeySequence &sequence);

	//Readable text for a binding in Wayfire notation, for example "Alt+F4"
	static QString displayText(QString binding);
};

#endif
