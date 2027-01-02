#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Collects the files of a release in release/VERSION/: the desktop packages that are there already, the web build, the
# source of the tag, and the checksums. It overwrites, and removes nothing. Then tools/kit/publish.sh VERSION.
set -euo pipefail
cd "$(dirname "$0")/.."
v=$(node -p "require('./package.json').version"); out=release/$v; name=Vakantie-Racer-$v
[ -z "$(git status --porcelain)" ] || { echo "commit first"; exit 1; }
mkdir -p "$out"
for f in release/"$name"-{linux-x86_64.AppImage,linux-x64.tar.gz,win-x64.exe,win-x64.zip} release/mac/"$name"-mac-{arm64,x64}.zip; do [ ! -e "$f" ] || mv "$f" "$out/"; done
[ "$(ls "$out" | grep -c -E 'AppImage|tar.gz|exe|zip')" -ge 6 ] || { echo "packages are missing"; exit 1; }
(cd dist/web && zip -qr -FS "../../$out/$name-web.zip" .)
mkdir -p work/license; cp dist/web/assets/licenses.txt work/license/LICENSE.txt; zip -qj "$out/$name-web.zip" work/license/LICENSE.txt
git archive --format=tar.gz --prefix="$name/" -o "$out/$name-source.tar.gz" "v$v"
(cd "$out" && sha256sum "$name"-* > SHA256SUMS.txt && cat SHA256SUMS.txt)
