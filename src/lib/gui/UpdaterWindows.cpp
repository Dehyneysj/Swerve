/*
 * Swerve -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Swerve Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "Updater.h"

#include "common/Settings.h"
#include "common/UrlConstants.h"
#include "common/VersionInfo.h"

#include <QCoreApplication>
#include <QFile>

#include <QDir>

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <shellapi.h>
#include <winsparkle/winsparkle.h>

namespace {
constexpr int kCheckIntervalSeconds = 60 * 60;
Updater *s_updater = nullptr;

//! Open a package whose signature WinSparkle has already checked
/*!
The options are fixed here because the update list, which could also supply
them, is not signed, and the installer runs as administrator.
*/
int runInstaller(const wchar_t *package)
{
  wchar_t systemDir[MAX_PATH] = {};
  const auto length = GetSystemDirectoryW(systemDir, MAX_PATH);
  const auto path = QDir::toNativeSeparators(QString::fromWCharArray(package));
  if (length == 0 || length >= MAX_PATH || !path.endsWith(QStringLiteral(".msi"), Qt::CaseInsensitive) ||
      path.contains(QLatin1Char('"'))) {
    return WINSPARKLE_RETURN_ERROR;
  }
  const auto program = std::wstring(systemDir) + L"\\msiexec.exe";
  const auto arguments = QStringLiteral("/i \"%1\" /passive SWERVE_RELAUNCH=1").arg(path).toStdWString();
  const auto result = ShellExecuteW(nullptr, L"open", program.c_str(), arguments.c_str(), nullptr, SW_SHOWNORMAL);
  if (reinterpret_cast<INT_PTR>(result) <= 32) {
    return WINSPARKLE_RETURN_ERROR;
  }
  if (s_updater) {
    QMetaObject::invokeMethod(s_updater, &Updater::quitRequested, Qt::QueuedConnection);
  }
  return 1;
}
} // namespace

struct Updater::Private
{
  bool started = false;
};

Updater::Updater(QObject *parent) : QObject(parent), d{std::make_unique<Private>()}
{
  s_updater = this;
}

Updater::~Updater()
{
  if (d->started) {
    win_sparkle_cleanup();
  }
  s_updater = nullptr;
}

bool Updater::isSupported()
{
  // The update is an installer, so it would not update a copy that wasn't installed.
  return !Settings::isPortableMode() &&
         QFile::exists(QCoreApplication::applicationDirPath() + QStringLiteral("/swerve-daemon.exe"));
}

void Updater::start(bool automaticChecks)
{
  if (d->started || !isSupported()) {
    return;
  }
  if (win_sparkle_set_eddsa_public_key(kUpdatePublicKey) != 1) {
    qCritical("updates are off, the update key is not valid");
    return;
  }

  win_sparkle_set_app_details(L"Swerve", L"Swerve", QString::fromLatin1(kVersion).toStdWString().c_str());
  win_sparkle_set_appcast_url(kUrlUpdateCheck.toUtf8().constData());
  win_sparkle_set_automatic_check_for_updates(automaticChecks ? 1 : 0);
  win_sparkle_set_update_check_interval(kCheckIntervalSeconds);

  // Called from WinSparkle's own thread.
  win_sparkle_set_error_callback([] { qWarning("could not check for updates or install one"); });
  win_sparkle_set_user_run_installer_callback(runInstaller);
  win_sparkle_set_shutdown_request_callback([] {
    if (s_updater) {
      QMetaObject::invokeMethod(s_updater, &Updater::quitRequested, Qt::QueuedConnection);
    }
  });

  win_sparkle_init();
  d->started = true;
  if (automaticChecks) {
    win_sparkle_check_update_without_ui();
  }
}

void Updater::setAutomaticChecks(bool enabled)
{
  if (d->started) {
    win_sparkle_set_automatic_check_for_updates(enabled ? 1 : 0);
  }
}

void Updater::checkNow()
{
  if (d->started) {
    win_sparkle_check_update_with_ui();
  }
}
