//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#include "StatusNotifierTypes.h"

#include <QDBusMetaType>
#include <QImage>
#include <QPixmap>
#include <QtEndian>

QDBusArgument &operator<<(QDBusArgument &argument, const StatusNotifierImage &image){
  argument.beginStructure();
  argument << image.width << image.height << image.pixels;
  argument.endStructure();
  return argument;
}

const QDBusArgument &operator>>(const QDBusArgument &argument, StatusNotifierImage &image){
  argument.beginStructure();
  argument >> image.width >> image.height >> image.pixels;
  argument.endStructure();
  return argument;
}

QDBusArgument &operator<<(QDBusArgument &argument, const StatusNotifierToolTip &toolTip){
  argument.beginStructure();
  argument << toolTip.iconName << toolTip.images << toolTip.title << toolTip.text;
  argument.endStructure();
  return argument;
}

const QDBusArgument &operator>>(const QDBusArgument &argument, StatusNotifierToolTip &toolTip){
  argument.beginStructure();
  argument >> toolTip.iconName >> toolTip.images >> toolTip.title >> toolTip.text;
  argument.endStructure();
  return argument;
}

void StatusNotifier::registerTypes(){
  static bool registered = false;
  if(registered){ return; }
  registered = true;
  qDBusRegisterMetaType<StatusNotifierImage>();
  qDBusRegisterMetaType<StatusNotifierImageList>();
  qDBusRegisterMetaType<StatusNotifierToolTip>();
}

QIcon StatusNotifier::iconFromImages(const StatusNotifierImageList &images){
  QIcon icon;
  for(const StatusNotifierImage &image : images){
    if(image.width <= 0 || image.height <= 0){ continue; }
    //4 bytes for each pixel. Ignore an image whose data does not match its size.
    if(image.pixels.size() != (image.width * image.height * 4)){ continue; }
    QImage picture(image.width, image.height, QImage::Format_ARGB32);
    //The pixels arrive in network (big endian) byte order
    const uchar *source = reinterpret_cast<const uchar*>(image.pixels.constData());
    for(int row = 0; row < image.height; row++){
      QRgb *line = reinterpret_cast<QRgb*>(picture.scanLine(row));
      for(int column = 0; column < image.width; column++){
        line[column] = qFromBigEndian<quint32>(source);
        source += 4;
      }
    }
    icon.addPixmap(QPixmap::fromImage(picture));
  }
  return icon;
}
