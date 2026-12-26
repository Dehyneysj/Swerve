/*
 * Swerve -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Swerve Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "server/ClientProxy1_8.h"

//! Proxy for client implementing protocol version 1.9
/*!
Version 1.9 lets a client send the keys typed on its own keyboard, using the
same messages the server uses to send keys to a client.
*/
class ClientProxy1_9 : public ClientProxy1_8
{
public:
  using ClientProxy1_8::ClientProxy1_8;
  ~ClientProxy1_9() override = default;

protected:
  bool parseMessage(const uint8_t *code) override;
};
