#!/bin/bash
# SPDX-FileCopyrightText: (C) 2026 Swerve Developers
# SPDX-License-Identifier: MIT
#
# Usage: check-mac-outside-code.sh Swerve.app
# Checks that a program starting Swerve cannot make it look for plugins elsewhere.

bad=0
for name in swerve swerve-core; do
  log=$(QT_DEBUG_PLUGINS=1 QT_PLUGIN_PATH=/tmp/outside-a QT_QPA_PLATFORM_PLUGIN_PATH=/tmp/outside-b \
    "$1/Contents/MacOS/$name" -platformpluginpath /tmp/outside-c --version 2>&1)
  # Without this line the check below would pass for the wrong reason
  if ! grep -q "Contents/PlugIns" <<<"$log"; then
    echo "error: $name did not say where it looks for plugins:"
    echo "$log" | head -20
    bad=1
  fi
  if grep "/tmp/outside" <<<"$log"; then
    echo "error: $name looks for plugins outside the app"
    bad=1
  fi
done
if codesign -dv "$1" 2>&1 | grep -q 'flags=.*runtime' && [ -e "$1/Contents/PlugIns/tls/libqopensslbackend.dylib" ]; then
  echo "error: the Qt plugin that loads OpenSSL from outside the app is still there"
  bad=1
fi
[ $bad = 0 ] && echo "only looks for plugins inside the app"
exit $bad
