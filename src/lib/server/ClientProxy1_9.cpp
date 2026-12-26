/*
 * Swerve -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Swerve Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "server/ClientProxy1_9.h"

#include "deskflow/ProtocolUtil.h"
#include "server/Server.h"

#include <cstring>

bool ClientProxy1_9::parseMessage(const uint8_t *code)
{
  uint16_t id = 0;
  uint16_t mask = 0;
  uint16_t count = 0;
  uint16_t button = 0;
  std::string lang;

  if (memcmp(code, kMsgDKeyDown, 4) == 0) {
    if (!ProtocolUtil::readf(getStream(), kMsgDKeyDown + 4, &id, &mask, &button, &lang)) {
      return false;
    }
    getServer()->onRemoteKeyDown(this, id, mask, button, lang);
    return true;
  }
  if (memcmp(code, kMsgDKeyRepeat, 4) == 0) {
    if (!ProtocolUtil::readf(getStream(), kMsgDKeyRepeat + 4, &id, &mask, &count, &button, &lang)) {
      return false;
    }
    getServer()->onRemoteKeyRepeat(this, id, mask, count, button, lang);
    return true;
  }
  if (memcmp(code, kMsgDKeyUp, 4) == 0) {
    if (!ProtocolUtil::readf(getStream(), kMsgDKeyUp + 4, &id, &mask, &button)) {
      return false;
    }
    getServer()->onRemoteKeyUp(this, id, mask, button);
    return true;
  }
  return ClientProxy1_8::parseMessage(code);
}
