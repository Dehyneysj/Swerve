#!/bin/bash
# SPDX-FileCopyrightText: (C) 2026 Swerve Developers
# SPDX-License-Identifier: MIT
#
# Usage: check-mac-signature.sh Swerve.app
# With the hardened runtime on, macOS only loads libraries signed by the same
# team. An ad-hoc signature has no team, so such an app crashes at launch.
# GitHub's Macs run it anyway, so running the app there does not show this.

bad=0
count=0
for code in "$1" "$1"/Contents/MacOS/* "$1"/Contents/Frameworks/*; do
  [ -e "$code" ] || continue
  if ! info=$(codesign -dv "$code" 2>&1); then
    echo "not signed: $code"
    bad=1
    continue
  fi
  count=$((count + 1))
  flags=$(grep -o 'flags=[^ ]*' <<<"$info")
  echo "$flags ${code##*/}"
  if [[ $flags == *adhoc* && $flags == *runtime* ]]; then
    echo "error: hardened runtime without a signing certificate, macOS will not start it: $code"
    bad=1
  fi
done
# Our own certificate has no team either, so the programs need an exception.
if codesign -dv "$1" 2>&1 | grep -q 'flags=.*runtime' && codesign -dv "$1" 2>&1 | grep -q 'TeamIdentifier=not set'; then
  for program in "$1"/Contents/MacOS/*; do
    if ! codesign -d --entitlements - --xml "$program" 2>/dev/null | grep -q disable-library-validation; then
      echo "error: would not be allowed to load Qt: $program"
      bad=1
    fi
  done
fi
[ "$count" -gt 0 ] || { echo "error: nothing to check in $1"; bad=1; }
exit $bad
