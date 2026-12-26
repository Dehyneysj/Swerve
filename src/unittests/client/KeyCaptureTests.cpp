/*
 * Swerve -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Swerve Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "KeyCaptureTests.h"

#include "../deskflow/FakeConnection.h"
#include "client/KeyCapture.h"
#include "client/ServerProxy1_9.h"
#include "deskflow/CaptureGate.h"
#include "deskflow/IKeyState.h"

#include <QByteArray>
#include <QTest>

namespace {

//! Lets a test hand the proxy one message from the server
class TestServerProxy1_9 : public ServerProxy1_9
{
public:
  using ServerProxy1_9::ServerProxy1_9;

  void receiveNoOp()
  {
    parseMessage(reinterpret_cast<const uint8_t *>("CNOP"));
  }
};

struct CaptureUnderTest
{
  RecordingEventQueue events;
  FakeStream stream;
  // nothing in these tests reaches the client
  TestServerProxy1_9 server{reinterpret_cast<Client *>(0x1), &stream, &events};
  CaptureGate gate;
  int keyTarget = 0;

  std::unique_ptr<KeyCapture> start()
  {
    auto capture = std::make_unique<KeyCapture>(gate, server, &keyTarget, &events);
    stream.takeWritten();
    return capture;
  }

  void report(EventTypes type, KeyID id, KeyModifierMask mask, KeyButton button, int32_t count)
  {
    Event event(type, &keyTarget, IKeyState::KeyInfo::alloc(id, mask, button, count));
    events.dispatchEvent(event);
    delete static_cast<IKeyState::KeyInfo *>(event.getData());
  }

  QByteArray sent()
  {
    return QByteArray::fromStdString(stream.takeWritten());
  }
};

} // namespace

void KeyCaptureTests::initTestCase()
{
  static TestAppUtil appUtil;
}

void KeyCaptureTests::encryptedConnection_startsCapture()
{
  CaptureUnderTest test;
  const auto capture = KeyCapture::start(&test.gate, &test.server, true, &test.keyTarget, &test.events);
  QVERIFY(capture != nullptr);
  test.gate.setPointerHere(false);
  QVERIFY(test.gate.isCapturing(CaptureGate::clock()));
}

void KeyCaptureTests::unencryptedConnection_keepsKeyboardLocal()
{
  CaptureUnderTest test;
  const auto capture = KeyCapture::start(&test.gate, &test.server, false, &test.keyTarget, &test.events);
  QVERIFY(capture == nullptr);
  test.gate.setPointerHere(false);
  QVERIFY(!test.gate.isCapturing(CaptureGate::clock()));
}

void KeyCaptureTests::capturedKeys_areSentToServer()
{
  CaptureUnderTest test;
  const auto capture = test.start();

  test.report(EventTypes::KeyStateKeyDown, 0x61, 0x02, 0x1e, 1);
  QCOMPARE(test.sent(), "DKDL" + QByteArray::fromHex("0061 0002 001e 00000002") + "en");

  test.report(EventTypes::KeyStateKeyRepeat, 0x61, 0x02, 0x1e, 3);
  QCOMPARE(test.sent(), "DKRP" + QByteArray::fromHex("0061 0002 0003 001e 00000002") + "en");

  test.report(EventTypes::KeyStateKeyUp, 0x61, 0x02, 0x1e, 1);
  QCOMPARE(test.sent(), "DKUP" + QByteArray::fromHex("0061 0002 001e"));
}

void KeyCaptureTests::capture_startsAndStopsWithTheConnection()
{
  CaptureUnderTest test;
  QVERIFY(!test.gate.isCapturing(CaptureGate::clock()));

  auto capture = test.start();
  QVERIFY(test.gate.isCapturing(CaptureGate::clock()));

  capture.reset();
  QVERIFY(!test.gate.isCapturing(CaptureGate::clock()));
  test.report(EventTypes::KeyStateKeyDown, 0x61, 0, 0x1e, 1);
  QCOMPARE(test.sent(), QByteArray());
}

void KeyCaptureTests::serverMessages_keepCaptureAlive()
{
  CaptureUnderTest test;
  const auto capture = test.start();

  test.gate.heardFromServer(CaptureGate::clock() - 60);
  QVERIFY(!test.gate.isCapturing(CaptureGate::clock()));

  test.server.receiveNoOp();
  QVERIFY(test.gate.isCapturing(CaptureGate::clock()));
}

void KeyCaptureTests::pointerReturns_heldKeysAreReleased()
{
  CaptureUnderTest test;
  const auto capture = test.start();
  test.gate.keyDown(0x1e, false, false, CaptureGate::clock());

  test.events.dispatchEvent(Event(EventTypes::Timer, test.events.timer()));
  QCOMPARE(test.sent(), QByteArray());

  test.gate.setPointerHere(true);
  test.events.dispatchEvent(Event(EventTypes::Timer, test.events.timer()));
  QCOMPARE(test.sent(), "DKUP" + QByteArray::fromHex("0000 0000 001e"));
}

QTEST_MAIN(KeyCaptureTests)
