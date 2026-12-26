/*
 * Swerve -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Swerve Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "base/Log.h"

#include <QObject>

//! Keys typed on a client's own keyboard and sent to the server
class RemoteKeyTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void initTestCase();
  void pointerOnServer_keysAreTypedThere();
  void pointerOnSender_keysAreDropped();
  void pointerOnOtherClient_keysAreForwarded();
  void keyNeverPressed_upAndRepeatAreIgnored();
  void senderDisconnects_heldKeysAreReleased();
  void screenChanges_heldKeysAreReleasedOnOldScreen();
  void targetDisconnects_laterKeyUpIsIgnored();
  void version1_8Client_keysAreRejected();
  void serversOwnKeys_areNotDoubled();
  void unverifiedConnection_keysAreDropped();
  void differentVersion_isRefused_data();
  void differentVersion_isRefused();

private:
  Log m_log;
};
