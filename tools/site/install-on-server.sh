#!/bin/bash
# install-on-server.sh : run once with sudo on the web server, from the folder tools/site/make-kit.sh filled.
# 1. the game's folder, 2. the Nginx route: checked before it is used and put back on an error, 3. asks for every file at the public
# address, 4. only then the card on Ready to Play. Can be run again. Nothing else on the server is touched.
set -euo pipefail; [ "$(id -u)" = 0 ] || { echo 'run with sudo'; exit 1; }
D=$(cd "$(dirname "$0")" && pwd -P); W=/var/www/games.nostalgiarealm.com/vakantieracer; U=${SUDO_USER:-rick}; A=https://games.nostalgiarealm.com/vakantieracer/
S=/etc/nginx/snippets/vakantieracer.conf; V=/etc/nginx/sites-available/games.nostalgiarealm.com
L='    include /etc/nginx/snippets/vakantieracer.conf;'; N='    include /etc/nginx/snippets/grachtenracer.conf;'
(cd "$D" && sha256sum --quiet --strict -c SHA256SUMS)
if [ ! -e "$W" ]; then [ -s "$D/vakantieracer/index.html" ] || { echo 'the release is missing'; exit 1; }; mv "$D/vakantieracer" "$W"; fi
[ ! -L "$W" ]; chown -R "$U":www-data "$W"; find "$W" -type d -exec chmod 755 {} +; find "$W" -type f -exec chmod 644 {} +
B=$(mktemp -d /var/backups/vakantieracer.XXXXXX); cp -p "$V" "$B/vhost"; if [ -f "$S" ]; then cp -p "$S" "$B/snippet"; fi
back() { cp -p "$B/vhost" "$V"; if [ -f "$B/snippet" ]; then cp -p "$B/snippet" "$S"; else rm -f "$S"; fi; echo "$1; the old configuration is back"; exit 1; }
install -m 644 "$D/vakantieracer.conf" "$S"
if ! grep -qxF "$L" "$V"; then [ "$(grep -cxF "$N" "$V")" = 1 ] || back 'the place for the route was not found'; sed -i "s|^$N\$|&\n\n$L|" "$V"; fi
nginx -t || back 'Nginx refused the route'; systemctl reload nginx; sleep 2; echo "route ready, backup in $B"
while IFS= read -r f; do [ "${f%.gz}" != "$f" ] && [ -e "$W/${f%.gz}" ] && continue; u=${f#index.html}
curl -fsS --resolve games.nostalgiarealm.com:443:127.0.0.1 "$A$u" | cmp - "$W/$f" || { echo "$A$u does not answer as it should; no card placed"; exit 1; }
done < <(cd "$W" && find . -type f -printf '%P\n'); echo "every file answers: $A"
bash /opt/nostalgiarealm-wp/import/maintenance/add-vakantieracer/apply.sh
echo 'All done.'
