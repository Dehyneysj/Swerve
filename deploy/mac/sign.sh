#!/bin/bash
# SPDX-FileCopyrightText: (C) 2026 Swerve Developers
# SPDX-License-Identifier: MIT
#
# Usage: sign.sh <identity> Swerve.app
# Signs everything in the app with one certificate, from the inside out.
#
# The hardened runtime stops other programs from loading code into Swerve and
# using its Accessibility permission. Our certificate has no Apple team, so the
# programs that load Qt need an exception to load libraries without one.
set -euo pipefail
identity=$1
app=$2
entitlements=$(dirname "$0")/entitlements.plist
sign() { codesign --force --options runtime --timestamp=none --sign "$identity" "$@"; }

# This Qt plugin looks for OpenSSL outside the app. Qt uses the one for Apple's TLS instead.
rm -f "$app/Contents/PlugIns/tls/libqopensslbackend.dylib"

find "$app/Contents" -type f \( -name '*.dylib' -o -name '*.so' \) -print0 | while IFS= read -r -d '' f; do sign "$f"; done
sparkle="$app/Contents/Frameworks/Sparkle.framework"
sign "$sparkle/Versions/B/Autoupdate"
sign "$sparkle/Versions/B/Updater.app"
for framework in "$app"/Contents/Frameworks/*.framework; do sign "$framework"; done
for program in "$app"/Contents/MacOS/*; do
  [ "$(basename "$program")" = Swerve ] || sign --entitlements "$entitlements" "$program"
done
sign --entitlements "$entitlements" "$app"
codesign --verify --deep --strict --verbose=2 "$app"
