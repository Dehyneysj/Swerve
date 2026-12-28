/*
 * Swerve -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Swerve Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <string>

class IClipboard;

//! Converts clipboard images so they cross the network as PNG, not raw pixels
namespace deskflow::clipboard {

//! Convert a DIB (a BMP without its file header) to PNG. Empty if it can't be read.
std::string dibToPng(const std::string &dib);

//! Convert a PNG to a 32-bit DIB. Empty if it can't be read or is unreasonably large.
/*!
Transparent areas become white, because programs that ask for a DIB mostly
ignore transparency. The PNG itself is kept for programs that support it.
*/
std::string pngToDib(const std::string &png);

//! Replace the raw image in marshalled clipboard data with a PNG
std::string pack(const std::string &marshalled);

//! Load received clipboard data, adding the raw image that a PNG stands for
void unpack(IClipboard *clipboard, const std::string &packed);

} // namespace deskflow::clipboard
