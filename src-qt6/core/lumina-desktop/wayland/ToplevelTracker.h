//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
//  Client for wlr-foreign-toplevel-management: the list of windows,
//  their state, and the actions a task manager needs.
//===========================================
#ifndef LUMINA_TOPLEVEL_TRACKER_H
#define LUMINA_TOPLEVEL_TRACKER_H

#include <QObject>
#include <QList>
#include <QString>

struct wl_registry;
struct wl_seat;
struct zwlr_foreign_toplevel_manager_v1;
struct zwlr_foreign_toplevel_handle_v1;
class ToplevelTracker;

struct ToplevelWindow {
  ToplevelTracker *tracker = nullptr;
  zwlr_foreign_toplevel_handle_v1 *handle = nullptr;
  QString title;
  QString appId;
  bool maximized = false;
  bool minimized = false;
  bool activated = false;
  bool fullscreen = false;
  bool hasParent = false;
};

class ToplevelTracker : public QObject {
  Q_OBJECT
public:
  explicit ToplevelTracker(QObject *parent = nullptr);

  // Called for every registry global. Returns true when this class took it.
  bool bindGlobal(wl_registry *registry, uint32_t name, const char *interface, uint32_t version);
  bool isAvailable() const { return manager != nullptr; }

  QList<ToplevelWindow*> windows() const { return windowList; }

  void activate(ToplevelWindow *window, wl_seat *seat);
  void setMinimized(ToplevelWindow *window, bool minimized);
  void setMaximized(ToplevelWindow *window, bool maximized);
  void close(ToplevelWindow *window);

  // Used by the protocol listeners
  void addWindow(zwlr_foreign_toplevel_handle_v1 *handle);
  void removeWindow(ToplevelWindow *window);
  void windowUpdated(ToplevelWindow *window);
  void managerFinished();

signals:
  void windowsChanged();
  void message(const QString &text);

private:
  zwlr_foreign_toplevel_manager_v1 *manager = nullptr;
  QList<ToplevelWindow*> windowList;
};

#endif
