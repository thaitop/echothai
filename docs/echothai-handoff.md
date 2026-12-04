# EchoThai split: handoff (2026-12-04)

EchoThai is the planned closed-source firmware for Metalio devices only. It carries
read aloud (Thai TTS). CrossPoint Thai stays public and never gets EchoThai code.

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
- Voice: `/voice/somjeed.vtts` on the SD card. It is built from `~/Documents/GitHub/somjeed`
  (`build/kaggle/out/joint/final.vtts`, latent padded to 112).

## Shared code that EchoThai changes (owner: never port to CrossPoint Thai)

- `lib/hal/HalPowerManager`: `Lock` is counted.
- `src/main.cpp`: a claimed short Power press leaves only a hold longer than 400 ms to sleep.
- `src/activities/Activity.h`, `ActivityManager`: `claimsPowerClick()`, `requestsSleep()`.
- `platformio.ini`: base `lib_ignore` no longer lists `Vtts` (the Plus is the only env).

## What the split still needs

1. **Repository (done 2026-12-04):** private `thaitop/echothai`, branch `main`, full
   history. The build has only `metalio_eink4_plus`; upstream release workflows are gone.
   When merging CrossPoint Thai, keep the deletion for conflicts in removed envs or files.
   Still stale: `README.md`, `docs/contributing/` build examples,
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
   User-Agent (`OpdsImplicitAuth.cpp`). Still CrossPoint: web footer (item 6), user docs
   (`docs/webserver.md`, `docs/troubleshooting.md`, `USER_GUIDE.md`).
4. **Updates (OTA) (done 2026-12-04):** Worker deployed; et-1 to et-2 OTA passed on the
   Plus. The firmware reads
   `<ota_host>/latest.json` (`[crosspoint] ota_host` in `platformio.ini`), served from R2
   bucket `echothai-releases` by the Worker in `release-host/`. A device only takes a
   higher `et-<N>`; to roll back, publish older code under a higher number. A device
   still on a `-th` build accepts CrossPoint Thai OTA: flash it over USB.

   First setup (once):
   1. In the Cloudflare dashboard, turn on R2 (it needs a payment method, even on the
      free plan).
   2. `cd release-host && npx wrangler login` (if not logged in).
   3. `npx wrangler r2 bucket create echothai-releases`
   4. `npx wrangler deploy`. The URL it prints must equal `ota_host`; if not, change
      `ota_host` and rebuild.
   5. `curl -sI <ota_host>/latest.json` answers 404 until the first release.

   Publish a release:
   1. Raise `[crosspoint] echo_release` in `platformio.ini` (the script refuses a
      number that is already published).
   2. `pio run -e metalio_eink4_plus`
   3. `python3 scripts/publish_release.py --dry-run`, then without `--dry-run`.
   4. `curl -s <ota_host>/latest.json` shows the new tag.
   5. On a device with a lower `et-<N>`: Settings > Check for updates.
5. **Flasher (done 2026-12-04):** deployed; owner flashed et-2 to the Plus from it. A public
   page on Cloudflare Pages (project `echothai`, https://echothai.pages.dev) for
   the Plus only, cut down from the CrossPoint Thai flasher (no model picker, no install
   counter, no "what's new"). The page is `flasher/` (not `web-flasher/`, so merges from
   CrossPoint Thai do not touch it). It reads `flasher.json` and the firmware from the
   release host (`RELEASE_HOST` in `flasher/flasher.js` must equal `ota_host`); the
   Worker sends `access-control-allow-origin: *`, and `?sd` makes the firmware a
   `firmware.bin` download for SD-card updates. `publish_release.py` also uploads, per
   release, `et-<N>/echothai-et-<N>-boot.bin` (bootloader and partition table, up to
   nvs) and `-app.bin` (from 0xE000), split from `firmware.factory.bin`, so an install
   keeps nvs (device secret); then `flasher.json` (ESP Web Tools manifest) before
   `latest.json`.
   First deploy (done):
   1. `cd release-host && npx wrangler deploy` (CORS and `?sd`).
   2. `python3 scripts/publish_release.py --force` to add the flasher files to the
      published et-2 (the local build matched it byte for byte on 2026-12-04; check
      again with `cmp` before using `--force`).
   3. From the repository root: `npx wrangler pages project create echothai
      --production-branch main`, then `npx wrangler pages deploy flasher
      --project-name echothai --branch main`. If `echothai` is taken, Pages gives
      another subdomain; nothing in the code depends on it.
   Page changes need only step 3's deploy. Do not share the link before items 6 and 7.
6. **Credits screen and licenses:** ship in the firmware the MIT notices (CrossPoint,
   FreeInk SDK), Apache-2.0 vtts (`lib/Vtts/LICENSE`, `NOTICE`) and the Som-TTS CC BY 4.0
   credit (in `lib/Vtts/NOTICE`). `scripts/build_release_license.py` already adds the vtts
   files to the release LICENSE.
7. **EPDiy (LGPL-3.0, static link):** its modified sources are public in
   `thaitop/freeink-sdk`. A closed binary still has to let users relink with a changed
   EPDiy (for example by shipping object files). Make that plan before the first release.
8. **Voice delivery:** how users get `somjeed.vtts` on the SD card (download page, flasher).
   The missing-voice popup does not say the path.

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
