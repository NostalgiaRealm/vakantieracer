#!/bin/bash
# deploy-website.sh [--dry-run]: puts dist/web on the website. New files first, index.html last and
# at once; the files of older versions stay for open tabs and a rollback.
# GAME_HOST (ssh name) and GAME_PATH (the game's own folder there) can be set.
set -euo pipefail
cd "$(dirname "$0")/.."
host=${GAME_HOST:-Debian}; path=${GAME_PATH:-/var/www/games.nostalgiarealm.com/vakantieracer}
case "$path" in /*/vakantieracer) ;; *) echo "refusing $path"; exit 1 ;; esac
staged=work/deploy; rm -rf work/deploy; mkdir -p work/deployed; cp -al dist/web "$staged"
rm -f "$staged/index.html"; cp dist/web/index.html "$staged/index.html"
find "$staged" -type f \( -name '*.js' -o -name '*.css' -o -name '*.json' -o -name '*.wasm' -o -name '*.svg' -o -name '*.html' \) \
  -exec sh -c 'gzip -9nc "$1" > "$1.gz"; touch -r "$1" "$1.gz"' _ {} \;
rsync -rtz --checksum --chmod=D755,F644 --info=stats1 ${1:-} --exclude='/index.html*' "$staged/" "$host:$path/"
[ -n "${1:-}" ] && exit 0
ssh "$host" "cat '$path/index.html' 2>/dev/null" > "work/deployed/before-$(date +%F-%H%M%S).html" || true
scp -pq "$staged/index.html" "$host:$path/.index.new"; scp -pq "$staged/index.html.gz" "$host:$path/.index.new.gz"
ssh "$host" "cd '$path' && chmod 644 .index.new .index.new.gz && mv .index.new.gz index.html.gz && mv .index.new index.html && ls"
