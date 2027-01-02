#!/bin/bash
# check-route.sh [route] : the website's Nginx route in a container, asked for every file of dist/web.
# Run it after a change of the route or a new kind of file. Needs podman; downloads the nginx image once.
set -uo pipefail
cd "$(dirname "$0")/../.."; route=$(realpath "${1:-tools/site/vakantieracer.conf}")
W=$(mktemp -d); podman=podman; command -v podman >/dev/null || podman="distrobox-host-exec podman"
trap '$podman rm -f vakantieracer-route >/dev/null 2>&1; rm -rf "$W"' EXIT
cp "$route" "$W/route.conf"; echo 'add_header X-Content-Type-Options nosniff;' > "$W/security-headers.conf"
echo 'server { listen 80; include /etc/nginx/snippets/route.conf; }' > "$W/default.conf"
$podman run -d --name vakantieracer-route --security-opt label=disable -p 127.0.0.1:8791:80 -v "$PWD/dist/web:/var/www/games.nostalgiarealm.com/vakantieracer:ro" \
  -v "$W/default.conf:/etc/nginx/conf.d/default.conf:ro" -v "$W/route.conf:/etc/nginx/snippets/route.conf:ro" \
  -v "$W/security-headers.conf:/etc/nginx/snippets/security-headers.conf:ro" docker.io/library/nginx:1.26 >/dev/null || exit 1
sleep 2; bad=0; n=0; A=http://127.0.0.1:8791/vakantieracer/
while IFS= read -r f; do n=$((n+1)); curl -fsS "$A${f#index.html}" | cmp -s - "dist/web/$f" || { echo "FAIL $f"; bad=1; }; done < <(cd dist/web && find . -type f -printf '%P\n')
type=$(curl -sI "$A$(cd dist/web && ls data/films/*.webm | head -1)" | tr -d '\r' | sed -n 's/^Content-Type: //p'); [ "$type" = video/webm ] || { echo "FAIL film type $type"; bad=1; }
[ $n -gt 0 ] && [ $bad = 0 ] && echo "route ok, $n files" || { echo "ROUTE FAILED"; exit 1; }
