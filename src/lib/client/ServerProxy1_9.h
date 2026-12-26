/*
 * Swerve -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Swerve Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "client/ServerProxy1_8.h"

#include <functional>

//! Proxy for server implementing protocol version 1.9
/*!
Version 1.9 lets a client send the keys typed on its own keyboard, using the
same messages the server uses to send keys to a client.
*/
class ServerProxy1_9 : public ServerProxy1_8
{
public:
  using ServerProxy1_8::ServerProxy1_8;
  ~ServerProxy1_9() override = default;

  void sendKeyDown(KeyID id, KeyModifierMask mask, KeyButton button, const std::string &lang);
  void sendKeyRepeat(KeyID id, KeyModifierMask mask, int32_t count, KeyButton button, const std::string &lang);
  void sendKeyUp(KeyID id, KeyModifierMask mask, KeyButton button);

  //! Called for every message from the server, as proof that it is still there
  void setContactHandler(std::function<void()> handler);

protected:
  ConnectionResult parseMessage(const uint8_t *code) override;

private:
  std::function<void()> m_contactHandler;
};
