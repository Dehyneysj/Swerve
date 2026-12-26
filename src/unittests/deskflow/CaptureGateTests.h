/*
 * Swerve -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Swerve Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QObject>

class CaptureGateTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void notConnected_staysLocal();
  void pointerHere_staysLocal();
  void pointerAway_goesRemote();
  void neverHeardFromServer_staysLocal();
  void reconnect_pointerStartsAway();
  void keyUp_followsItsKeyDown();
  void repeat_followsItsFirstPress();
  void contactLost_staysLocalUntilHeardAgain();
  void contactLost_releasesHeldKeys();
  void fiveEscapes_takeTheKeyboardBack();
  void escapesThatDoNotCount_changeNothing_data();
  void escapesThatDoNotCount_changeNothing();
  void pointerReturns_releasesHeldKeysOnce();
  void disconnect_forgetsHeldKeys();
};
