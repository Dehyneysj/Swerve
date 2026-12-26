/*
 * Swerve -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Swerve Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "base/Log.h"

#include <QObject>

class KeyCaptureTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void initTestCase();
  void capturedKeys_areSentToServer();
  void encryptedConnection_startsCapture();
  void unencryptedConnection_keepsKeyboardLocal();
  void capture_startsAndStopsWithTheConnection();
  void serverMessages_keepCaptureAlive();
  void pointerReturns_heldKeysAreReleased();

private:
  Log m_log;
};
