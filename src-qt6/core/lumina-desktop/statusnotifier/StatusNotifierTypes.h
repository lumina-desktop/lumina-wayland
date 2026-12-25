//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
//  D-Bus data types of the StatusNotifierItem interface.
//  Written from the interface description (freedesktop.org
//  StatusNotifierItem specification).
//===========================================
#ifndef LUMINA_STATUS_NOTIFIER_TYPES_H
#define LUMINA_STATUS_NOTIFIER_TYPES_H

#include <QByteArray>
#include <QDBusArgument>
#include <QIcon>
#include <QList>
#include <QString>

// One image of an icon. D-Bus signature (iiay): width, height, ARGB32 pixels in network byte order
struct StatusNotifierImage {
  int width = 0;
  int height = 0;
  QByteArray pixels;
};
typedef QList<StatusNotifierImage> StatusNotifierImageList;

// D-Bus signature (sa(iiay)ss): icon name, icon images, title, text
struct StatusNotifierToolTip {
  QString iconName;
  StatusNotifierImageList images;
  QString title;
  QString text;
};

Q_DECLARE_METATYPE(StatusNotifierImage)
Q_DECLARE_METATYPE(StatusNotifierImageList)
Q_DECLARE_METATYPE(StatusNotifierToolTip)

QDBusArgument &operator<<(QDBusArgument &argument, const StatusNotifierImage &image);
const QDBusArgument &operator>>(const QDBusArgument &argument, StatusNotifierImage &image);
QDBusArgument &operator<<(QDBusArgument &argument, const StatusNotifierToolTip &toolTip);
const QDBusArgument &operator>>(const QDBusArgument &argument, StatusNotifierToolTip &toolTip);

namespace StatusNotifier {
  // Must be called once before the types are used on D-Bus
  void registerTypes();
  // Build an icon from the images an item sent
  QIcon iconFromImages(const StatusNotifierImageList &images);
}

#endif
