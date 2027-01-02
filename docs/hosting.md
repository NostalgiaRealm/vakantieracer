# Hosting the game

`dist/web/` is the whole website: 184 plain files, 157 MB. The game runs in the player's browser, so the server only hands out files. No database, no Node.js, no special headers.

## On your own server

1. Build it (`npm ci`, `npm run build`) or unpack the `-web.zip` of a release.
2. Put the content of `dist/web/` in any folder of an HTTPS site. The address must end in `/`. All addresses inside are relative, so any folder name works.
3. Check the types below.

| extension | type | why |
|---|---|---|
| `.js` | `text/javascript` | with another type the browser refuses it |
| `.wasm` | `application/wasm` | with another type the game starts slower |
| `.json` | `application/json` | |
| `.gz` | `application/octet-stream`, **without** `Content-Encoding: gzip` | the game unpacks these itself |
| `.webm` | `video/webm` | the films |
| `.webp`, `.svg`, `.jpg` | the usual image types | |

- **HTTPS** is needed for controllers and saved games in some browsers. `http://localhost` works too.
- **Caching:** files in `src/`, `engine/` and `data/` have a hash in their name and never change: `Cache-Control: public, max-age=31536000, immutable`. `index.html`, `favicon.ico` and `assets/` keep their names: `no-cache`.
- **Errors:** never let a 404 or an error page be cached (`no-store`), and never answer a missing file with the start page.
- **Compression:** gzip for `.js`, `.css`, `.json`, `.wasm`, `.svg` and `.html`. Leave `.gz` and `.webm` alone.
- **Byte ranges** must work for `.webm`: Safari plays no film without them.
- **Request limits:** a first visit asks for 15 files up to the start screen and about 75 in all with the opening film and a race. On 429 or 503 the game waits, tells the player, and goes on.
- **Updates:** copy the new files first and `index.html` last, and keep the old files: open tabs still use them.

`tools/site/vakantieracer.conf` is a complete Nginx example with these rules.

## games.nostalgiarealm.com

| | |
|---|---|
| address | <https://games.nostalgiarealm.com/vakantieracer/> |
| folder | `/var/www/games.nostalgiarealm.com/vakantieracer`, owned by the upload account |
| route | `/etc/nginx/snippets/vakantieracer.conf`, from `tools/site/vakantieracer.conf` |
| 404 and 416 | the server's shared handlers; no `error_page` in the route |

First time: `tools/site/make-kit.sh` sends the release and the install script to the server, and the command it prints is run there once with sudo. It sets up the folder and the route, checks the game on the public address and only then places the card on Ready to Play. Later versions: `tools/deploy-website.sh`. After both: `tools/site/verify-live.sh`.
