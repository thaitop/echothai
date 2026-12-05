# Flasher page as a launch page

Date: 2026-12-05. Status: approved by owner.

## Why

EchoThai is the first e-reader firmware that reads Thai books aloud on the
device. The flasher page (`flasher/`, https://thaitop.github.io/echothai) still
reads like an install page: its first screen shows the four Home themes, and
nothing on it lets a visitor hear the voice or see the read-aloud screen. Many
features were added after the page was made (read-aloud capsule bar and speed
panel, English voice, English words in Thai text, library rows with covers,
long press to start read aloud).

The main reader is someone who does not own the firmware yet, or is not sure.
The page must make them want it. People who come only to install must still
find the steps easily.

## Goals

- The first screen sells read aloud: a play button for the somjeed voice and a
  real screenshot of the read-aloud screen.
- Visitors hear only the best case: 2–3 short clips chosen by the owner by ear.
- A features section shows what else is new, with real device screenshots.
- The install and voice-file sections stay, and the voice section also offers
  the English voice files.

## Non-goals

- Typing your own text and hearing it in the browser (no vtts in WASM).
- A separate install page. It stays one page, one link to share.
- Changes to `flasher.js` install logic, `assemble.py`, or the firmware.

## Anti-goals

- A clip where somjeed mispronounces a word or pauses strangely. One bad clip
  undoes the point of the page.
- Audio recorded from the device speaker: it sounds thin and is not how the
  voice really sounds.
- A heavy page: clips are small and load only when played (`preload="none"`).

## Approaches

1. **Rework the existing page (chosen).** Edit `flasher/index.html` and
   `style.css` in place: read aloud first, then features, then install and
   voice files. One link, little change to JS and workflows. The page gets
   longer; the "ติดตั้งเลย" button jumps to the install part.
2. Split into a launch page and `install.html`. Each page is shorter, but
   `flasher.js` and the `#install-eink4plus` links change, there are two pages
   to maintain, and a convinced visitor must open another page to install.
3. Dropped: host the sample clips as GitHub release assets. It adds a release
   dependency for no gain.

Owner chose 1.

## Design

### Page order

1. **Hero.** Headline as today. Next to it, the read-aloud screenshot (sentence
   highlight, capsule bar). Two actions: "▶ ฟังเสียงส้มจี๊ด" (plays the first
   clip) and "ติดตั้งเลย".
2. **Listen.** The chosen clips (2–3). Each shows its text beside a play
   button, so the visitor can follow along. Likely: a Thai novel passage, a Thai
   sentence with English words, an English passage (nu-en voice).
3. **Features.** Short items, each with a screenshot where it helps:
   - read aloud with sentence highlight, capsule bar and speed panel
   - screen-off listening
   - English books read with an English voice; English words in Thai text
   - long press the shortcut key to start read aloud
   - four Home themes (the current fan of screenshots moves here)
   - library rows with cover and reading progress
4. **Install** (unchanged steps, OTA note, SD-card fallback).
5. **After install** and **voice files**: Thai zip as today, plus the English
   files.
6. Disclaimer and footer, unchanged except voice licenses for the English files.

### Sample clips

- Made on the computer from the same voice files and the same text front-end
  as the device, so they match what a buyer hears (minus the speaker).
- I write 6–8 candidate texts of different kinds; the owner listens and picks
  2–3. The page shows the exact text of each clip.
- Stored in `flasher/audio/`, mono Opus or MP3, about 100 KB each.
- License note under the clips: they are output of the somjeed voice
  (CC BY-NC-ND 4.0) and nu-en (Apache-2.0).

### Screenshots

Taken from the device over serial (`CMD:SCREENSHOT`), as the Home theme images
were, stored in `flasher/images/` at 684 × 1216. Needed: read-aloud screen with
highlight and capsule bar, speed panel, library rows. The owner's device must be
connected for this.

### English voice download

Owner decision: one zip, `echothai-voice.zip` in release `voice-1`, with both the Thai and
the English voice files and their licenses (the English files add about 4.3 MB). The page
lists the SD paths from `src/readaloud/VoiceFile.cpp:9-10`.

### Going live

`pages-flasher.yml` deploys the page only with the latest `et-*` release, and
there is none yet. The new page goes live with the first release. Nothing
before that.

## Left to the builder

- Exact wording of the Thai copy (plain, short, same tone as today).
- Which host tool makes the clips. Preferred: build from this repo's
  `lib/vtts` so the Thai front-end (overrides, `th_en.bin`) matches the device;
  the `somjeed` repo's `text_ids`/`vtts_ids` tools are a fallback if they give
  the same text processing.
- Player detail: one clip plays at a time; works on phones; keyboard usable.
- Layout on narrow screens.

## How to verify

- Open the page locally (`python3 -m http.server` in `flasher/`) on desktop
  and phone width; every clip plays, only one at a time.
- The install button still opens the flash dialog in Chrome (with a manifest
  from a local `assemble.py` run, or after the first release).
- Owner listens to every clip on the page and approves it.
