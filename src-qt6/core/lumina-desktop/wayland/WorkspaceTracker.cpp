//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#include "WorkspaceTracker.h"

#include <algorithm>
#include <cstring>
#include <wayland-client.h>
#include "ext-workspace-v1-client-protocol.h"

// ---- workspace listener ----
static void handleId(void *data, ext_workspace_handle_v1 *, const char *id){
  static_cast<Workspace*>(data)->id = QString::fromUtf8(id);
}

static void handleName(void *data, ext_workspace_handle_v1 *, const char *name){
  static_cast<Workspace*>(data)->name = QString::fromUtf8(name);
}

static void handleCoordinates(void *data, ext_workspace_handle_v1 *, wl_array *coordinates){
  Workspace *workspace = static_cast<Workspace*>(data);
  workspace->coordinates.clear();
  const uint32_t *values = static_cast<const uint32_t*>(coordinates->data);
  size_t count = coordinates->size / sizeof(uint32_t);
  for(size_t index = 0; index < count; index++){ workspace->coordinates << int(values[index]); }
}

static void handleState(void *data, ext_workspace_handle_v1 *, uint32_t state){
  Workspace *workspace = static_cast<Workspace*>(data);
  workspace->active = (state & EXT_WORKSPACE_HANDLE_V1_STATE_ACTIVE);
  workspace->urgent = (state & EXT_WORKSPACE_HANDLE_V1_STATE_URGENT);
  workspace->hidden = (state & EXT_WORKSPACE_HANDLE_V1_STATE_HIDDEN);
}

static void handleCapabilities(void *data, ext_workspace_handle_v1 *, uint32_t capabilities){
  Workspace *workspace = static_cast<Workspace*>(data);
  workspace->canActivate = (capabilities & EXT_WORKSPACE_HANDLE_V1_WORKSPACE_CAPABILITIES_ACTIVATE);
}

static void handleRemoved(void *data, ext_workspace_handle_v1 *){
  Workspace *workspace = static_cast<Workspace*>(data);
  workspace->tracker->removeWorkspace(workspace);
}

static const ext_workspace_handle_v1_listener workspaceListener = {
  handleId, handleName, handleCoordinates, handleState, handleCapabilities, handleRemoved
};

// ---- group listener ----
// A group is the set of workspaces shown on one or more outputs.
// The probe only reports what the compositor sends for it.
static void groupCapabilities(void *data, ext_workspace_group_handle_v1 *, uint32_t capabilities){
  static_cast<WorkspaceTracker*>(data)->report(QString("ext-workspace: group capabilities %1").arg(capabilities));
}

static void groupOutputEnter(void *data, ext_workspace_group_handle_v1 *, wl_output *){
  static_cast<WorkspaceTracker*>(data)->report("ext-workspace: group is shown on an output");
}

static void groupOutputLeave(void *data, ext_workspace_group_handle_v1 *, wl_output *){
  static_cast<WorkspaceTracker*>(data)->report("ext-workspace: group left an output");
}

static void groupWorkspaceEnter(void *data, ext_workspace_group_handle_v1 *group, ext_workspace_handle_v1 *workspace){
  static_cast<WorkspaceTracker*>(data)->workspaceEnteredGroup(group, workspace);
}

static void groupWorkspaceLeave(void *, ext_workspace_group_handle_v1 *, ext_workspace_handle_v1 *){
}

static void groupRemoved(void *data, ext_workspace_group_handle_v1 *group){
  static_cast<WorkspaceTracker*>(data)->report("ext-workspace: group removed");
  static_cast<WorkspaceTracker*>(data)->removeGroup(group);
  ext_workspace_group_handle_v1_destroy(group);
}

static const ext_workspace_group_handle_v1_listener groupListener = {
  groupCapabilities, groupOutputEnter, groupOutputLeave, groupWorkspaceEnter, groupWorkspaceLeave, groupRemoved
};

// ---- manager listener ----
static void managerGroup(void *data, ext_workspace_manager_v1 *, ext_workspace_group_handle_v1 *group){
  static_cast<WorkspaceTracker*>(data)->addGroup(group);
}

static void managerWorkspace(void *data, ext_workspace_manager_v1 *, ext_workspace_handle_v1 *workspace){
  static_cast<WorkspaceTracker*>(data)->addWorkspace(workspace);
}

static void managerDone(void *data, ext_workspace_manager_v1 *){
  static_cast<WorkspaceTracker*>(data)->allDone();
}

static void managerFinishedEvent(void *data, ext_workspace_manager_v1 *){
  static_cast<WorkspaceTracker*>(data)->managerFinished();
}

static const ext_workspace_manager_v1_listener managerListener = {
  managerGroup, managerWorkspace, managerDone, managerFinishedEvent
};

// ---- WorkspaceTracker ----
WorkspaceTracker::WorkspaceTracker(QObject *parent) : QObject(parent){
}

bool WorkspaceTracker::bindGlobal(wl_registry *registry, uint32_t name, const char *interface, uint32_t version){
  Q_UNUSED(version);
  if(strcmp(interface, ext_workspace_manager_v1_interface.name) != 0){ return false; }
  manager = static_cast<ext_workspace_manager_v1*>(
      wl_registry_bind(registry, name, &ext_workspace_manager_v1_interface, 1) );
  ext_workspace_manager_v1_add_listener(manager, &managerListener, this);
  emit message("ext-workspace: bound version 1");
  return true;
}

void WorkspaceTracker::addGroup(ext_workspace_group_handle_v1 *group){
  groupCount++;
  if(firstGroup == nullptr){ firstGroup = group; }
  ext_workspace_group_handle_v1_add_listener(group, &groupListener, this);
  emit message(QString("ext-workspace: group %1 announced").arg(groupCount));
}

void WorkspaceTracker::removeGroup(ext_workspace_group_handle_v1 *group){
  //The next group to be announced becomes the first one
  if(firstGroup == group){ firstGroup = nullptr; }
  for(Workspace *workspace : workspaceList){
    if(workspace->group == group){ workspace->group = nullptr; }
  }
}

void WorkspaceTracker::workspaceEnteredGroup(ext_workspace_group_handle_v1 *group, ext_workspace_handle_v1 *handle){
  for(Workspace *workspace : workspaceList){
    if(workspace->handle == handle){ workspace->group = group; }
  }
}

QList<Workspace*> WorkspaceTracker::orderedWorkspaces() const {
  QList<Workspace*> ordered;
  for(Workspace *workspace : workspaceList){
    if(firstGroup == nullptr || workspace->group == firstGroup){ ordered << workspace; }
  }
  //Coordinates are (x, y). A workspace without coordinates counts as 0 on that axis.
  std::stable_sort(ordered.begin(), ordered.end(), [](const Workspace *first, const Workspace *second){
    int firstY = first->coordinates.value(1, 0);
    int secondY = second->coordinates.value(1, 0);
    if(firstY != secondY){ return firstY < secondY; }
    return first->coordinates.value(0, 0) < second->coordinates.value(0, 0);
  });
  return ordered;
}

void WorkspaceTracker::addWorkspace(ext_workspace_handle_v1 *handle){
  Workspace *workspace = new Workspace();
  workspace->tracker = this;
  workspace->handle = handle;
  workspaceList << workspace;
  ext_workspace_handle_v1_add_listener(handle, &workspaceListener, workspace);
}

void WorkspaceTracker::removeWorkspace(Workspace *workspace){
  workspaceList.removeAll(workspace);
  ext_workspace_handle_v1_destroy(workspace->handle);
  delete workspace;
}

void WorkspaceTracker::allDone(){
  // The compositor sends "done" after each complete set of changes
  for(const Workspace *workspace : workspaceList){
    QStringList position;
    for(int value : workspace->coordinates){ position << QString::number(value); }
    QStringList states;
    if(workspace->active){ states << "active"; }
    if(workspace->urgent){ states << "urgent"; }
    if(workspace->hidden){ states << "hidden"; }
    emit message(QString("workspace: id \"%1\" name \"%2\" coordinates (%3) [%4]%5")
                 .arg(workspace->id, workspace->name, position.join(","), states.join(", "),
                      workspace->canActivate ? "" : " cannot be activated"));
  }
  emit workspacesChanged();
}

void WorkspaceTracker::managerFinished(){
  emit message("ext-workspace: the compositor ended the workspace list");
  ext_workspace_manager_v1_destroy(manager);
  manager = nullptr;
}

void WorkspaceTracker::report(const QString &text){
  emit message(text);
}

void WorkspaceTracker::activate(Workspace *workspace){
  if(manager == nullptr){ return; }
  ext_workspace_handle_v1_activate(workspace->handle);
  // Requests are applied together when they are committed
  ext_workspace_manager_v1_commit(manager);
}
