/*
 * Swerve -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Swerve Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "ClipboardImageTests.h"

#include "MockEventQueue.h"
#include "base/Event.h"
#include "deskflow/Clipboard.h"
#include "deskflow/ClipboardChunk.h"
#include "deskflow/ClipboardImage.h"
#include "deskflow/ClipboardSender.h"

#include <QBuffer>
#include <QElapsedTimer>
#include <QImage>
#include <QPainter>
#include <QtEndian>

#include <mutex>

using namespace deskflow::clipboard;
using enum IClipboard::Format;

namespace {

std::string makeDib(int width, int height, const std::string &pixels, quint32 headerSize = 40, quint32 compression = 0,
                    quint16 bits = 32)
{
  std::string dib(40, '\0');
  auto *raw = dib.data();
  qToLittleEndian<quint32>(headerSize, raw);
  qToLittleEndian<qint32>(width, raw + 4);
  qToLittleEndian<qint32>(height, raw + 8);
  qToLittleEndian<quint16>(1, raw + 12);
  qToLittleEndian<quint16>(bits, raw + 14);
  qToLittleEndian<quint32>(compression, raw + 16);
  return dib + pixels;
}

QImage decode(const std::string &png)
{
  return QImage::fromData(QByteArray::fromStdString(png), "PNG");
}

std::string marshalled(IClipboard::Format format, const std::string &data)
{
  Clipboard clipboard;
  clipboard.open(0);
  clipboard.empty();
  clipboard.add(format, data);
  clipboard.close();
  return clipboard.marshall();
}

//! Something like a desktop: flat areas, a gradient and lots of small text
std::string screenshot(int width, int height)
{
  QImage image(width, height, QImage::Format_RGB32);
  QPainter painter(&image);
  QLinearGradient gradient(0, 0, width, height);
  gradient.setColorAt(0, QColor(20, 40, 90));
  gradient.setColorAt(1, QColor(180, 90, 60));
  painter.fillRect(image.rect(), gradient);
  painter.fillRect(width / 8, height / 8, width * 3 / 4, height * 3 / 4, Qt::white);
  for (int y = height / 8; y < height * 7 / 8; y += 6) {
    for (int x = width / 8; x < width * 7 / 8; x += 4) {
      if ((x * 7 + y * 13) % 5 != 0) {
        painter.fillRect(x, y, 1 + (x + y) % 3, 4, QColor(30, 30, 30 + (x % 60)));
      }
    }
  }
  painter.end();
  std::string pixels;
  for (int y = height - 1; y >= 0; --y) {
    pixels.append(reinterpret_cast<const char *>(image.constScanLine(y)), static_cast<size_t>(width) * 4);
  }
  return makeDib(width, height, pixels);
}

class RecordingQueue : public MockEventQueue
{
public:
  void addEvent(Event &&event) override
  {
    auto *chunk = static_cast<ClipboardChunk *>(event.getDataObject());
    std::scoped_lock lock{mutex};
    if (chunk->m_chunk[5] == ChunkType::DataStart) {
      ++started;
    } else if (chunk->m_chunk[5] == ChunkType::DataChunk) {
      last.assign(&chunk->m_chunk[6], chunk->m_dataSize);
    }
    delete chunk;
  }

  int count()
  {
    std::scoped_lock lock{mutex};
    return started;
  }

  std::mutex mutex;
  int started = 0;
  std::string last;
};

} // namespace

void ClipboardImageTests::opaqueImageSurvives()
{
  // bottom row first: blue, green, then red, white
  const std::string pixels("\xff\x00\x00\xff\x00\xff\x00\xff\x00\x00\xff\xff\xff\xff\xff\xff", 16);
  const auto image = decode(dibToPng(makeDib(2, 2, pixels)));
  QCOMPARE(image.size(), QSize(2, 2));
  QCOMPARE(image.pixelColor(0, 0), QColor(Qt::red));
  QCOMPARE(image.pixelColor(1, 0), QColor(Qt::white));
  QCOMPARE(image.pixelColor(0, 1), QColor(Qt::blue));
  QCOMPARE(image.pixelColor(1, 1), QColor(Qt::green));

  const auto back = pngToDib(dibToPng(makeDib(2, 2, pixels)));
  QCOMPARE(QByteArray::fromStdString(back.substr(40)), QByteArray::fromStdString(pixels));
}

void ClipboardImageTests::transparencySurvives()
{
  const auto image = decode(dibToPng(makeDib(2, 1, std::string("\x00\x00\xff\x80\x00\xff\x00\x00", 8))));
  QCOMPARE(image.pixelColor(0, 0), QColor(255, 0, 0, 128));
  QCOMPARE(image.pixelColor(1, 0).alpha(), 0);
}

void ClipboardImageTests::unusedAlphaIsOpaque()
{
  const auto image = decode(dibToPng(makeDib(1, 1, std::string("\x00\x00\xff\x00", 4))));
  QCOMPARE(image.pixelColor(0, 0), QColor(Qt::red));
}

void ClipboardImageTests::malformedMacImageIsRead()
{
  const auto image = decode(dibToPng(makeDib(1, 1, std::string("\x00\x00\xff\xff", 4), 124, 3)));
  QCOMPARE(image.pixelColor(0, 0), QColor(Qt::red));
}

void ClipboardImageTests::smallBitDepthIsRead()
{
  // 24-bit rows are padded to four bytes
  const auto image = decode(dibToPng(makeDib(1, 1, std::string("\x00\x00\xff\x00", 4), 40, 0, 24)));
  QCOMPARE(image.pixelColor(0, 0), QColor(Qt::red));
}

void ClipboardImageTests::damagedImagesAreRejected()
{
  QVERIFY(dibToPng("short").empty());
  QVERIFY(dibToPng(makeDib(100000, 100000, "abcd")).empty());
  QVERIFY(dibToPng(makeDib(-5, 3, "abcd")).empty());
  QVERIFY(pngToDib("not a png").empty());

  // a small, valid file that would need over 500 MB once decoded
  QImage huge(12000, 12000, QImage::Format_Mono);
  huge.fill(0);
  QByteArray png;
  QBuffer buffer(&png);
  buffer.open(QIODevice::WriteOnly);
  QVERIFY(huge.save(&buffer, "PNG", 80));
  QVERIFY(png.size() < 1024 * 1024);
  QVERIFY(pngToDib(png.toStdString()).empty());
}

void ClipboardImageTests::transparentAreasBecomeWhiteInDib()
{
  const auto dib = pngToDib(dibToPng(makeDib(2, 1, std::string("\x00\x00\xff\xff\x00\x00\x00\x00", 8))));
  QCOMPARE(QByteArray::fromStdString(dib.substr(44, 3)), QByteArray("\xff\xff\xff"));
}

void ClipboardImageTests::packReplacesRawImage()
{
  const auto packed = pack(marshalled(Bitmap, makeDib(1, 1, std::string("\x00\x00\xff\xff", 4))));

  Clipboard received;
  unpack(&received, packed);
  received.open(0);
  QVERIFY(received.has(PNG));
  QVERIFY(received.has(Bitmap));
  QCOMPARE(QByteArray::fromStdString(received.get(Bitmap).substr(40)), QByteArray("\x00\x00\xff\xff", 4));

  Clipboard wire;
  wire.unmarshall(packed, 0);
  wire.open(0);
  QVERIFY(!wire.has(Bitmap));
}

void ClipboardImageTests::packKeepsOriginalPng()
{
  const auto png = dibToPng(makeDib(1, 1, std::string("\x00\x00\xff\x40", 4)));
  Clipboard received;
  unpack(&received, pack(marshalled(PNG, png)));
  received.open(0);
  QCOMPARE(QByteArray::fromStdString(received.get(PNG)), QByteArray::fromStdString(png));
}

void ClipboardImageTests::packLeavesTextAlone()
{
  const auto text = marshalled(Text, "h\xc3\xa9llo\nworld");
  QCOMPARE(pack(text), text);
}

void ClipboardImageTests::screenshotFitsOldLimit()
{
  const auto raw = marshalled(Bitmap, screenshot(2560, 1440));
  QVERIFY(raw.size() > 3u * 1024 * 1024);
  const auto packed = pack(raw);
  qInfo("1440p: %zu KB raw, %zu KB sent", raw.size() / 1024, packed.size() / 1024);
  QVERIFY(packed.size() < 3u * 1024 * 1024);
}

void ClipboardImageTests::speed4k()
{
  const auto raw = screenshot(3840, 2160);
  QElapsedTimer timer;
  timer.start();
  const auto png = dibToPng(raw);
  const auto encode = timer.restart();
  const auto dib = pngToDib(png);
  qInfo("4K: encode %lld ms, decode %lld ms, %zu KB", encode, timer.elapsed(), png.size() / 1024);
  QCOMPARE(dib.size(), raw.size());
}

void ClipboardImageTests::senderDropsOlderData()
{
  RecordingQueue queue;
  const auto text = marshalled(Text, "newest");
  {
    ClipboardSender sender(&queue, this);
    sender.send(0, 1, marshalled(Bitmap, screenshot(3840, 2160)), 100u << 20);
    QTest::qWait(20); // the image is being converted now
    sender.send(0, 2, text, 100u << 20);
    QTRY_VERIFY_WITH_TIMEOUT(queue.count() == 1, 10000);
    QTest::qWait(200);
  }
  QCOMPARE(queue.count(), 1);
  QCOMPARE(queue.last, text);
}

void ClipboardImageTests::senderRespectsLimit()
{
  RecordingQueue queue;
  {
    ClipboardSender sender(&queue, this);
    sender.send(0, 1, marshalled(Text, std::string(5000, 'x')), 1000);
    sender.send(1, 1, marshalled(Text, "ok"), 1000);
    QTRY_VERIFY_WITH_TIMEOUT(queue.count() == 1, 5000);
    QTest::qWait(100);
  }
  QCOMPARE(queue.count(), 1);
}

QTEST_MAIN(ClipboardImageTests)
