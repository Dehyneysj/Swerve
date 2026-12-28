/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Swerve Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "OutsideCodeTests.h"

#include "common/OutsideCode.h"

#include <vector>

using deskflow::platform::refuseOutsideCode;

void OutsideCodeTests::environment()
{
  qputenv("QT_PLUGIN_PATH", "/outside");
  qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", "/outside");
  qputenv("OPENSSL_CONF", "/outside/openssl.cnf");
  int argc = 0;
  char *argv[] = {nullptr};
  refuseOutsideCode(argc, argv);
  QCOMPARE(argc, 0);
  QVERIFY(!qEnvironmentVariableIsSet("QT_PLUGIN_PATH"));
  QVERIFY(!qEnvironmentVariableIsSet("QT_QPA_PLATFORM_PLUGIN_PATH"));
  QCOMPARE(qgetenv("OPENSSL_CONF"), "/dev/null");
}

void OutsideCodeTests::arguments_data()
{
  QTest::addColumn<QByteArrayList>("given");
  QTest::addColumn<QByteArrayList>("expected");
  using L = QByteArrayList;
  QTest::newRow("untouched") << L{"swerve", "client", "--reset"} << L{"swerve", "client", "--reset"};
  QTest::newRow("one dash") << L{"swerve", "-platformpluginpath", "/x", "client"} << L{"swerve", "client"};
  QTest::newRow("two dashes") << L{"swerve", "client", "--platformpluginpath", "/x"} << L{"swerve", "client"};
  QTest::newRow("no folder") << L{"swerve", "-platformpluginpath"} << L{"swerve"};
  QTest::newRow("twice") << L{"swerve", "-platformpluginpath", "/x", "-platformpluginpath", "/y"} << L{"swerve"};
}

void OutsideCodeTests::arguments()
{
  QFETCH(QByteArrayList, given);
  QFETCH(QByteArrayList, expected);
  std::vector<char *> argv;
  for (auto &arg : given)
    argv.push_back(arg.data());
  argv.push_back(nullptr);
  int argc = static_cast<int>(given.size());
  refuseOutsideCode(argc, argv.data());
  QByteArrayList left;
  for (int i = 0; i < argc; ++i)
    left << argv[i];
  QCOMPARE(left, expected);
  QCOMPARE(argv[argc], nullptr);
}

QTEST_MAIN(OutsideCodeTests)
