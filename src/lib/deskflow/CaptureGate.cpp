/*
 * Swerve -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Swerve Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/CaptureGate.h"

#include <chrono>

double CaptureGate::clock()
{
  return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

void CaptureGate::setConnected(bool connected)
{
  std::scoped_lock lock(m_mutex);
  m_connected = connected;
  m_pointerHere = false;
  if (!connected) {
    // the server lets go of our keys by itself when the connection ends
    for (auto &[button, key] : m_keysDown) {
      key.released = true;
    }
  }
}

void CaptureGate::setPointerHere(bool here)
{
  std::scoped_lock lock(m_mutex);
  m_pointerHere = here;
  if (here) {
    m_takenBack = false;
    m_escapes.clear();
  }
}

void CaptureGate::heardFromServer(double now)
{
  std::scoped_lock lock(m_mutex);
  m_lastHeard = now;
}

CaptureGate::Route CaptureGate::keyDown(KeyButton button, bool isEscape, bool isRepeat, double now)
{
  std::scoped_lock lock(m_mutex);

  if (isRepeat) {
    if (const auto key = m_keysDown.find(button); key != m_keysDown.end()) {
      return key->second.route;
    }
  }

  if (isEscape && !isRepeat && capturing(now)) {
    m_escapes.push_back(now);
    while (now - m_escapes.front() > kEscapeWindow) {
      m_escapes.pop_front();
    }
    if (m_escapes.size() >= kEscapePresses) {
      m_escapes.clear();
      m_takenBack = true;
    }
  }

  const auto route = capturing(now) ? Route::Remote : Route::Local;
  m_keysDown[button] = {route, false};
  return route;
}

CaptureGate::Route CaptureGate::keyUp(KeyButton button)
{
  std::scoped_lock lock(m_mutex);
  const auto key = m_keysDown.find(button);
  if (key == m_keysDown.end()) {
    return Route::Local;
  }
  const auto route = key->second.route;
  m_keysDown.erase(key);
  return route;
}

bool CaptureGate::isCapturing(double now) const
{
  std::scoped_lock lock(m_mutex);
  return capturing(now);
}

std::vector<KeyButton> CaptureGate::takeReleases(double now)
{
  std::scoped_lock lock(m_mutex);
  std::vector<KeyButton> buttons;
  if (capturing(now)) {
    return buttons;
  }
  for (auto &[button, key] : m_keysDown) {
    if (key.route == Route::Remote && !key.released) {
      key.released = true;
      buttons.push_back(button);
    }
  }
  return buttons;
}

bool CaptureGate::capturing(double now) const
{
  return m_connected && !m_pointerHere && !m_takenBack && now - m_lastHeard < kContactLost;
}
