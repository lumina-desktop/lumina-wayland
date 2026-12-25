//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#include "IdleTracker.h"

#include <cstring>
#include <wayland-client.h>
#include "ext-idle-notify-v1-client-protocol.h"

// ---- notification listener ----
static void handleIdled(void *data, ext_idle_notification_v1 *){
  static_cast<IdleTracker*>(data)->reportIdle();
}

static void handleResumed(void *data, ext_idle_notification_v1 *){
  static_cast<IdleTracker*>(data)->reportResumed();
}

static const ext_idle_notification_v1_listener notificationListener = { handleIdled, handleResumed };

// ---- IdleTracker ----
IdleTracker::IdleTracker(QObject *parent) : QObject(parent){
}

IdleTracker::~IdleTracker(){
  if(notification != nullptr){ ext_idle_notification_v1_destroy(notification); }
  if(notifier != nullptr){ ext_idle_notifier_v1_destroy(notifier); }
}

bool IdleTracker::bindGlobal(wl_registry *registry, uint32_t name, const char *interface, uint32_t version){
  Q_UNUSED(version);
  if(strcmp(interface, ext_idle_notifier_v1_interface.name) != 0){ return false; }
  //Version 1 is enough: it has the notification which respects idle inhibitors
  notifier = static_cast<ext_idle_notifier_v1*>(
      wl_registry_bind(registry, name, &ext_idle_notifier_v1_interface, 1) );
  createNotification(); //in case a timeout was set before the protocol was announced
  return true;
}

void IdleTracker::setTimeout(int timeoutSeconds, wl_seat *inputSeat){
  seconds = timeoutSeconds;
  seat = inputSeat;
  createNotification();
}

void IdleTracker::createNotification(){
  //A notification has a fixed timeout: replace the old one
  if(notification != nullptr){
    ext_idle_notification_v1_destroy(notification);
    notification = nullptr;
  }
  if(notifier == nullptr || seat == nullptr || seconds <= 0){ return; }
  notification = ext_idle_notifier_v1_get_idle_notification(notifier, uint32_t(seconds) * 1000, seat);
  ext_idle_notification_v1_add_listener(notification, &notificationListener, this);
}

void IdleTracker::reportIdle(){
  emit idle();
}

void IdleTracker::reportResumed(){
  emit resumed();
}
