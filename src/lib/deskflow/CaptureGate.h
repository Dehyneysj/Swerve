/*
 * Swerve -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Swerve Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/KeyTypes.h"

#include <deque>
#include <map>
#include <mutex>
#include <vector>

//! Decides whether a key typed on a client's own keyboard stays or is sent away
/*!
Keys go to the server while it is reachable and the pointer is on another
computer. Anything doubtful keeps the keyboard local, so a lost connection can
never leave this computer without its keyboard.

Safe to use from several threads: the Mac reports keys on a thread of its own.
*/
class CaptureGate
{
public:
  enum class Route
  {
    Local, //!< let this computer have the key
    Remote //!< hide the key from this computer and send it to the server
  };

  //! Seconds without a message from the server before keys stay here
  static constexpr double kContactLost = 2.5;
  //! Pressing Escape this many times within this many seconds takes the keyboard back
  static constexpr size_t kEscapePresses = 5;
  static constexpr double kEscapeWindow = 2.0;

  //! Seconds on a clock that never jumps, for every \c now below
  static double clock();

  //! Set once the server has accepted us; the pointer then starts on another computer
  void setConnected(bool connected);
  void setPointerHere(bool here);
  void heardFromServer(double now);

  //! A repeat always goes where its first press went
  Route keyDown(KeyButton button, bool isEscape, bool isRepeat, double now);
  //! A release always goes where its press went
  Route keyUp(KeyButton button);

  bool isCapturing(double now) const;

  //! Keys the server still holds but should not any more, each reported once
  std::vector<KeyButton> takeReleases(double now);

private:
  struct Key
  {
    Route route = Route::Local;
    bool released = false; //!< already reported by takeReleases()
  };

  bool capturing(double now) const;

  mutable std::mutex m_mutex;
  bool m_connected = false;
  bool m_pointerHere = false;
  bool m_takenBack = false;
  double m_lastHeard = -kContactLost;
  std::map<KeyButton, Key> m_keysDown;
  std::deque<double> m_escapes;
};
