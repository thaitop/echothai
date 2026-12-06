# Product

<!-- impeccable:product-schema 1 -->

## Platform

web

## Users

Thai readers who own a Metalio E-Ink4-Plus e-reader. Some already run CrossPoint ภาษาไทย; others run stock firmware. They arrive on a computer with Chrome or Edge, want to hear what the Thai read-aloud voice sounds like, and then install EchoThai over USB from the browser.

## Product Purpose

The web flasher for EchoThai: the launch page that lets an owner hear the on-device Thai read-aloud voice, then install the firmware in one click (ESP Web Tools over Web Serial), or fall back to an SD-card update, and download the separate voice pack.

Success: the visitor believes the Thai voice is good and runs on the device without internet, then installs without fear and finishes the after-install setup (language, clock, voice files on SD).

## Positioning

The only firmware that reads Thai books aloud on the E-Ink4-Plus itself, offline, with sentence highlighting and page turns. Built on CrossPoint ภาษาไทย, so everything from it is still there.

## Operating Context

- Visitor is on a desktop/laptop with Chrome or Edge over https (Web Serial). Mobile visitors can read and listen but cannot flash.
- Flash takes about 1–2 minutes; the cable must not be pulled. Settings and books on the device are kept.
- After the first install, later updates come over Wi-Fi from the device (Settings → General). A device still on CrossPoint ภาษาไทย must install EchoThai from this page first.
- Release number, size, date and "มีอะไรใหม่" come from `flasher.json`, written per release by `assemble.py`.

## Capabilities and Constraints

- Plain static HTML/CSS/JS served by GitHub Pages (`.github/workflows/pages-flasher.yml`). No build step, no framework.
- `flasher.js` and `samples.js` hook into the page through `data-*` attributes and ids (`flash-dialog`, `data-flash`, `data-flash-start`, `data-release`, `data-release-info`, `data-sd`, `data-sd-download`, `data-license-link`, `data-flash-unsupported`, and the sample players: `data-player`, `data-play`, `data-sample`, `data-at`, `data-time`). These must keep working.
- Supports only Metalio E-Ink4-Plus (ESP32-S31, 684 × 1216 panel).
- Copy may be cut or reorganised, but facts must stay as they are and no new claims may be added.

## Brand Commitments

- Name: EchoThai. Thai voice name: ส้มจี๊ด. English voice: nu-en.
- Visual system is pinned by the owner in `DESIGN.md` (warm-grey canvas, signal orange, violet, halftone dots, 40px tiles, Kanit + Anuphan). Caldera's logos and copy are not used.
- Not affiliated with Metalio or any maker, and not an official CrossPoint release; this disclaimer must stay.

## Evidence on Hand

- Audio samples: `audio/th-rain.mp3`, `audio/th-dialogue.mp3` (ส้มจี๊ด), `audio/en-library.mp3` (nu-en), made with the same voice files and text front end as the device.
- Device screenshots (684 × 1216): `images/readaloud.png`, `readaloud-speed.png`, `readaloud-screenoff.png`, `library.png`, `home-ledger.png`, `home-calendar.png`, `home-shelf.png`, `home-today.png`.
- No testimonials, user counts, benchmarks or press exist. Do not invent them.

## Product Principles

1. Let the voice prove itself: listening comes before any claim.
2. Installing must feel safe: say what is kept, how long it takes, and what not to do.
3. Thai first: every word in Thai, typeset so marks never clip.
4. Licenses are part of the product: voice and firmware licenses stay visible and accurate.

## Accessibility & Inclusion

WCAG AA contrast. Audio samples have labelled play buttons and a seek slider, with native controls when JavaScript is off; the flash dialog keeps focus management and live updates.
