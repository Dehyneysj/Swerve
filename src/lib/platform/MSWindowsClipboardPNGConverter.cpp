/*
 * Swerve -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Swerve Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "platform/MSWindowsClipboardPNGConverter.h"

IClipboard::Format MSWindowsClipboardPNGConverter::getFormat() const
{
  return IClipboard::Format::PNG;
}

UINT MSWindowsClipboardPNGConverter::getWin32Format() const
{
  static const UINT format = RegisterClipboardFormat(TEXT("PNG"));
  return format;
}

HANDLE MSWindowsClipboardPNGConverter::fromIClipboard(const std::string &data) const
{
  HGLOBAL handle = GlobalAlloc(GMEM_MOVEABLE, data.size());
  if (handle == nullptr) {
    return nullptr;
  }
  void *target = GlobalLock(handle);
  if (target == nullptr) {
    GlobalFree(handle);
    return nullptr;
  }
  memcpy(target, data.data(), data.size());
  GlobalUnlock(handle);
  return handle;
}

std::string MSWindowsClipboardPNGConverter::toIClipboard(HANDLE data) const
{
  const auto *source = static_cast<const char *>(GlobalLock(data));
  if (source == nullptr) {
    return {};
  }
  std::string png(source, GlobalSize(data));
  GlobalUnlock(data);

  if (!png.starts_with("\x89PNG\r\n\x1a\n")) {
    return {};
  }
  // Windows may round the size up, so drop anything after the PNG's last chunk.
  if (const auto end = png.rfind("IEND"); end != std::string::npos && end + 8 <= png.size()) {
    png.resize(end + 8);
  }
  return png;
}
