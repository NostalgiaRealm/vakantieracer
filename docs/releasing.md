# Releasing

1. Version in `package.json`, a section in `CHANGELOG.md`, notes in `docs/releases/VERSION.md`. Commit.
2. `npm run build`, then the checks of [functional-parity.md](functional-parity.md#how-to-repeat).
3. `npm run desktop:win`, `npm run desktop:linux`, `node tools/kit/dist-mac.mjs --name Vakantie-Racer-VERSION`. Both Windows packages under Wine: `tools/kit/check-wine.sh`.
4. Tag `vVERSION`. Push the commit and the tag to both hosts.
5. `tools/package-release.sh`: collects the files in `release/VERSION/` with the web build, the source and `SHA256SUMS.txt`.
6. `tools/kit/publish.sh`: uploads to GitHub and GitLab and compares every file there without signing in.
7. Website: [hosting.md](hosting.md).
