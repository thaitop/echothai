# Read-aloud in the EPUB reader (Metalio E-Ink4-Plus) — design

Date: 2026-12-04. Status: owner answered builder-check questions 2026-12-04; awaiting approval of this doc.

## Intent

The owner wants Thai books read aloud offline on the Metalio E-Ink4-Plus, started
instantly from the page being read, like DuoReader does for Vietnamese. The voice is
the owner's own vtts model "somjeed" (trained 2026-12-01..04,
latent padded to 112). On-device speed
was proven in a spike: RTF 0.70–0.72, first audio ~0.4 s (`spike/somjeed-device`).

This feature ships in **EchoThai**, a new closed-source firmware for Metalio devices that
will be split out of CrossPoint Thai later (separate project). Until that split, the work
lives on a local branch from `thai-eink4plus` and is **never pushed to the public
CrossPoint Thai repo** and never released from it.

## Goals

- Reader menu item "อ่านออกเสียง" starts reading at the first sentence of the current page.
- The sentence being spoken is highlighted on the page.
- A floating control bar at the bottom of the screen: previous sentence, pause/play,
  next sentence, volume down, volume up, close. Physical buttons also work.
- Reading continues across page and chapter ends, turning pages by itself.
- Screen-off listening (audiobook mode): pressing Power while playing shows the book
  cover fading to black at the bottom, turns the screen/frontlight off, and the voice keeps
  reading. Power again returns to the reader at the current sentence.
- Reading position is saved as pages are turned, also while the screen is off.

## Non-goals (this version)

- Speed control, voice choice, word-level highlight.
- XTC/TXT books, other devices (X4/X4 Pro have no speaker), Bluetooth audio.
- Fixing model mispronunciations (e.g. สระ → สะ-ระ is the model, not G2P).

## Anti-goals

- Blocking the reader UI (audio `begin()` takes ~1.3 s; synthesis is continuous).
- A partition-table change (would break OTA for every Plus).
- Any code from GPLv3 `hva-org/echopoint`.
- Leaking this code into the public CrossPoint Thai repo before the EchoThai split.

## Constraints

- App partition 6.25 MB at 96.5% (~220 KB free). Thai G2P tables compile to ~75–80 KB
  (`VTTS_TH_WORDS` 68,108 B + `VTTS_TH_BLOCKS` 4 KB + overrides). Measure the real
  firmware size early; if it does not fit, stop and bring options to the owner
  (fallback: tables on SD) — do not change partitions.
- Model 2.4 MB on SD `/voice/somjeed.vtts`, loaded into PSRAM; synthesis arena in PSRAM
  (~5.6 MB measured for an M model). Internal RAM use must stay small; free everything on stop.
- Speaker path accepts 16 kHz 16-bit PCM only (`AudioManager`, Metalio branch).
- Synthesis must hold `HalPowerManager::Lock` (CPU drops to 80 MHz after 3 s idle → RTF 3.0).
- S31 PIE SIMD works only on core 1. int8 conv rows stay on core 1; float passes may use
  a helper on core 0 (`vtts_par_run`); `ola_range` must stay single-core.
- Licenses: vtts Apache-2.0 (keep LICENSE/NOTICE); Som-TTS data CC-BY-4.0 needs credit;
  the credits screen itself belongs to the EchoThai split project, but this feature must
  record its notices in the repo so that screen can show them.

## Approaches considered

- **A. G2P tables on SD** — dictionary fixes without a firmware release, but the vendored
  front-end must be changed to read tables from memory plus a converter tool. Rejected by
  the owner once the real table size (~80 KB) was known.
- **B'. G2P compiled into the firmware, no partition change (chosen).** Vendored
  `vtts_text_th.c` with somjeed patch 0001, used as is. Dictionary fixes ship as OTA firmware.
- **B. Compile in and enlarge app partitions** — rejected: breaks OTA, shrinks font cache.
- Pre-computing token ids on a PC — rejected: not instant, not offline-on-device.

## Design (decided parts)

### Engine library `lib/Vtts`
- Vendored vtts runtime (FreeBook `d0196a9`, Apache-2.0) as in somjeed `vendor/vtts`:
  synth + model + Thai front-end (`vtts_text_th.c`, tables, and the generic text pieces
  it needs) with patch `0001-thai-sara-am-and-overrides-as-words.patch` applied.
  Only Thai/English front-end files are built.
- Spike kernels made production: PIE int8 dot (`dot_pie3`, hardware loop, fused load),
  8-row lconv epilogue, `vtts_par_run` / `vtts_par_run_q` dual-core split. Output must stay
  bit-identical to the scalar path (check exists in spike: `vtts_dot_selftest`).
- Keep a short PIN/NOTICE file recording the upstream commit and local patches.

### Read-aloud service
One owner object for a session (model, arena, worker task, audio). Proposed:
- **Text source:** sentences of the current section, built from the laid-out pages
  (`Page` → `PageLine` → `TextBlock` words), so every sentence maps to exact word boxes.
- **Sentence splitting:** break after `. ? ! …` and Thai sentence spaces (a space between
  Thai words in the source text); cap a sentence at a length that keeps first audio short
  (builder picks, e.g. ~150 Thai letters, cut at a word boundary). Non-text elements
  (images, rules) are skipped. A sentence may span two pages.
- **Worker task (core 1, `HalPowerManager::Lock` while synthesizing):** G2P → ids →
  `vtts_synthesize_stream_ex`, writing 16 kHz int16 PCM into a PSRAM ring buffer, one
  sentence ahead of playback. Each sentence start is marked in the ring so the player
  knows which sentence is audible.
- **Playback:** `AudioManager::play()` with a `WavSource` whose `read` serves a synthetic
  WAV header and then pulls from the ring (silence on short underrun, EOF on stop). No SDK
  change needed. `begin()` runs on the worker, not the main loop.
- **Reader side polls** the audible sentence index each loop: moves the highlight, and
  turns the page (or loads the next chapter's pages) when the audible sentence starts on
  the next page.

### Reader UI
- Menu item "อ่านออกเสียง" in `EpubReaderMenuActivity`, built only when the board has audio
  (`AudioManager::present()`). If `/voice/somjeed.vtts` is missing or fails to load, show a
  short message instead of starting.
- Highlight: the sentence's word boxes on the current page, drawn like
  `ClipSelectionActivity` draws a selected range. One partial refresh per sentence.
- Floating control bar at the bottom, about one line tall, drawn **over** the text while
  reading aloud (owner: no re-layout; page breaks and section cache stay as they are):
  ⏮ ⏸/▶ ⏭ 🔉 🔊 ✕. If the spoken sentence has a line under the bar, the bar moves to the
  top of the screen for that sentence. Touch targets via the shared UI/touch routing.
- Plus keys during a session (owner-approved): volume up/down = read-aloud volume (also
  while the screen is off); PREV/NEXT bezel keys = previous/next sentence; Confirm =
  pause/play; HOME = close. Power = screen-off listening (below).
- Volume is a saved setting (0–100, `AudioManager::setVolume`).
- Closing stops audio and leaves the reader on the page last spoken. The model and arena
  stay in PSRAM while the book is open (owner choice: first start ~2–3 s, later starts
  ~0.5 s) and are freed when the reader exits.
- While a session is open (builder-check calls, made by the designer): a swipe page turn
  or a jump (TOC, percent, bookmark, chapter) restarts reading at the top of the new page;
  opening the reader menu pauses; leaving the reader stops the session.
- Non-Thai text (English words, digits, abbreviations) is read by the vtts th-en front-end
  with the same voice; the menu item appears for every EPUB.

### Screen-off listening
- While a session is playing, a short Power press enters listening mode regardless of the
  `shortPwrBtn` setting. It is a state of the reader, **not** deep sleep: CPU, SD, audio stay on.
- Listening screen: the book cover (existing sleep-screen cover cache) with a dithered fade
  to black over the bottom part; title and "กำลังอ่านออกเสียง" in white on the dark part.
  Then frontlight off and E-Ink rails off; touch and other keys ignored except the
  volume keys, which change volume.
- Pages advance silently (no rendering); progress saved on each page change.
- Power again: redraw the reader at the current page with highlight and controls.
- End of book while listening, or the session stopping: normal deep sleep.
- Auto-sleep is suppressed while playing. When paused with the screen on, the normal
  auto-sleep timer applies; sleeping ends the session.
- Low battery: stop and use the existing low-battery sleep path.

## Branch, release and process (designer calls)

- Work on a new local branch `echothai/read-aloud` from `thai-eink4plus`, with no upstream
  set; spike files from `spike/somjeed-device` are moved over and cleaned up.
- Until the EchoThai split, builds go to the Plus over USB only. OTA in this build still
  points at public CrossPoint Thai (`src/network/OtaUpdater.cpp:24`) and would replace this
  firmware; changing that is part of the split project, not this one.
- The repo's firmware-handoff still applies; every commit needs owner approval.

## Left to the builder

- Whether `TextBlock` keeps enough source information to find Thai sentence spaces; if not,
  the smallest change to record it (cache format change ⇒ bump section cache version).
- Ring size, sentence cap, lookahead depth, exact polling cadence.
- How pages of the next chapter are produced while the screen is off (reuse the reader's
  existing section loading; must not render to the panel).
- Exact control-bar look within the shared UI components.
- Host tests: sentence splitting/mapping, ring/marker logic, WAV source behavior.

## Verification

- Host: unit tests above; firmware builds for `metalio_eink4_plus`; flash usage reported.
- Serial: RTF and first-audio time on the device must match the spike (≤ 0.75 / ≤ 0.5 s).
- Owner on hardware: start from mid-page, highlight follows voice, page and chapter turns,
  controls (touch + buttons), screen-off listening for ≥ 10 minutes, wake back to the right
  sentence, end of book, missing voice file, battery drain per hour noted.

## As built (2026-12-04)

The design above changed during implementation and device testing. Where they differ, this
section describes the shipped behavior.

- **Synthesis:** single core (core 1, PIE SIMD), not the dual-core split. Chunk 128 frames,
  first steps 12 frames, 250 ms prebuffer, gain 3.5x, default volume 85. The worker runs at
  priority 3; while the voice is loaded the loop task runs at 4 and always sleeps between
  passes, so keys stay responsive.
- **Lookahead:** two sentences queued ahead (at most four).
- **Highlight before speech:** playback stops at each sentence start (PcmRing gate) until
  the page with that sentence highlighted is painted, or 3 s pass. A full page repaint is
  done per sentence; synthesis is held during it only while 1.5 s of audio is queued. The
  gap between sentences is about 1 s.
- **English words** in Thai text are read as Thai when `/voice/th_en.bin` is on the SD card
  (somjeed's TH-EN table, about 6,700 words, 177 KB in PSRAM while the voice is loaded): listed
  words by their Thai spelling, others letter by letter. Without the file, or if it is damaged or
  too large (over 1 MB), they are skipped.
- **Paused:** synthesis stops and the CPU may slow down. A page turn or a jump while paused
  shows the first sentence of the new page and stays paused.
- **Close** (bar or HOME) unloads the voice, which gives its internal RAM back to the
  book's images (PNG decoding needs 60 KB); the next start loads it again (~0.6 s). Sleep
  also unloads it.
- **Power key:** a short press while reading enters or leaves screen-off listening,
  whatever the Power settings say; only a hold longer than 400 ms sleeps.
- **Screen-off listening:** black screen, the whole cover in 16-level gray in a white
  frame at the top, then title, author · progress, "reading aloud · HH:MM" and battery
  below it. No fade. The battery line is redrawn every 5 minutes. Power, Confirm
  (pause/play) and the volume keys work; the chapter build goes on; build popups are not
  shown. At the end of the book the device sleeps.
- **Chapter changes:** an empty chapter is skipped; a chapter that does not load within
  15 s stops reading.
- **No low-battery path** exists beyond the normal auto-sleep.
- **Thai strings:** the Thai i18n blob is full (6 bytes left). The read-aloud volume
  setting has no Thai label, and the listening screen uses symbols, not words, around its
  values. The next Thai string needs room made first.
- **Attribution:** `lib/Vtts/NOTICE` (vtts, Apache-2.0; voice derived from Som-TTS,
  CC BY 4.0) goes into the release LICENSE file through `scripts/build_release_license.py`.
