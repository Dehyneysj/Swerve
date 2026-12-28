/*
 * Swerve -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Swerve Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/ClipboardTypes.h"

#include <array>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <optional>
#include <string>
#include <thread>

class IEventQueue;

//! Prepares clipboard data on its own thread, so a large image can't delay input
/*!
Only the newest data for each clipboard is sent: an image still being converted
is dropped when something else is copied.
*/
class ClipboardSender
{
public:
  ClipboardSender(IEventQueue *events, void *eventTarget);
  ~ClipboardSender();
  ClipboardSender(const ClipboardSender &) = delete;
  ClipboardSender &operator=(const ClipboardSender &) = delete;

  void send(ClipboardID id, uint32_t sequence, std::string marshalled, size_t maxBytes);

  //! Drop data for a clipboard that is not on its way yet
  void cancel(ClipboardID id);

private:
  struct Job
  {
    uint32_t sequence = 0;
    std::string data;
    size_t maxBytes = 0;
  };

  void run();

  IEventQueue *m_events;
  void *m_eventTarget;
  std::mutex m_mutex;
  std::condition_variable m_wake;
  std::array<std::optional<Job>, kClipboardEnd> m_jobs;
  std::array<uint64_t, kClipboardEnd> m_generation{};
  bool m_stop = false;
  std::thread m_thread;
};
