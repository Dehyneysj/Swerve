/*
 * Swerve -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Swerve Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/ClipboardSender.h"

#include "base/Log.h"
#include "deskflow/ClipboardImage.h"
#include "deskflow/StreamChunker.h"

#include <algorithm>
#include <exception>

ClipboardSender::ClipboardSender(IEventQueue *events, void *eventTarget)
    : m_events(events),
      m_eventTarget(eventTarget),
      m_thread([this] { run(); })
{
}

ClipboardSender::~ClipboardSender()
{
  {
    std::scoped_lock lock{m_mutex};
    m_stop = true;
  }
  m_wake.notify_one();
  m_thread.join();
}

void ClipboardSender::send(ClipboardID id, uint32_t sequence, std::string marshalled, size_t maxBytes)
{
  {
    std::scoped_lock lock{m_mutex};
    ++m_generation[id];
    m_jobs[id] = Job{sequence, std::move(marshalled), maxBytes};
  }
  m_wake.notify_one();
}

void ClipboardSender::cancel(ClipboardID id)
{
  std::scoped_lock lock{m_mutex};
  ++m_generation[id];
  m_jobs[id].reset();
}

void ClipboardSender::run()
{
  std::unique_lock lock{m_mutex};
  while (true) {
    auto next = m_jobs.end();
    m_wake.wait(lock, [&] {
      next = std::ranges::find_if(m_jobs, [](const auto &job) { return job.has_value(); });
      return m_stop || next != m_jobs.end();
    });
    if (m_stop) {
      return;
    }

    const auto id = static_cast<ClipboardID>(next - m_jobs.begin());
    const auto generation = m_generation[id];
    const auto job = std::move(**next);
    next->reset();

    lock.unlock();
    std::string packed;
    try {
      packed = deskflow::clipboard::pack(job.data);
    } catch (const std::exception &e) {
      LOG_WARN("not sending clipboard, could not prepare it: %s", e.what());
    }
    lock.lock();

    if (m_stop) {
      return;
    }
    if (packed.empty() || generation != m_generation[id]) {
      continue;
    }
    if (packed.size() > job.maxBytes) {
      LOG_WARN("not sending clipboard, size %zu KB is over the limit of %zu KB", packed.size() / 1024, job.maxBytes / 1024);
      continue;
    }
    LOG_INFO("sending clipboard %d, size: %zu KB", id, packed.size() / 1024);
    // Queued while locked, so two clipboards are never mixed together.
    StreamChunker::sendClipboard(packed, packed.size(), id, job.sequence, m_events, m_eventTarget);
  }
}
