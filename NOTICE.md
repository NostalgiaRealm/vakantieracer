# Legal Notice and Attribution

Copyright (C) 2026 The vakantieracer contributors

This program is free software: you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later
version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A
PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with
this program in [LICENSE](LICENSE). If not, see
<https://www.gnu.org/licenses/>.

## Additional attribution term (GPL v3 section 7(b))

In accordance with section 7(b) of the GNU General Public License version 3,
the following reasonable legal notice and author attribution must be preserved
in the Appropriate Legal Notices displayed by any work that contains this
material (such as the Licence & source panel, interactive legal notice, or
documentation):

```text
Based on the Vakantie Racer decompilation by NL Retro Decomps
https://github.com/NL-Retro-Decomps/vakantieracer
```

## Earlier MIT-licensed versions

Versions of this repository published earlier under the MIT License retain
their original copyright and permission notice in
[LICENSES/MIT.txt](LICENSES/MIT.txt).

## This port

Changed by NostalgiaRealm in 2027: a page, menu and desktop program around the decompiled source, in `source/`, `port/web/`,
`port/menu/`, `electron/`, `tools/` and `game-data/`, under the same license (GPL-3.0-or-later). The files in `src/` are those of the
decompilation; `port/CMakeLists.txt` and `tools/build-menu.py` change lines in a copy while building. The source of every
release is at <https://github.com/NostalgiaRealm/Vakantie-Racer>.

Parts of others in the program:

- **Emscripten**, with its C library: MIT license, [LICENSES/emscripten.txt](LICENSES/emscripten.txt).
- **SDL3**, only its headers: zlib license, [LICENSES/SDL3.txt](LICENSES/SDL3.txt).
- **pas2js**, its run time library by Mattias Gaertner and the Free Pascal team: LGPL with the exception that a program linked
  with it may be under its own license; used here under the GPL, as the LGPL allows.
- **Steering wheel** for touch: CC0 drawing by looneybits, see `source/assets/touch/ATTRIBUTION.md`.

## Third-party material and exclusions

- **The original game**: This license does not cover *Vakantie Racer*, its
  data, or its box cover, which remain the property of their rights holders
  (Davilex or its successors). The decompilation contains no game data;
  this port has it in `game-data/`. Both are a fan project not affiliated with Davilex or its successors.
- **Other third-party material**: Any third-party notices and licenses remain
  unchanged under their own terms.
