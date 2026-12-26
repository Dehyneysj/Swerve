/*
 * Swerve -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Swerve Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <memory>

class CaptureGate;
class EventQueueTimer;
class IEventQueue;
class ServerProxy;
class ServerProxy1_9;

//! Sends keys captured on this client to the server, for as long as it exists
class KeyCapture
{
public:
  //! Starts capturing if this computer and server can do it and the connection is encrypted, else returns nullptr
  /*!
  Without encryption anyone on the network could read what is typed, and a fake
  server could ask for it, so the keyboard then stays on this computer.
  */
  static std::unique_ptr<KeyCapture>
  start(CaptureGate *gate, ServerProxy *server, bool encrypted, void *keyTarget, IEventQueue *events);

  //! \p keyTarget is the event target the computer reports captured keys to
  KeyCapture(CaptureGate &gate, ServerProxy1_9 &server, void *keyTarget, IEventQueue *events);
  KeyCapture(const KeyCapture &) = delete;
  KeyCapture &operator=(const KeyCapture &) = delete;
  ~KeyCapture();

private:
  void sendReleases();

  CaptureGate &m_gate;
  ServerProxy1_9 &m_server;
  void *m_keyTarget;
  IEventQueue *m_events;
  EventQueueTimer *m_releaseTimer = nullptr;
};
