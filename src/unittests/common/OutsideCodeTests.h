/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Swerve Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include <QTest>

class OutsideCodeTests : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void environment();
  void arguments_data();
  void arguments();
};
