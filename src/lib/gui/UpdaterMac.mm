/*
 * Swerve -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Swerve Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "Updater.h"

#include "common/Settings.h"

#import <Sparkle/Sparkle.h>

// Compile with -fobjc-arc.

namespace {
constexpr NSTimeInterval kCheckIntervalSeconds = 60 * 60;
}

@interface SwerveUpdaterDelegate : NSObject <SPUUpdaterDelegate>
@property(nonatomic, assign) Updater *owner;
@end

@implementation SwerveUpdaterDelegate

- (nullable NSString *)feedURLStringForUpdater:(SPUUpdater *)updater
{
  return Settings::value(Settings::Gui::UpdateCheckUrl).toString().toNSString();
}

- (void)updaterWillRelaunchApplication:(SPUUpdater *)updater
{
  if (self.owner) {
    Q_EMIT self.owner->quitRequested();
  }
}

@end

struct Updater::Private
{
  SwerveUpdaterDelegate *delegate = nil;
  SPUStandardUpdaterController *controller = nil;
};

Updater::Updater(QObject *parent) : QObject(parent), d{std::make_unique<Private>()}
{
}

Updater::~Updater()
{
  d->delegate.owner = nullptr;
}

bool Updater::isSupported()
{
  return [NSBundle.mainBundle objectForInfoDictionaryKey:@"SUPublicEDKey"] != nil;
}

void Updater::start(bool automaticChecks)
{
  if (d->controller || !isSupported()) {
    return;
  }
  @autoreleasepool {
    d->delegate = [[SwerveUpdaterDelegate alloc] init];
    d->delegate.owner = this;
    d->controller = [[SPUStandardUpdaterController alloc] initWithStartingUpdater:NO
                                                                 updaterDelegate:d->delegate
                                                              userDriverDelegate:nil];
    SPUUpdater *updater = d->controller.updater;
    updater.automaticallyChecksForUpdates = automaticChecks;
    updater.updateCheckInterval = kCheckIntervalSeconds;
    [d->controller startUpdater];
    if (automaticChecks) {
      [updater checkForUpdatesInBackground];
    }
  }
}

void Updater::setAutomaticChecks(bool enabled)
{
  d->controller.updater.automaticallyChecksForUpdates = enabled;
}

void Updater::checkNow()
{
  @autoreleasepool {
    [d->controller checkForUpdates:nil];
  }
}
