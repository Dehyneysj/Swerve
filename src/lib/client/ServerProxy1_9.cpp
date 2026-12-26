/*
 * Swerve -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Swerve Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "client/ServerProxy1_9.h"

#include "deskflow/ProtocolUtil.h"

void ServerProxy1_9::sendKeyDown(KeyID id, KeyModifierMask mask, KeyButton button, const std::string &lang)
{
  ProtocolUtil::writef(getStream(), kMsgDKeyDown, id, mask, button, &lang);
}

void ServerProxy1_9::sendKeyRepeat(
    KeyID id, KeyModifierMask mask, int32_t count, KeyButton button, const std::string &lang
)
{
  ProtocolUtil::writef(getStream(), kMsgDKeyRepeat, id, mask, count, button, &lang);
}

void ServerProxy1_9::sendKeyUp(KeyID id, KeyModifierMask mask, KeyButton button)
{
  ProtocolUtil::writef(getStream(), kMsgDKeyUp, id, mask, button);
}

void ServerProxy1_9::setContactHandler(std::function<void()> handler)
{
  m_contactHandler = std::move(handler);
}

ServerProxy::ConnectionResult ServerProxy1_9::parseMessage(const uint8_t *code)
{
  if (m_contactHandler) {
    m_contactHandler();
  }
  return ServerProxy1_8::parseMessage(code);
}
