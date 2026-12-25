//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#include "WaylandOutputs.h"

#include <QDebug>
#include <QSize>
#include <cstring>
#include <algorithm>

#include <wayland-client.h>
#include "wlr-output-management-unstable-v1-client-protocol.h"

//The newest protocol version this code knows the events of
#define OUTPUT_MANAGER_VERSION 4

// ===== Rotation =====
// This program: [-90: left, 0: none, 90: right, 180: inverted] (the xrandr names)
// Wayland: transform 90 is "rotated 90 degrees counter-clockwise", which is "left"
static int rotationFromTransform(int transform){
  if(transform == WL_OUTPUT_TRANSFORM_90 || transform == WL_OUTPUT_TRANSFORM_FLIPPED_90){ return -90; }
  if(transform == WL_OUTPUT_TRANSFORM_270 || transform == WL_OUTPUT_TRANSFORM_FLIPPED_270){ return 90; }
  if(transform == WL_OUTPUT_TRANSFORM_180 || transform == WL_OUTPUT_TRANSFORM_FLIPPED_180){ return 180; }
  return 0;
}

static int transformFromRotation(int rotation){
  if(rotation == -90){ return WL_OUTPUT_TRANSFORM_90; }
  if(rotation == 90){ return WL_OUTPUT_TRANSFORM_270; }
  if(rotation == 180){ return WL_OUTPUT_TRANSFORM_180; }
  return WL_OUTPUT_TRANSFORM_NORMAL;
}

// ===== Mode events =====
static void modeSize(void *data, zwlr_output_mode_v1*, int32_t width, int32_t height){
  OutputMode *mode = static_cast<OutputMode*>(data);
  mode->width = width;
  mode->height = height;
}
static void modeRefresh(void *data, zwlr_output_mode_v1*, int32_t refresh){
  static_cast<OutputMode*>(data)->refresh = refresh;
}
static void modePreferred(void *data, zwlr_output_mode_v1*){
  static_cast<OutputMode*>(data)->preferred = true;
}
static void modeFinished(void*, zwlr_output_mode_v1*){}

static const zwlr_output_mode_v1_listener modeListener = { modeSize, modeRefresh, modePreferred, modeFinished };

// ===== Head (monitor) events =====
static void headName(void *data, zwlr_output_head_v1*, const char *name){
  static_cast<OutputHead*>(data)->name = QString::fromUtf8(name);
}
static void headText(void*, zwlr_output_head_v1*, const char*){} //description, make, model, serial number: not used
static void headPhysicalSize(void*, zwlr_output_head_v1*, int32_t, int32_t){}
static void headMode(void *data, zwlr_output_head_v1*, zwlr_output_mode_v1 *handle){
  OutputMode *mode = new OutputMode();
  mode->handle = handle;
  static_cast<OutputHead*>(data)->modes << mode;
  zwlr_output_mode_v1_add_listener(handle, &modeListener, mode);
}
static void headEnabled(void *data, zwlr_output_head_v1*, int32_t enabled){
  static_cast<OutputHead*>(data)->enabled = (enabled != 0);
}
static void headCurrentMode(void *data, zwlr_output_head_v1*, zwlr_output_mode_v1 *handle){
  static_cast<OutputHead*>(data)->currentMode = handle;
}
static void headPosition(void *data, zwlr_output_head_v1*, int32_t x, int32_t y){
  OutputHead *head = static_cast<OutputHead*>(data);
  head->x = x;
  head->y = y;
}
static void headTransform(void *data, zwlr_output_head_v1*, int32_t transform){
  static_cast<OutputHead*>(data)->transform = transform;
}
static void headScale(void *data, zwlr_output_head_v1*, wl_fixed_t scale){
  static_cast<OutputHead*>(data)->scale = wl_fixed_to_double(scale);
}
static void headFinished(void*, zwlr_output_head_v1*){}
static void headAdaptiveSync(void*, zwlr_output_head_v1*, uint32_t){}

static const zwlr_output_head_v1_listener headListener = {
  headName, headText, headPhysicalSize, headMode, headEnabled, headCurrentMode, headPosition,
  headTransform, headScale, headFinished, headText, headText, headText, headAdaptiveSync
};

// ===== Manager events =====
static void managerHead(void *data, zwlr_output_manager_v1*, zwlr_output_head_v1 *handle){
  OutputHead *head = new OutputHead();
  head->handle = handle;
  static_cast<WaylandOutputs*>(data)->heads << head;
  zwlr_output_head_v1_add_listener(handle, &headListener, head);
}
static void managerDone(void *data, zwlr_output_manager_v1*, uint32_t serial){
  WaylandOutputs *outputs = static_cast<WaylandOutputs*>(data);
  outputs->serial = serial;
  outputs->gotDone = true;
}
static void managerFinished(void*, zwlr_output_manager_v1*){}

static const zwlr_output_manager_v1_listener managerListener = { managerHead, managerDone, managerFinished };

// ===== Registry events =====
static void registryGlobal(void *data, wl_registry *registry, uint32_t name, const char *interface, uint32_t version){
  WaylandOutputs *outputs = static_cast<WaylandOutputs*>(data);
  if(outputs->manager != nullptr || strcmp(interface, zwlr_output_manager_v1_interface.name) != 0){ return; }
  if(version > OUTPUT_MANAGER_VERSION){ version = OUTPUT_MANAGER_VERSION; }
  outputs->manager = static_cast<zwlr_output_manager_v1*>( wl_registry_bind(registry, name, &zwlr_output_manager_v1_interface, version) );
  zwlr_output_manager_v1_add_listener(outputs->manager, &managerListener, outputs);
}
static void registryGlobalRemove(void*, wl_registry*, uint32_t){}

static const wl_registry_listener registryListener = { registryGlobal, registryGlobalRemove };

// ===== Configuration result events =====
static void configSucceeded(void *data, zwlr_output_configuration_v1*){ static_cast<WaylandOutputs*>(data)->applyResult = 1; }
static void configFailed(void *data, zwlr_output_configuration_v1*){ static_cast<WaylandOutputs*>(data)->applyResult = 2; }
static void configCancelled(void *data, zwlr_output_configuration_v1*){ static_cast<WaylandOutputs*>(data)->applyResult = 3; }

static const zwlr_output_configuration_v1_listener configListener = { configSucceeded, configFailed, configCancelled };

// ===== WaylandOutputs =====
WaylandOutputs::WaylandOutputs(){
  display = wl_display_connect(nullptr);
  if(display == nullptr){
    qWarning() << "lumina-xconfig: no Wayland compositor found";
    return;
  }
  registry = wl_display_get_registry(display);
  wl_registry_add_listener(registry, &registryListener, this);
  wl_display_roundtrip(display); //the list of globals
  if(manager == nullptr){
    qWarning() << "lumina-xconfig: the compositor does not offer the wlr-output-management protocol";
    return;
  }
  //The compositor sends every monitor and then "done"
  while(!gotDone && wl_display_dispatch(display) != -1){}
}

WaylandOutputs::~WaylandOutputs(){
  for(int i=0; i<heads.length(); i++){
    for(int m=0; m<heads[i]->modes.length(); m++){
      zwlr_output_mode_v1_destroy(heads[i]->modes[m]->handle);
      delete heads[i]->modes[m];
    }
    zwlr_output_head_v1_destroy(heads[i]->handle);
    delete heads[i];
  }
  if(manager != nullptr){ zwlr_output_manager_v1_destroy(manager); }
  if(registry != nullptr){ wl_registry_destroy(registry); }
  if(display != nullptr){ wl_display_disconnect(display); }
}

bool WaylandOutputs::isValid(){
  return (manager != nullptr && gotDone);
}

QList<ScreenInfo> WaylandOutputs::screens(){
  QList<ScreenInfo> list;
  for(int i=0; i<heads.length(); i++){
    OutputHead *head = heads[i];
    ScreenInfo screen;
    screen.ID = head->name;
    screen.isavailable = true;
    screen.isactive = head->enabled;
    screen.rotation = rotationFromTransform(head->transform);
    screen.scale = head->scale;
    //The list of sizes: one entry per size (largest first), "+" marks the recommended one
    QList<QSize> sizes;
    QList<QSize> preferredSizes;
    for(int m=0; m<head->modes.length(); m++){
      OutputMode *mode = head->modes[m];
      QSize size(mode->width, mode->height);
      if(!sizes.contains(size)){ sizes << size; }
      if(mode->preferred){ preferredSizes << size; }
      if(mode->handle == head->currentMode && head->enabled){ screen.geom = QRect(QPoint(head->x, head->y), size); }
    }
    std::sort(sizes.begin(), sizes.end(), [](const QSize &a, const QSize &b){
      if(a.width() != b.width()){ return a.width() > b.width(); }
      return a.height() > b.height();
    });
    for(int s=0; s<sizes.length(); s++){
      QString text = QString::number(sizes[s].width())+"x"+QString::number(sizes[s].height());
      if(preferredSizes.contains(sizes[s])){ text.append(" +"); }
      screen.resList << text;
    }
    list << screen;
  }
  return list;
}

OutputMode* WaylandOutputs::findMode(OutputHead *head, QSize size){
  OutputMode *best = nullptr;
  for(int m=0; m<head->modes.length(); m++){
    OutputMode *mode = head->modes[m];
    if(size.isEmpty()){
      //No size asked for: the recommended mode (or the first one when none is marked)
      if(mode->preferred){ return mode; }
      if(best == nullptr){ best = mode; }
    }else if(mode->width == size.width() && mode->height == size.height()){
      if(best == nullptr || mode->refresh > best->refresh){ best = mode; }
    }
  }
  return best;
}

bool WaylandOutputs::apply(QList<ScreenInfo> screens){
  if(!isValid()){ return false; }
  zwlr_output_configuration_v1 *config = zwlr_output_manager_v1_create_configuration(manager, serial);
  zwlr_output_configuration_v1_add_listener(config, &configListener, this);
  QList<zwlr_output_configuration_head_v1*> configHeads;
  //The protocol wants every monitor listed, also the ones that do not change
  for(int i=0; i<heads.length(); i++){
    OutputHead *head = heads[i];
    int index = -1;
    for(int s=0; s<screens.length() && index<0; s++){
      if(screens[s].ID == head->name){ index = s; }
    }
    bool enable = head->enabled;
    if(index >= 0){
      // applyChange: [<=0: keep, 1: switch off, 2: switch on]
      enable = (screens[index].applyChange == 2) || (screens[index].isactive && screens[index].applyChange != 1);
    }
    if(!enable){
      zwlr_output_configuration_v1_disable_head(config, head->handle);
      continue;
    }
    //Anything not set here keeps its current value (scale for example)
    zwlr_output_configuration_head_v1 *configHead = zwlr_output_configuration_v1_enable_head(config, head->handle);
    configHeads << configHead;
    if(index < 0){ continue; }
    OutputMode *mode = findMode(head, screens[index].geom.size());
    if(mode == nullptr){ mode = findMode(head, QSize()); } //unknown size: use the recommended mode
    if(mode != nullptr){ zwlr_output_configuration_head_v1_set_mode(configHead, mode->handle); }
    zwlr_output_configuration_head_v1_set_position(configHead, screens[index].geom.x(), screens[index].geom.y());
    if(rotationFromTransform(head->transform) != screens[index].rotation){
      zwlr_output_configuration_head_v1_set_transform(configHead, transformFromRotation(screens[index].rotation));
    }
  }
  applyResult = 0;
  zwlr_output_configuration_v1_apply(config);
  //Wait for the answer. No timeout: a mode switch can be slow on some hardware.
  while(applyResult == 0 && wl_display_dispatch(display) != -1){}
  for(int i=0; i<configHeads.length(); i++){ zwlr_output_configuration_head_v1_destroy(configHeads[i]); }
  zwlr_output_configuration_v1_destroy(config);
  if(applyResult != 1){ qWarning() << "lumina-xconfig: the compositor refused the monitor layout"; }
  return (applyResult == 1);
}
