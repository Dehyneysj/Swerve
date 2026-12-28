/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Swerve Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QByteArrayView>
#include <QtEnvironmentVariables>

namespace deskflow::platform {

/**
 * @brief Stops Qt and OpenSSL from loading code from outside the app.
 *
 * On macOS our certificate has no Apple team, so macOS does not check who signed
 * the libraries we load. Without this, any program could start Swerve with its
 * own plugin and use our Accessibility permission.
 * Must run before the QApplication is made.
 */
inline void refuseOutsideCode(int &argc, char **argv)
{
  for (const auto name :
       {"QT_PLUGIN_PATH", "QT_QPA_PLATFORM_PLUGIN_PATH", "DYLD_LIBRARY_PATH", "OPENSSL_MODULES", "OPENSSL_ENGINES"})
    qunsetenv(name);

  // The default file is in Homebrew's folder, which programs can change without a password.
  qputenv("OPENSSL_CONF", "/dev/null");

  int kept = 1;
  for (int i = 1; i < argc; ++i) {
    const QByteArrayView arg(argv[i]);
    if (arg == "-platformpluginpath" || arg == "--platformpluginpath")
      ++i; // and the folder after it
    else
      argv[kept++] = argv[i];
  }
  if (kept < argc) {
    argc = kept;
    argv[argc] = nullptr;
  }
}

} // namespace deskflow::platform
