/*
 * Swerve -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Swerve Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QObject>

#include <functional>
#include <memory>

//! Finds, verifies and installs new versions, using WinSparkle or Sparkle
class Updater : public QObject
{
  Q_OBJECT
public:
  explicit Updater(QObject *parent = nullptr);
  ~Updater() override;

  //! False for copies that can't replace themselves, such as the portable version
  static bool isSupported();

  //! Start checking. Call once the main window is showing.
  void start(bool automaticChecks);
  void setAutomaticChecks(bool enabled);

  //! Check now, and tell the user the result even if there is nothing new
  void checkNow();

Q_SIGNALS:
  //! A verified update is ready to install, so the app must save its state and quit
  void quitRequested();

private:
  struct Private;
  std::unique_ptr<Private> d;
};
