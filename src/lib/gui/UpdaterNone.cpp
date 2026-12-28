/*
 * Swerve -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Swerve Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "Updater.h"

// Swerve is not released for this system, so there is nothing to update from.

struct Updater::Private
{
};

Updater::Updater(QObject *parent) : QObject(parent)
{
}

Updater::~Updater() = default;

bool Updater::isSupported()
{
  return false;
}

void Updater::start(bool)
{
}

void Updater::setAutomaticChecks(bool)
{
}

void Updater::checkNow()
{
}
