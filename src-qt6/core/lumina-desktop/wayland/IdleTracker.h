//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
//  Client for ext-idle-notify-v1: tells when the user has given no input
//  for a chosen time, and when input returns.
//  Programs which ask the compositor not to go idle (video players) hold
//  the notification back.
//===========================================
#ifndef LUMINA_IDLE_TRACKER_H
#define LUMINA_IDLE_TRACKER_H

#include <QObject>

struct wl_registry;
struct wl_seat;
struct ext_idle_notifier_v1;
struct ext_idle_notification_v1;

class IdleTracker : public QObject {
  Q_OBJECT
public:
  explicit IdleTracker(QObject *parent = nullptr);
  ~IdleTracker() override;

  // Called for every registry global. Returns true when this class took it.
  bool bindGlobal(wl_registry *registry, uint32_t name, const char *interface, uint32_t version);
  bool isAvailable() const { return notifier != nullptr; }

  // Report after this much time without input. 0 stops the reports.
  // May be called before the compositor has announced the protocol.
  void setTimeout(int timeoutSeconds, wl_seat *inputSeat);

  // Used by the protocol listener
  void reportIdle();
  void reportResumed();

signals:
  void idle();
  void resumed();

private:
  void createNotification();

  ext_idle_notifier_v1 *notifier = nullptr;
  ext_idle_notification_v1 *notification = nullptr;
  wl_seat *seat = nullptr;
  int seconds = 0;
};

#endif
