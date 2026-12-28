#!/usr/bin/env python3
# SPDX-FileCopyrightText: (C) 2026 Swerve Developers
# SPDX-License-Identifier: MIT
"""Sign the packages of a release and write the update list each build reads.

Usage: make-appcasts.py VERSION PACKAGE_DIR NOTES_FILE KEY_FILE DOWNLOAD_URL
Writes appcast-*.xml into PACKAGE_DIR. Fails if a package is missing.
"""
import base64
import html
import pathlib
import re
import subprocess
import sys
from email.utils import formatdate

TARGETS = {
    # /passive shows only a progress bar, so Swerve is reopened by request
    "win-x64": (".msi", 'sparkle:os="windows" sparkle:installerArguments="/passive SWERVE_RELAUNCH=1"'),
    "macos-arm64": (".zip", 'sparkle:os="macos"'),
    "macos-x86_64": (".zip", 'sparkle:os="macos"'),
}


def sign(path, key):
    done = subprocess.run(
        ["openssl", "pkeyutl", "-sign", "-rawin", "-inkey", str(key), "-in", str(path)],
        check=True, capture_output=True)
    if len(done.stdout) != 64:
        raise SystemExit(f"unexpected signature for {path.name}")
    return base64.b64encode(done.stdout).decode()


def main(version, folder, notes, key, url):
    if not re.fullmatch(r"\d+\.\d+\.\d+", version):
        raise SystemExit(f"not a release version: {version}")
    folder = pathlib.Path(folder)
    items = [line.strip()[2:] for line in pathlib.Path(notes).read_text(encoding="utf-8").splitlines()
             if line.strip().startswith("- ")]
    listed = "".join(f"<li>{html.escape(item)}</li>" for item in items)
    for target, (suffix, attributes) in TARGETS.items():
        package = folder / f"swerve-{version}-{target}{suffix}"
        if not package.is_file():
            raise SystemExit(f"missing package: {package.name}")
        (folder / f"appcast-{target}.xml").write_text(f"""<?xml version="1.0" encoding="utf-8"?>
<rss version="2.0" xmlns:sparkle="http://www.andymatuschak.org/xml-namespaces/sparkle">
  <channel>
    <title>Swerve</title>
    <item>
      <title>Swerve {version}</title>
      <pubDate>{formatdate(usegmt=True)}</pubDate>
      <sparkle:version>{version}.0</sparkle:version>
      <sparkle:shortVersionString>{version}</sparkle:shortVersionString>
      <description><![CDATA[<ul>{listed}</ul>]]></description>
      <enclosure url="{url}/{package.name}" length="{package.stat().st_size}" type="application/octet-stream"
        {attributes} sparkle:edSignature="{sign(package, key)}"/>
    </item>
  </channel>
</rss>
""", encoding="utf-8")
        print(f"{target}: {package.name}")


if __name__ == "__main__":
    main(*sys.argv[1:])
