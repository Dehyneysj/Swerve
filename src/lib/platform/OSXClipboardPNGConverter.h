/*
 * Swerve -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Swerve Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "platform/OSXClipboard.h"

//! The pasteboard's own PNG type, which keeps transparency
class OSXClipboardPNGConverter : public IOSXClipboardConverter
{
public:
  OSXClipboardPNGConverter() = default;
  ~OSXClipboardPNGConverter() override = default;

  // IOSXClipboardConverter overrides
  IClipboard::Format getFormat() const override;
  CFStringRef getOSXFormat() const override;
  std::string fromIClipboard(const std::string &) const override;
  std::string toIClipboard(const std::string &) const override;
};
