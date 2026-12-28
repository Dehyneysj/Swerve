/*
 * Swerve -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Swerve Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "base/Log.h"

#include <QTest>

class ClipboardImageTests : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void opaqueImageSurvives();
  void transparencySurvives();
  void unusedAlphaIsOpaque();
  void malformedMacImageIsRead();
  void smallBitDepthIsRead();
  void damagedImagesAreRejected();
  void transparentAreasBecomeWhiteInDib();
  void packReplacesRawImage();
  void packKeepsOriginalPng();
  void packLeavesTextAlone();
  void screenshotFitsOldLimit();
  void speed4k();
  void senderDropsOlderData();
  void senderRespectsLimit();

private:
  Log m_log;
};
