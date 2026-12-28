/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2024 Synergy App Ltd
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "common/VersionInfo.h"

#include <QString>

// important: this is used for settings paths on some platforms,
// and must not be a url. qt automatically converts this to reverse domain
// notation (rdn), e.g. org.deskflow
const auto kOrgDomain = QStringLiteral("dehyneysj.github.io");

const auto kUrlApp = QStringLiteral("https://github.com/Dehyneysj/Swerve");
const auto kUrlHelp = QStringLiteral("%1#help").arg(kUrlApp);
const auto kUrlDownload = QStringLiteral("%1/releases").arg(kUrlApp);
const auto kUrlWiki = QStringLiteral("%1#readme").arg(kUrlApp);
const auto kUrlUpdateCheck = QStringLiteral("%1/latest/download/appcast-%2.xml").arg(kUrlDownload, kUpdateTarget);

#if defined(Q_OS_LINUX)
const auto kUrlGnomeTrayFix = QStringLiteral("https://extensions.gnome.org/extension/615/appindicator-support/");
#endif
