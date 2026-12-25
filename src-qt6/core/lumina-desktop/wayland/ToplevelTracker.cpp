//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#include "ToplevelTracker.h"

#include <cstring>
#include <wayland-client.h>
#include "wlr-foreign-toplevel-management-unstable-v1-client-protocol.h"

// Highest protocol version this code was written against
static const uint32_t supportedVersion = 3;

// ---- window listener ----
static void handleTitle(void *data, zwlr_foreign_toplevel_handle_v1 *, const char *title){
  static_cast<ToplevelWindow*>(data)->title = QString::fromUtf8(title);
}

static void handleAppId(void *data, zwlr_foreign_toplevel_handle_v1 *, const char *appId){
  static_cast<ToplevelWindow*>(data)->appId = QString::fromUtf8(appId);
}

static void handleOutputEnter(void *, zwlr_foreign_toplevel_handle_v1 *, wl_output *){
}

static void handleOutputLeave(void *, zwlr_foreign_toplevel_handle_v1 *, wl_output *){
}

static void handleState(void *data, zwlr_foreign_toplevel_handle_v1 *, wl_array *states){
  ToplevelWindow *window = static_cast<ToplevelWindow*>(data);
  window->maximized = false;
  window->minimized = false;
  window->activated = false;
  window->fullscreen = false;
  const uint32_t *values = static_cast<const uint32_t*>(states->data);
  size_t count = states->size / sizeof(uint32_t);
  for(size_t index = 0; index < count; index++){
    switch(values[index]){
      case ZWLR_FOREIGN_TOPLEVEL_HANDLE_V1_STATE_MAXIMIZED: window->maximized = true; break;
      case ZWLR_FOREIGN_TOPLEVEL_HANDLE_V1_STATE_MINIMIZED: window->minimized = true; break;
      case ZWLR_FOREIGN_TOPLEVEL_HANDLE_V1_STATE_ACTIVATED: window->activated = true; break;
      case ZWLR_FOREIGN_TOPLEVEL_HANDLE_V1_STATE_FULLSCREEN: window->fullscreen = true; break;
      default: break;
    }
  }
}

static void handleDone(void *data, zwlr_foreign_toplevel_handle_v1 *){
  // All changes since the last "done" belong together
  ToplevelWindow *window = static_cast<ToplevelWindow*>(data);
  window->tracker->windowUpdated(window);
}

static void handleClosed(void *data, zwlr_foreign_toplevel_handle_v1 *){
  ToplevelWindow *window = static_cast<ToplevelWindow*>(data);
  window->tracker->removeWindow(window);
}

static void handleParent(void *data, zwlr_foreign_toplevel_handle_v1 *, zwlr_foreign_toplevel_handle_v1 *parent){
  static_cast<ToplevelWindow*>(data)->hasParent = (parent != nullptr);
}

static const zwlr_foreign_toplevel_handle_v1_listener windowListener = {
  handleTitle, handleAppId, handleOutputEnter, handleOutputLeave, handleState, handleDone, handleClosed, handleParent
};

// ---- manager listener ----
static void handleToplevel(void *data, zwlr_foreign_toplevel_manager_v1 *, zwlr_foreign_toplevel_handle_v1 *handle){
  static_cast<ToplevelTracker*>(data)->addWindow(handle);
}

static void handleFinished(void *data, zwlr_foreign_toplevel_manager_v1 *){
  static_cast<ToplevelTracker*>(data)->managerFinished();
}

static const zwlr_foreign_toplevel_manager_v1_listener managerListener = { handleToplevel, handleFinished };

// ---- ToplevelTracker ----
ToplevelTracker::ToplevelTracker(QObject *parent) : QObject(parent){
}

bool ToplevelTracker::bindGlobal(wl_registry *registry, uint32_t name, const char *interface, uint32_t version){
  if(strcmp(interface, zwlr_foreign_toplevel_manager_v1_interface.name) != 0){ return false; }
  uint32_t useVersion = qMin(version, supportedVersion);
  manager = static_cast<zwlr_foreign_toplevel_manager_v1*>(
      wl_registry_bind(registry, name, &zwlr_foreign_toplevel_manager_v1_interface, useVersion) );
  zwlr_foreign_toplevel_manager_v1_add_listener(manager, &managerListener, this);
  emit message(QString("foreign-toplevel: bound version %1").arg(useVersion));
  return true;
}

void ToplevelTracker::addWindow(zwlr_foreign_toplevel_handle_v1 *handle){
  ToplevelWindow *window = new ToplevelWindow();
  window->tracker = this;
  window->handle = handle;
  windowList << window;
  zwlr_foreign_toplevel_handle_v1_add_listener(handle, &windowListener, window);
  // Title and state follow in later events. windowUpdated() reports them.
}

void ToplevelTracker::removeWindow(ToplevelWindow *window){
  emit message(QString("window closed: \"%1\" (%2)").arg(window->title, window->appId));
  windowList.removeAll(window);
  zwlr_foreign_toplevel_handle_v1_destroy(window->handle);
  delete window;
  emit windowsChanged();
}

void ToplevelTracker::windowUpdated(ToplevelWindow *window){
  QStringList states;
  if(window->activated){ states << "active"; }
  if(window->maximized){ states << "maximized"; }
  if(window->minimized){ states << "minimized"; }
  if(window->fullscreen){ states << "fullscreen"; }
  if(window->hasParent){ states << "has-parent"; }
  emit message(QString("window: \"%1\" (%2) [%3]").arg(window->title, window->appId, states.join(", ")));
  emit windowsChanged();
}

void ToplevelTracker::managerFinished(){
  emit message("foreign-toplevel: the compositor ended the window list");
  zwlr_foreign_toplevel_manager_v1_destroy(manager);
  manager = nullptr;
}

void ToplevelTracker::activate(ToplevelWindow *window, wl_seat *seat){
  zwlr_foreign_toplevel_handle_v1_activate(window->handle, seat);
}

void ToplevelTracker::setMinimized(ToplevelWindow *window, bool minimized){
  if(minimized){ zwlr_foreign_toplevel_handle_v1_set_minimized(window->handle); }
  else{ zwlr_foreign_toplevel_handle_v1_unset_minimized(window->handle); }
}

void ToplevelTracker::setMaximized(ToplevelWindow *window, bool maximized){
  if(maximized){ zwlr_foreign_toplevel_handle_v1_set_maximized(window->handle); }
  else{ zwlr_foreign_toplevel_handle_v1_unset_maximized(window->handle); }
}

void ToplevelTracker::close(ToplevelWindow *window){
  zwlr_foreign_toplevel_handle_v1_close(window->handle);
}
