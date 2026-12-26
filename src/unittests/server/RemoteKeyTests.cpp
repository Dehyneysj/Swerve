/*
 * Swerve -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Swerve Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "RemoteKeyTests.h"

#include "../deskflow/FakeConnection.h"
#include "deskflow/Computer.h"
#include "deskflow/IPlatformComputer.h"
#include "server/ClientProxy1_8.h"
#include "server/ClientProxy1_9.h"
#include "server/ClientProxyUnknown.h"
#include "server/Config.h"
#include "server/PrimaryClient.h"
#include "server/Server.h"

#include <QByteArray>
#include <QStringList>
#include <QTest>

#include <memory>

namespace {

//! The server's own computer: records the keys Swerve types on it
class FakePlatformComputer : public IPlatformComputer
{
public:
  FakePlatformComputer(const IEventQueue *events, QStringList &typed) : IPlatformComputer(events), m_typed(typed)
  {
  }

  void fakeKeyDown(KeyID id, KeyModifierMask mask, KeyButton button, const std::string &) override
  {
    m_typed << QStringLiteral("down %1 %2 %3").arg(id).arg(mask).arg(button);
  }
  bool fakeKeyRepeat(KeyID id, KeyModifierMask mask, int32_t count, KeyButton button, const std::string &) override
  {
    m_typed << QStringLiteral("repeat %1 %2 %3 x%4").arg(id).arg(mask).arg(button).arg(count);
    return true;
  }
  bool fakeKeyUp(KeyButton button) override
  {
    m_typed << QStringLiteral("up %1").arg(button);
    return true;
  }

  void *getEventTarget() const override
  {
    return const_cast<FakePlatformComputer *>(this);
  }
  bool getClipboard(ClipboardID, IClipboard *) const override
  {
    return false;
  }
  void getShape(int32_t &x, int32_t &y, int32_t &width, int32_t &height) const override
  {
    x = y = 0;
    width = 1920;
    height = 1080;
  }
  void getCursorPos(int32_t &x, int32_t &y) const override
  {
    x = y = 500;
  }
  void getCursorCenter(int32_t &x, int32_t &y) const override
  {
    x = y = 500;
  }
  bool canLeave() override
  {
    return true;
  }
  bool isPrimary() const override
  {
    return true;
  }

  // nothing below matters to these tests
  // clang-format off
  void reconfigure(uint32_t) override {}
  uint32_t activeSides() override { return 0; }
  void warpCursor(int32_t, int32_t) override {}
  uint32_t registerHotKey(KeyID, KeyModifierMask) override { return 0; }
  void unregisterHotKey(uint32_t) override {}
  void fakeInputBegin() override {}
  void fakeInputEnd() override {}
  int32_t getJumpZoneSize() const override { return 1; }
  bool isAnyMouseButtonDown(uint32_t &) const override { return false; }
  void fakeMouseButton(ButtonID, bool) override {}
  void fakeMouseMove(int32_t, int32_t) override {}
  void fakeMouseRelativeMove(int32_t, int32_t) const override {}
  void fakeMouseWheel(ScrollDelta) const override {}
  void updateKeyMap() override {}
  void updateKeyState() override {}
  void setHalfDuplexMask(KeyModifierMask) override {}
  void fakeAllKeysUp() override {}
  bool fakeCtrlAltDel() override { return false; }
  bool isKeyDown(KeyButton) const override { return false; }
  KeyModifierMask getActiveModifiers() const override { return 0; }
  KeyModifierMask pollActiveModifiers() const override { return 0; }
  int32_t pollActiveGroup() const override { return 0; }
  void pollPressedKeys(KeyButtonSet &) const override {}
  void enable() override {}
  void disable() override {}
  void enter() override {}
  void leave() override {}
  bool setClipboard(ClipboardID, const IClipboard *) override { return true; }
  void checkClipboards() override {}
  void openScreensaver(bool) override {}
  void closeScreensaver() override {}
  void screensaver(bool) override {}
  void resetOptions() override {}
  void setOptions(const OptionsList &) override {}
  void setSequenceNumber(uint32_t) override {}
  std::string getSecureInputApp() const override { return {}; }
  void handleSystemEvent(const Event &) override {}
  // clang-format on

private:
  QStringList &m_typed;
};

struct ConnectedClient
{
  FakeStream *stream = nullptr;
  BaseClientProxy *proxy = nullptr;
};

//! A real server with a fake keyboard and fake connections
struct ServerUnderTest
{
  QStringList typed;
  RecordingEventQueue events;
  deskflow::server::Config config{&events};
  deskflow::Computer computer{new FakePlatformComputer(&events, typed), &events};
  PrimaryClient primary{"pc", &computer};
  std::unique_ptr<Server> server;

  ServerUnderTest()
  {
    config.addComputer("pc");
    config.addComputer("laptop");
    config.addComputer("other");
    server = std::make_unique<Server>(config, &primary, &computer, &events);
    server->setClientKeysAllowed(true);
  }

  template <typename Proxy = ClientProxy1_9> ConnectedClient connect(const std::string &name)
  {
    ConnectedClient client;
    client.stream = new FakeStream;
    client.proxy = new Proxy(name, client.stream, server.get(), &events);
    // position, size and pointer of a 1440x900 screen
    receive(client, "DINF" + QByteArray::fromHex("0000 0000 05a0 0384 0000 0064 0064"));
    server->adoptClient(client.proxy);
    client.stream->takeWritten();
    return client;
  }

  void receive(const ConnectedClient &client, const QByteArray &message)
  {
    client.stream->push(message.toStdString());
    events.dispatchEvent(Event(EventTypes::StreamInputReady, client.stream->getEventTarget()));
  }

  void switchTo(const std::string &name)
  {
    Server::SwitchToComputerInfo info(name);
    events.dispatchEvent(
        Event(
            EventTypes::ServerSwitchToComputer, config.getInputFilter(), static_cast<void *>(&info),
            Event::EventFlags::DontFreeData
        )
    );
  }

  void disconnect(const ConnectedClient &client)
  {
    events.dispatchEvent(Event(EventTypes::ClientProxyDisconnected, client.proxy));
  }
};

const QByteArray kDown = "DKDL" + QByteArray::fromHex("0061 0002 001e 00000002") + "en";
const QByteArray kRepeat = "DKRP" + QByteArray::fromHex("0061 0002 0003 001e 00000002") + "en";
const QByteArray kUp = "DKUP" + QByteArray::fromHex("0061 0002 001e");

} // namespace

void RemoteKeyTests::initTestCase()
{
  static TestAppUtil appUtil;
  m_log.setFilter(LogLevel::Level::Debug);
}

void RemoteKeyTests::pointerOnServer_keysAreTypedThere()
{
  ServerUnderTest test;
  const auto laptop = test.connect("laptop");

  test.receive(laptop, kDown);
  test.receive(laptop, kRepeat);
  test.receive(laptop, kUp);

  QCOMPARE(test.typed, QStringList({"down 97 2 30", "repeat 97 2 30 x3", "up 30"}));
  QVERIFY(laptop.stream->takeWritten().empty());
}

void RemoteKeyTests::pointerOnSender_keysAreDropped()
{
  ServerUnderTest test;
  const auto laptop = test.connect("laptop");
  test.switchTo("laptop");
  QVERIFY(QByteArray::fromStdString(laptop.stream->takeWritten()).startsWith("CINN"));

  test.receive(laptop, kDown);
  test.receive(laptop, kRepeat);
  test.receive(laptop, kUp);

  QCOMPARE(test.typed, QStringList());
  QVERIFY(laptop.stream->takeWritten().empty());
}

void RemoteKeyTests::pointerOnOtherClient_keysAreForwarded()
{
  ServerUnderTest test;
  const auto laptop = test.connect("laptop");
  const auto other = test.connect("other");
  test.switchTo("other");
  other.stream->takeWritten();

  test.receive(laptop, kDown);
  test.receive(laptop, kUp);

  QCOMPARE(QByteArray::fromStdString(other.stream->takeWritten()), kDown + kUp);
  QCOMPARE(test.typed, QStringList());
}

void RemoteKeyTests::keyNeverPressed_upAndRepeatAreIgnored()
{
  ServerUnderTest test;
  const auto laptop = test.connect("laptop");

  test.receive(laptop, kRepeat);
  test.receive(laptop, kUp);

  QCOMPARE(test.typed, QStringList());
}

void RemoteKeyTests::senderDisconnects_heldKeysAreReleased()
{
  ServerUnderTest test;
  const auto laptop = test.connect("laptop");
  test.receive(laptop, kDown);

  test.disconnect(laptop);

  QCOMPARE(test.typed, QStringList({"down 97 2 30", "up 30"}));
}

void RemoteKeyTests::screenChanges_heldKeysAreReleasedOnOldScreen()
{
  ServerUnderTest test;
  const auto laptop = test.connect("laptop");
  test.receive(laptop, kDown);

  test.switchTo("laptop");
  QCOMPARE(test.typed, QStringList({"down 97 2 30", "up 30"}));

  // the key's real release arrives after the switch and must not be repeated
  test.receive(laptop, kUp);
  QCOMPARE(test.typed.size(), 2);
}

void RemoteKeyTests::targetDisconnects_laterKeyUpIsIgnored()
{
  ServerUnderTest test;
  const auto laptop = test.connect("laptop");
  const auto other = test.connect("other");
  test.switchTo("other");
  test.receive(laptop, kDown);

  test.disconnect(other);
  test.receive(laptop, kUp);

  QCOMPARE(test.typed, QStringList());
}

void RemoteKeyTests::version1_8Client_keysAreRejected()
{
  ServerUnderTest test;
  const auto laptop = test.connect<ClientProxy1_8>("laptop");

  test.receive(laptop, kDown);

  QCOMPARE(test.typed, QStringList());
}

void RemoteKeyTests::serversOwnKeys_areNotDoubled()
{
  ServerUnderTest test;

  test.primary.keyDown(0x61, 0, 0x1e, "en");
  test.primary.keyRepeat(0x61, 0, 1, 0x1e, "en");
  test.primary.keyUp(0x61, 0, 0x1e);

  QCOMPARE(test.typed, QStringList());
}

void RemoteKeyTests::unverifiedConnection_keysAreDropped()
{
  // without fingerprint checks anyone on the network could type on this computer
  ServerUnderTest test;
  test.server->setClientKeysAllowed(false);
  const auto laptop = test.connect("laptop");

  test.receive(laptop, kDown);
  test.receive(laptop, kUp);

  QCOMPARE(test.typed, QStringList());
}

void RemoteKeyTests::differentVersion_isRefused_data()
{
  QTest::addColumn<QByteArray>("version");
  QTest::addColumn<bool>("refused");

  QTest::newRow("older") << QByteArray::fromHex("0001 0008") << true;
  QTest::newRow("same") << QByteArray::fromHex("0001 0009") << false;
  QTest::newRow("newer") << QByteArray::fromHex("0001 000a") << true;
}

void RemoteKeyTests::differentVersion_isRefused()
{
  QFETCH(QByteArray, version);
  QFETCH(bool, refused);

  ServerUnderTest test;
  auto *stream = new FakeStream;
  ClientProxyUnknown unknown(stream, 30.0, test.server.get(), &test.events);
  stream->takeWritten();

  stream->push(("Barrier" + version + QByteArray::fromHex("00000006") + "laptop").toStdString());
  test.events.dispatchEvent(Event(EventTypes::StreamInputReady, stream->getEventTarget()));

  const auto reply = QByteArray::fromStdString(stream->takeWritten());
  QCOMPARE(reply.startsWith("EICV"), refused);
}

QTEST_MAIN(RemoteKeyTests)
