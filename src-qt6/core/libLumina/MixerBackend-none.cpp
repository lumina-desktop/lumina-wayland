//===========================================
//  Lumina Desktop Source Code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
//  Used on operating systems which have no mixer backend yet.
//  To add one: write MixerBackend-<name>.cpp with a subclass of
//  MixerBackend and this function, and name it in CMakeLists.txt.
//===========================================
#include "MixerBackend.h"

MixerBackend* MixerBackend::create(QObject*){
  return 0;
}
