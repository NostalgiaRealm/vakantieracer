#!/bin/bash
# Sends the release, the Nginx route and the install script to the web server, for the first time only. The card's files go to the
# website project (add-vakantieracer there). Later versions: tools/deploy-website.sh.
set -euo pipefail
cd "$(dirname "$0")/../.."
host=${GAME_HOST:-Debian}; kit=vakantieracer-install
(cd tools/site && sha256sum vakantieracer.conf install-on-server.sh > SHA256SUMS)
ssh "$host" "mkdir -p ~/$kit/vakantieracer"
rsync -t tools/site/{vakantieracer.conf,install-on-server.sh,SHA256SUMS} "$host:$kit/"
GAME_PATH="$(ssh "$host" 'echo $HOME')/$kit/vakantieracer" tools/deploy-website.sh
echo "Run once on the server: sudo bash ~/$kit/install-on-server.sh"
