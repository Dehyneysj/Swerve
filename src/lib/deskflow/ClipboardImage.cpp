/*
 * Swerve -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Swerve Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/ClipboardImage.h"

#include "base/Log.h"
#include "deskflow/Clipboard.h"

#include <QBuffer>
#include <QImage>
#include <QImageReader>
#include <QPainter>
#include <QtEndian>

#include <cstdlib>
#include <new>

namespace {

constexpr qint64 kInfoHeaderSize = 40;
constexpr quint32 kBiRgb = 0;
constexpr quint32 kBiBitfields = 3;

// A small PNG can describe an enormous image, so the decoded size is capped too.
constexpr qint64 kMaxPixels = 64LL * 1024 * 1024;
constexpr int kMaxDecodedMegabytes = 256;

// Low compression: about as small for screenshots, and several times faster.
constexpr int kPngQuality = 80;

const uchar *bytes(const std::string &data)
{
  return reinterpret_cast<const uchar *>(data.data());
}

//! Read 32-bit BGRA pixels directly, since the BMP reader drops their transparency
QImage readBgra(const std::string &dib)
{
  const auto *raw = bytes(dib);
  const auto size = static_cast<qint64>(dib.size());
  const qint64 headerSize = qFromLittleEndian<quint32>(raw);
  const qint64 width = qFromLittleEndian<qint32>(raw + 4);
  const qint64 signedHeight = qFromLittleEndian<qint32>(raw + 8);
  const qint64 height = std::abs(signedHeight);
  const auto compression = qFromLittleEndian<quint32>(raw + 16);

  if (qFromLittleEndian<quint16>(raw + 14) != 32 || (compression != kBiRgb && compression != kBiBitfields)) {
    return {};
  }
  if (headerSize < kInfoHeaderSize || width <= 0 || height <= 0 || width > kMaxPixels / height) {
    return {};
  }

  const qint64 pixelBytes = width * height * 4;
  qint64 offset = headerSize;
  if (compression == kBiBitfields) {
    if (size == kInfoHeaderSize + pixelBytes) {
      // macOS can claim a longer header than it sends
      offset = kInfoHeaderSize;
    } else {
      // the masks follow a short header and are inside a long one
      if (size < kInfoHeaderSize + 12 || qFromLittleEndian<quint32>(raw + 40) != 0x00ff0000 ||
          qFromLittleEndian<quint32>(raw + 44) != 0x0000ff00 || qFromLittleEndian<quint32>(raw + 48) != 0x000000ff) {
        return {};
      }
      if (headerSize == kInfoHeaderSize || size == headerSize + 12 + pixelBytes) {
        offset += 12;
      }
    }
  }
  if (offset > size - pixelBytes) {
    return {};
  }

  QImage image(static_cast<int>(width), static_cast<int>(height), QImage::Format_ARGB32);
  if (image.isNull()) {
    return {};
  }
  bool hasAlpha = false;
  for (qint64 y = 0; y < height; ++y) {
    const auto row = signedHeight > 0 ? height - 1 - y : y;
    const auto *source = raw + offset + row * width * 4;
    auto *line = reinterpret_cast<QRgb *>(image.scanLine(static_cast<int>(y)));
    for (qint64 x = 0; x < width; ++x) {
      line[x] = qFromLittleEndian<quint32>(source + x * 4);
      hasAlpha = hasAlpha || qAlpha(line[x]) != 0;
    }
  }

  // Most programs leave the fourth byte at zero, which means unused and not invisible.
  if (!hasAlpha) {
    image.reinterpretAsFormat(QImage::Format_RGB32);
  }
  return image;
}

QImage readBmp(const std::string &dib)
{
  constexpr quint32 fileHeaderSize = 14;
  const auto *raw = bytes(dib);
  const auto headerSize = qFromLittleEndian<quint32>(raw);
  const auto bitCount = qFromLittleEndian<quint16>(raw + 14);
  const auto compression = qFromLittleEndian<quint32>(raw + 16);
  if (headerSize < kInfoHeaderSize || headerSize > dib.size()) {
    return {};
  }

  quint32 offset = headerSize;
  if (headerSize == kInfoHeaderSize && compression == kBiBitfields) {
    offset += 12;
  }
  if (bitCount <= 8) {
    const auto used = qFromLittleEndian<quint32>(raw + 32);
    if (used > 256) {
      return {};
    }
    offset += (used != 0 ? used : 1u << bitCount) * 4;
  }

  QByteArray file(fileHeaderSize, '\0');
  file[0] = 'B';
  file[1] = 'M';
  qToLittleEndian<quint32>(static_cast<quint32>(fileHeaderSize + dib.size()), file.data() + 2);
  qToLittleEndian<quint32>(fileHeaderSize + offset, file.data() + 10);
  file.append(dib.data(), static_cast<qsizetype>(dib.size()));

  QBuffer buffer(&file);
  buffer.open(QIODevice::ReadOnly);
  QImageReader reader(&buffer, "bmp");
  const auto size = reader.size();
  if (!size.isValid() || size.isEmpty() || size.width() > kMaxPixels / size.height()) {
    return {};
  }
  return reader.read();
}

} // namespace

namespace deskflow::clipboard {

std::string dibToPng(const std::string &dib)
{
  if (dib.size() < static_cast<size_t>(kInfoHeaderSize)) {
    return {};
  }
  auto image = readBgra(dib);
  if (image.isNull()) {
    image = readBmp(dib);
  }
  if (image.isNull()) {
    LOG_WARN("could not read the copied image");
    return {};
  }

  QByteArray png;
  QBuffer buffer(&png);
  buffer.open(QIODevice::WriteOnly);
  if (!image.save(&buffer, "PNG", kPngQuality)) {
    LOG_WARN("could not convert the copied image to png");
    return {};
  }
  return png.toStdString();
}

std::string pngToDib(const std::string &png)
{
  QImageReader::setAllocationLimit(kMaxDecodedMegabytes);

  auto data = QByteArray::fromRawData(png.data(), static_cast<qsizetype>(png.size()));
  QBuffer buffer(&data);
  buffer.open(QIODevice::ReadOnly);
  QImageReader reader(&buffer, "png");
  const auto size = reader.size();
  if (!size.isValid() || size.isEmpty() || size.width() > kMaxPixels / size.height()) {
    LOG_WARN("ignoring a clipboard image that is damaged or too large");
    return {};
  }
  auto image = reader.read();
  if (image.isNull()) {
    LOG_WARN("ignoring a damaged clipboard image");
    return {};
  }

  if (image.hasAlphaChannel()) {
    QImage opaque(image.size(), QImage::Format_RGB32);
    if (opaque.isNull()) {
      return {};
    }
    opaque.fill(Qt::white);
    QPainter painter(&opaque);
    painter.drawImage(0, 0, image);
    painter.end();
    image = std::move(opaque);
  } else {
    image = image.convertToFormat(QImage::Format_RGB32);
  }

  const auto rowBytes = static_cast<size_t>(image.width()) * 4;
  std::string dib(static_cast<size_t>(kInfoHeaderSize), '\0');
  auto *header = reinterpret_cast<uchar *>(dib.data());
  qToLittleEndian<quint32>(kInfoHeaderSize, header);
  qToLittleEndian<qint32>(image.width(), header + 4);
  qToLittleEndian<qint32>(image.height(), header + 8);
  qToLittleEndian<quint16>(1, header + 12);
  qToLittleEndian<quint16>(32, header + 14);
  dib.reserve(dib.size() + rowBytes * static_cast<size_t>(image.height()));
  for (int y = image.height() - 1; y >= 0; --y) {
    dib.append(reinterpret_cast<const char *>(image.constScanLine(y)), rowBytes);
  }
  return dib;
}

std::string pack(const std::string &marshalled)
{
  using enum IClipboard::Format;

  Clipboard source;
  source.unmarshall(marshalled, 0);
  source.open(0);
  if (!source.has(Bitmap) && !source.has(PNG)) {
    source.close();
    return marshalled;
  }

  Clipboard packed;
  packed.open(0);
  packed.empty();
  for (const auto format : {Text, HTML}) {
    if (source.has(format)) {
      packed.add(format, source.get(format));
    }
  }
  // An app's own PNG is sent untouched, so its transparency survives.
  auto png = source.has(PNG) ? source.get(PNG) : std::string();
  if (png.empty() && source.has(Bitmap)) {
    png = dibToPng(source.get(Bitmap));
  }
  source.close();
  if (!png.empty()) {
    packed.add(PNG, png);
  }
  packed.close();
  return packed.marshall();
}

void unpack(IClipboard *clipboard, const std::string &packed)
{
  using enum IClipboard::Format;

  clipboard->unmarshall(clipboard, packed, 0);
  if (!clipboard->open(0)) {
    return;
  }
  if (clipboard->has(PNG) && !clipboard->has(Bitmap)) {
    try {
      if (const auto dib = pngToDib(clipboard->get(PNG)); !dib.empty()) {
        clipboard->add(Bitmap, dib);
      }
    } catch (const std::bad_alloc &) {
      LOG_WARN("not enough memory for the received clipboard image");
    }
  }
  clipboard->close();
}

} // namespace deskflow::clipboard
