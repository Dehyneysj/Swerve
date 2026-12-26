/*
 * Swerve -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Swerve Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "CaptureGateTests.h"

#include "deskflow/CaptureGate.h"

#include <QTest>

#include <memory>

using enum CaptureGate::Route;

namespace {

const KeyButton kA = 1;
const KeyButton kB = 2;
const KeyButton kEscape = 54;

using Keys = std::vector<KeyButton>;

//! Connected at time 0 with the pointer on the other computer
std::unique_ptr<CaptureGate> capturingGate()
{
  auto gate = std::make_unique<CaptureGate>();
  gate->setConnected(true);
  gate->heardFromServer(0.0);
  return gate;
}

CaptureGate::Route press(CaptureGate &gate, KeyButton button, double now)
{
  return gate.keyDown(button, button == kEscape, false, now);
}

CaptureGate::Route tap(CaptureGate &gate, KeyButton button, double now)
{
  const auto route = press(gate, button, now);
  gate.keyUp(button);
  return route;
}

} // namespace

void CaptureGateTests::notConnected_staysLocal()
{
  CaptureGate gate;
  gate.heardFromServer(0.0);
  QCOMPARE(press(gate, kA, 0.1), Local);
  QVERIFY(!gate.isCapturing(0.1));
}

void CaptureGateTests::pointerHere_staysLocal()
{
  const auto gate = capturingGate();
  gate->setPointerHere(true);
  QCOMPARE(press(*gate, kA, 0.1), Local);
  QVERIFY(!gate->isCapturing(0.1));
}

void CaptureGateTests::pointerAway_goesRemote()
{
  const auto gate = capturingGate();
  QCOMPARE(press(*gate, kA, 0.1), Remote);
  QCOMPARE(gate->keyUp(kA), Remote);
  QVERIFY(gate->isCapturing(0.1));
}

void CaptureGateTests::neverHeardFromServer_staysLocal()
{
  CaptureGate gate;
  gate.setConnected(true);
  QCOMPARE(press(gate, kA, 0.1), Local);
}

void CaptureGateTests::reconnect_pointerStartsAway()
{
  const auto gate = capturingGate();
  gate->setPointerHere(true);
  gate->setConnected(false);
  gate->setConnected(true);
  gate->heardFromServer(1.0);
  QCOMPARE(press(*gate, kA, 1.1), Remote);
}

void CaptureGateTests::keyUp_followsItsKeyDown()
{
  const auto gate = capturingGate();
  QCOMPARE(press(*gate, kA, 0.1), Remote);
  gate->setPointerHere(true);
  QCOMPARE(gate->keyUp(kA), Remote);

  QCOMPARE(press(*gate, kB, 0.2), Local);
  gate->setPointerHere(false);
  QCOMPARE(gate->keyUp(kB), Local);
}

void CaptureGateTests::repeat_followsItsFirstPress()
{
  const auto gate = capturingGate();
  QCOMPARE(press(*gate, kA, 0.1), Remote);
  gate->setPointerHere(true);
  QCOMPARE(gate->keyDown(kA, false, true, 0.2), Remote);

  QCOMPARE(press(*gate, kB, 0.3), Local);
  gate->setPointerHere(false);
  QCOMPARE(gate->keyDown(kB, false, true, 0.4), Local);
}

void CaptureGateTests::contactLost_staysLocalUntilHeardAgain()
{
  const auto gate = capturingGate();
  QCOMPARE(tap(*gate, kA, 2.4), Remote);
  QCOMPARE(tap(*gate, kA, 2.6), Local);
  QVERIFY(!gate->isCapturing(2.6));
  gate->heardFromServer(3.0);
  QCOMPARE(tap(*gate, kA, 3.1), Remote);
}

void CaptureGateTests::contactLost_releasesHeldKeys()
{
  const auto gate = capturingGate();
  press(*gate, kA, 0.1);
  QCOMPARE(gate->takeReleases(2.4), Keys());
  QCOMPARE(gate->takeReleases(2.6), Keys({kA}));
  QCOMPARE(gate->takeReleases(2.7), Keys());
}

void CaptureGateTests::fiveEscapes_takeTheKeyboardBack()
{
  const auto gate = capturingGate();
  press(*gate, kA, 0.0);
  for (const auto now : {0.1, 0.5, 1.0, 1.5}) {
    QCOMPARE(tap(*gate, kEscape, now), Remote);
  }
  QCOMPARE(tap(*gate, kEscape, 2.0), Local);
  QCOMPARE(gate->takeReleases(2.0), Keys({kA}));
  QCOMPARE(tap(*gate, kB, 2.1), Local);

  // back to normal once the pointer has been here
  gate->setPointerHere(true);
  gate->setPointerHere(false);
  QCOMPARE(tap(*gate, kB, 2.2), Remote);
}

void CaptureGateTests::escapesThatDoNotCount_changeNothing_data()
{
  QTest::addColumn<QList<double>>("presses");
  QTest::addColumn<bool>("repeats");

  QTest::newRow("four") << QList<double>{0.1, 0.2, 0.3, 0.4} << false;
  QTest::newRow("five, too slowly") << QList<double>{0.0, 0.5, 1.0, 1.5, 2.1} << false;
  QTest::newRow("held down") << QList<double>{0.1, 0.2, 0.3, 0.4, 0.5, 0.6} << true;
}

void CaptureGateTests::escapesThatDoNotCount_changeNothing()
{
  QFETCH(QList<double>, presses);
  QFETCH(bool, repeats);

  const auto gate = capturingGate();
  for (qsizetype i = 0; i < presses.size(); ++i) {
    QCOMPARE(gate->keyDown(kEscape, true, repeats && i > 0, presses[i]), Remote);
  }
  QCOMPARE(tap(*gate, kA, 2.2), Remote);
}

void CaptureGateTests::pointerReturns_releasesHeldKeysOnce()
{
  const auto gate = capturingGate();
  press(*gate, kA, 0.1);
  press(*gate, kB, 0.2);
  gate->keyUp(kB);
  gate->setPointerHere(true);
  QCOMPARE(gate->takeReleases(0.3), Keys({kA}));
  QCOMPARE(gate->takeReleases(0.4), Keys());
}

void CaptureGateTests::disconnect_forgetsHeldKeys()
{
  // the server releases them itself when the connection ends
  const auto gate = capturingGate();
  press(*gate, kA, 0.1);
  gate->setConnected(false);
  QCOMPARE(gate->takeReleases(0.2), Keys());
}

QTEST_MAIN(CaptureGateTests)
