//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
//  Client for ext-workspace-v1: the standard workspace protocol.
//  Wayfire offers it from 0.12 on. It is not present in Wayfire 0.11.
//===========================================
#ifndef LUMINA_WORKSPACE_TRACKER_H
#define LUMINA_WORKSPACE_TRACKER_H

#include <QObject>
#include <QList>
#include <QString>

struct wl_registry;
struct ext_workspace_manager_v1;
struct ext_workspace_handle_v1;
struct ext_workspace_group_handle_v1;
class WorkspaceTracker;

struct Workspace {
  WorkspaceTracker *tracker = nullptr;
  ext_workspace_handle_v1 *handle = nullptr;
  ext_workspace_group_handle_v1 *group = nullptr; //the group (one per output in Wayfire) it belongs to
  QString id;
  QString name;
  QList<int> coordinates;
  bool active = false;
  bool urgent = false;
  bool hidden = false;
  bool canActivate = false;
};

class WorkspaceTracker : public QObject {
  Q_OBJECT
public:
  explicit WorkspaceTracker(QObject *parent = nullptr);

  // Called for every registry global. Returns true when this class took it.
  bool bindGlobal(wl_registry *registry, uint32_t name, const char *interface, uint32_t version);
  bool isAvailable() const { return manager != nullptr; }

  QList<Workspace*> workspaces() const { return workspaceList; }
  // The workspaces of the first group, row by row through the grid (by y, then by x)
  QList<Workspace*> orderedWorkspaces() const;
  void activate(Workspace *workspace);

  // Used by the protocol listeners
  void addWorkspace(ext_workspace_handle_v1 *handle);
  void removeWorkspace(Workspace *workspace);
  void addGroup(ext_workspace_group_handle_v1 *handle);
  void removeGroup(ext_workspace_group_handle_v1 *handle);
  void workspaceEnteredGroup(ext_workspace_group_handle_v1 *group, ext_workspace_handle_v1 *handle);
  void allDone();
  void managerFinished();
  void report(const QString &text);

signals:
  void workspacesChanged();
  void message(const QString &text);

private:
  ext_workspace_manager_v1 *manager = nullptr;
  QList<Workspace*> workspaceList;
  ext_workspace_group_handle_v1 *firstGroup = nullptr;
  int groupCount = 0;
};

#endif
