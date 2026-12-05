# EchoThai split: handoff (2026-12-04)

EchoThai is the firmware for Metalio devices only. It carries read aloud (Thai TTS).
CrossPoint Thai never gets EchoThai code.

License decision (2026-12-04): the firmware includes wolfSSL (GPL-2.0-or-later; see
`licenses/README.md`), so a closed binary is not allowed. The owner chose: firmware
source is public under GPLv3 (repo `thaitop/echothai` to be made public); the voice
file `somjeed.vtts` is not part of the firmware and is distributed separately under
CC BY-NC-ND 4.0 with a Thai summary (`licenses/somjeed-voice.md`). The training code
stays private. Never commit a `.vtts` file or training
data to this repository.

## Where the work is

- Worktree: `../crosspoint-thai-eink4plus-up`, branch `echothai/read-aloud` (local only,
  never pushed). It starts from `85132f7f` (thai-eink4plus, th5).
- Commits, oldest first:
  - `37857c41` docs: design and plan
    (`docs/superpowers/specs/2026-12-04-plus-read-aloud-design.md`, read its "As built" part)
  - `ea1fb92e` vendored vtts (`lib/Vtts`, see `lib/Vtts/PIN`)
  - `55dd001d` sentence splitter; `791a39c5` PCM ring, resampler, stream header
  - `2af5e0b8` volume keys (HAL)
  - `5b80dbd2` engine; `c34b6828` reader session, highlight, control bar
  - `7f1d30b5` screen-off listening; `9c104de3` listening screen
  - `7e447876` handoff review fixes
- Decision ledger (rulings, deferred minors):
  `.superpowers/sdd/2026-12-04-plus-read-aloud/progress.md` (git-ignored, copy it before
  cleaning the worktree).
- FreeInk SDK: the firmware pins `7c15d42` (volume keys vs bezel keys), on the public
  fork `thaitop/freeink-sdk` branch `echothai` (`.gitmodules`).
- Voice: `/voice/somjeed.vtts` on the SD card. It is built in the private
  training repository (latent padded to 112).

## Shared code that EchoThai changes (owner: never port to CrossPoint Thai)

- `lib/hal/HalPowerManager`: `Lock` is counted.
- `src/main.cpp`: a claimed short Power press leaves only a hold longer than 400 ms to sleep.
- `src/activities/Activity.h`, `ActivityManager`: `claimsPowerClick()`, `requestsSleep()`.
- `platformio.ini`: base `lib_ignore` no longer lists `Vtts` (the Plus is the only env).

## What the split still needs

1. **Repository (done 2026-12-04):** private `thaitop/echothai`, branch `main`, full
   history. The build has only `metalio_eink4_plus`; upstream release workflows are gone.
   When merging CrossPoint Thai, keep the deletion for conflicts in removed envs or files.
   Still stale: `docs/contributing/` build examples,
   `scripts/firmware_size_history.py` (`--env` default), `scripts/git_branch.py` env list.
   CI `pio check` now runs on the Plus env and is not yet proven; CI runs only on
   `develop` pushes and pull requests.
2. **SDK (done 2026-12-04):** `7c15d42` is on `thaitop/freeink-sdk` branch `echothai`.
3. **Name and version (done 2026-12-04):** version `<CrossPoint version>-et<N>`
   (`[crosspoint] echo_release`), release tags `et-<N>` (`src/network/EchoRelease.h`).
   `src/ProductName.h` names the boot and sleep screens, hotspot, DHCP and mDNS
   hostnames and the download User-Agent; USB names are in `platformio.ini`; web page
   titles and header say EchoThai. Kept as CrossPoint on purpose: `STR_CROSSPOINT` (the
   KOReader sync server type), CrossPoint Sync and Calibre plugin names, the Calibre
   discovery reply `crosspoint (on ...)`, `FirmwareIdentity` family, WebDAV owner,
   `/.crosspoint` SD paths, the plugin User-Agent `CrossPoint`, and the SDK OPDS
   User-Agent (`OpdsImplicitAuth.cpp`). Still CrossPoint: user docs
   (`docs/webserver.md`, `docs/troubleshooting.md`, `USER_GUIDE.md`).
4. **Updates (OTA) and releases (moved to GitHub 2026-12-04):** like CrossPoint Thai.
   The firmware reads `https://api.github.com/repos/thaitop/echothai/releases/latest`
   (`src/network/OtaUpdater.cpp`) and takes asset `echothai-et-<N>-metalio_eink4_plus.bin`.
   This needs the repository to be public. A device only takes a higher `et-<N>`; to roll
   back, publish older code under a higher number. Devices on et-2 or earlier read the
   old Cloudflare R2 host: flash them over USB (only the owner's Plus had it).
   The Cloudflare R2 bucket, Worker and Pages project are deleted (2026-12-04).
   Order: make the repository public before the first GitHub release; until then the
   API answers 404 and devices report a failed update check.
   A broken OTA download resumes against GitHub's CDN URL, which expires after a few
   minutes; a late resume fails with "update failed" and the user starts again.

   Publish a release:
   1. Set `[crosspoint] echo_release = N` in `platformio.ini`, commit, push to `main`.
   2. `gh release create et-<N> --prerelease --target main --title et-<N> --notes "..."`
      The flasher page shows the "- " bullets under a `มีอะไรใหม่:` line of the notes
      (indent a bullet for a sub-item, `**bold**` works); the list ends at the first
      other line. Without that line the page shows no list (the workflow warns).
   3. `.github/workflows/release-echothai.yml` builds the Plus firmware, checks its
      version, attaches the OTA image, the factory image and `LICENSE.txt`
      (`scripts/build_release_license.py`), promotes the release to latest, and runs
      `pages-flasher.yml`. A failed run leaves a pre-release, which OTA ignores.
   4. On a device with a lower `et-<N>`: Settings > Check for updates.
5. **Flasher (moved to GitHub Pages 2026-12-04):** https://thaitop.github.io/echothai/,
   for the Plus only, cut down from the CrossPoint Thai flasher (no model picker, no
   install counter, no "what's new"). The page is `flasher/` (not `web-flasher/`, so
   merges from CrossPoint Thai do not touch it). `.github/workflows/pages-flasher.yml`
   copies it with the latest et-* release's files, and `flasher/assemble.py` splits the
   factory image into `boot.bin` (up to nvs) and `app.bin` (from 0xE000), so an install
   keeps nvs (device secret), and writes `flasher.json`. The OTA image is served as
   `firmware.bin` (SD-card update) and `LICENSE.txt` is linked. After a change to
   `flasher/` only, run the workflow by hand (Actions > Deploy Web Flasher).
   Turn on Pages once: Settings > Pages > Source: GitHub Actions (public repo needed).
   The About screen (`ECHOTHAI_NOTICES_URL`) and the web footer name this URL.
   The owner flashed et-2 from the Cloudflare version and it worked.
6. **Credits screen and licenses (built 2026-12-04):** About ends with rows for the
   license (GPLv3, no warranty), the source, the notices page, CrossPoint (MIT), FreeInk
   SDK (MIT), vtts (Apache-2.0), the voice (CC BY-NC-ND 4.0) and its data (PyThaiNLP
   Som-TTS; CC BY 4.0 in the notices). The web footer and the flasher page carry the
   GPLv3 notice and source link. Each release attaches `LICENSE.txt`.
   `licenses/somjeed-voice.md` is the voice license with a Thai summary.
   Before making the repo public (done 2026-12-04): gitleaks 8.30.1 scanned all 1811
   commits, no leaks; `README.md` rewritten for EchoThai. Do not share the flasher link before the repo is public and
   the first GitHub release (et-3) is out.
7. **EPDiy and other LGPL parts:** no longer needed: with the firmware source public
   under GPLv3, users can rebuild and relink.
8. **Voice delivery (built 2026-12-04):** the owner chose a download on the flasher page
   (`#voice`), not an on-device download (no flash or Thai-string room for it). The zip
   `echothai-voice.zip` holds `voice/somjeed.vtts` and `voice/LICENSE-somjeed.md`
   (a copy of `licenses/somjeed-voice.md`), plus `voice/th_en.bin` (somjeed's
   `corpus/data/th_en.bin`, English words read as Thai) and `voice/LICENSE-th_en.md` (a copy of
   `licenses/th-en-table.md`); users unzip it to the SD root or upload it in the device's file
   transfer page. It is an asset of release `voice-1`, which stays a **pre-release** so it never
   becomes "latest" (OTA reads latest; the release workflow skips tags that are not `et-*`).
   The voice must be the latent-padded one the owner uses (`somjeed112.vtts` = `final-pad.vtts`,
   2517168 bytes, sha256 `59be32f9...`), renamed
   `somjeed.vtts` in the zip. The unpadded `final.vtts` runs slower than real time on the
   Plus (RTF ~1.3). Not uploaded yet: the owner uploads it when ready.
   The same zip also holds the English voice (owner, 2026-12-05: one zip, it is only a few MB):
   `voice/vtts-en-nuen-m-v0.11.q8.vtts` and `voice/lex_en.bin` (SHA-256 in
   `licenses/README.md`), `voice/LICENSE-nu-en.txt` (`licenses/Apache-2.0.txt` followed by
   `lib/Vtts/NOTICE`) and `voice/LICENSE-en-voice.md` (a copy of `licenses/en-voice.md`).
   A new voice: zip it the same way, `gh release create voice-<N> --prerelease`, and change
   the link in `flasher/index.html`. The missing-voice popup now names the path
   (`STR_VOICE_MISSING`, ships with et-3).

## Limits to know

- Flash: 98.4% of the 6.25 MB app partition (about 104 KB left). The credits screen and
  new strings need room: drop features or change the partition table.
- Thai i18n blob is full (6 bytes left). New Thai strings need room first.
- RAM: with the voice loaded about 49 KB internal heap is free; PNG images (60 KB) do not
  decode until read aloud is closed.
- Not yet measured: battery drain per hour with the screen off.

## Before going back to CrossPoint Thai on the Plus

The Plus runs this EchoThai build. To return it to public firmware, flash th5 (or later)
from the web flasher or SD card.
