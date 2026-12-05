# Firmware licenses

EchoThai is free software under the GPLv3 and comes with no warranty.
CrossPoint's original code uses the MIT license in the root `LICENSE` file.
Third-party code and assets keep their own licenses.
The combined firmware executable uses GPLv3 because it includes wolfSSL.

The release `LICENSE` file includes the full license texts and third-party notices.
Short references in the source point to the notices in this directory.
These notices do not change the original licenses or grant extra permissions.

## Source for a release

Corresponding Source means the source and scripts needed to rebuild the firmware.
GitHub provides a source archive for each release tag.
That archive contains CrossPoint's code and patches, but it omits submodule contents and downloaded libraries.

The release `LICENSE` identifies the source revision and the SDK revision.
It also lists the source packages for the libraries that PlatformIO downloads.
Keep these sources and this license file available with the firmware downloads.

To build the same source revision:

1. Clone the repository with `git clone --recursive https://github.com/thaitop/echothai.git`.
2. Select the source revision named in the release `LICENSE` with `git checkout <revision>`.
3. Download the matching SDK with `git submodule update --init --recursive`.
4. Follow `docs/contributing/getting-started.md` for the build tools.
5. Build with `pio run -e metalio_eink4_plus`.

`platformio.ini` selects the platform, dependency versions, build flags, and patch scripts.
The source packages listed in the release file include third-party code that the GitHub source archive omits.
The `scripts/` directory contains CrossPoint's changes to those dependencies.

## Third-party material

| Material | License and notices |
| --- | --- |
| wolfSSL and wolfCrypt | GPL-2.0-or-later. CrossPoint selects GPLv3 for the combined firmware. |
| Arduino-ESP32 and WebSockets | LGPL-2.1-or-later, with separate terms for some framework files. |
| NimBLE-Arduino, PNGdec, and JPEGDEC | Apache-2.0 and the applicable upstream notices. |
| ArduinoJson, SdFat, QRCode, Expat, and miniz | MIT and the original copyright notices. |
| uzlib | Zlib-style terms in the source files. |
| FreeInk SDK | MIT, with separate licenses for third-party code and assets. |
| FreeType | FreeType License in `freeink-sdk/libs/font/FreeInkFont/third_party/freetype/FTL.TXT`. |
| stb_truetype | MIT or its public-domain alternative. |
| ESP-IDF | Apache-2.0 and separate terms for some components. |
| GCC runtime libraries | Their source grants include the GCC Runtime Library Exception. |
| Copied utilities, browser code, and Unicode data | `borrowed-code.txt`. |
| Built-in fonts and SD card fonts | `fonts.txt`. |
| Hyphenation data | `hyphenation.txt`. |
| Lucide and Feather icons | `freeink-sdk/libs/assets/Icons/lucide/LICENSE`. |
| vtts (read aloud runtime) | Apache-2.0, `lib/Vtts/LICENSE` and `lib/Vtts/NOTICE`. |
| Voice file `somjeed.vtts` | Not part of the firmware. Distributed separately under CC BY-NC-ND 4.0: `somjeed-voice.md`. |
| English words table `th_en.bin` (also `test/vtts_thai_frontend/th_en.bin`) | Not part of the firmware. Distributed with the voice under CC BY 4.0, with the CMUdict BSD-2 notice: `th-en-table.md`. |
| English voice `vtts-en-nuen-m-v0.11.q8.vtts` | Not part of the firmware. vtts v0.11.0 voice nu-en by tuanpmt, Apache-2.0 (`Apache-2.0.txt`, notice in `lib/Vtts/NOTICE`). SHA-256 `8aac3fd8d8341a54cac2202ca1ca1809a6c1ab0b9d0cdf3cc1c9f347027cb490`. |
| English lexicon `lex_en.bin` | Not part of the firmware. Built by vtts from the CMU Pronouncing Dictionary, BSD-2-Clause (notice in `th-en-table.md`). SHA-256 `334d4ddddea0032d39f75346fb455f1a960f23725561d2bd8e1b29c39ac25c2a`. |

The release file includes the notices from the installed dependency versions.
Keep original notices when you update or copy third-party code.
If you change third-party code, identify the changes under its license terms.

## Fonts and data

Font licenses apply to converted fonts and subsets as well as the source fonts.
Keep `fonts.txt` with font copies that you distribute.
The font release workflow attaches the same notices as a release asset named `LICENSE`.
If you update the catalog or source fonts, update `fonts.txt` from the original font notices.

A Reserved Font Name is a name that the font owner protects.
Format conversion can require a new font name or permission from the owner.
The notices do not grant permission to use a reserved name.

Russian, Swedish, and Ukrainian hyphenation patterns use LPPL terms.
Their compatibility with the combined GPL firmware remains an open question.
The source requirements for some platform binary libraries also remain open.
Keep these questions separate from the notice changes.

## Release files

Run `python3 scripts/build_release_license.py --env <environment> --output <path>` after the firmware build.
The script reads the installed dependency notices and writes one release `LICENSE` file.
It does not download packages or create another source archive.

The release workflow (`.github/workflows/release-echothai.yml`) runs it and attaches `LICENSE.txt` to each release.
The flasher page (thaitop.github.io/echothai) links to the latest release's file.
The About screen and the web footer name the source repository and the flasher page.
