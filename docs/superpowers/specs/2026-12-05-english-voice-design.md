# English read-aloud voice (nu-en) — design

Date: 2026-12-05. Status: short design (small change), waiting for owner approval.

## Intent

The Thai voice somjeed cannot read English. When it meets English words it can only
read them as Thai syllables through the th_en table. The owner wants a second voice made
for English EPUBs, which users can choose. Background: the read-aloud design
`docs/superpowers/specs/2026-12-04-plus-read-aloud-design.md`.

## Voice found and tested (spike, 2026-12-05)

- Voice **nu-en M** `vtts-en-nuen-m-v0.11.q8.vtts`: female, American English. It comes from
  the vtts v0.11.0 release by tuanpmt, under Apache-2.0. The original GitHub and HF repos
  are deleted. The only copy left is in the voice zip of the hva-org/echopoint releases.
  We use only these Apache voice data files. No EchoPoint code is used.
  SHA-256 `8aac3fd8…b490`.
- English lexicon `lex_en.bin` (VLEX, built from CMUdict, BSD-2-Clause), 1.86 MB.
  Its SHA-256 `334d4ddd…c25c2a` matches FreeBook's `LOCAL_SHA256SUMS`.
- Spike: a host build of this repo's `lib/Vtts` read 8 sentences from fiction. Whisper
  transcribed them back with every word correct for M. S had one name wrong, and somjeed
  could not be understood. The owner chose **M**.
- The model's token set is `vi-en`, and its text mode is `en`. Its vocoder is the same
  size as somjeed's (v_dim 160, 6 blocks, 22.05 kHz). Its latent is 192 (somjeed: 112).
  Expected PSRAM use is model 2.6 MB + lex 1.9 MB + streaming arena 0.8 MB.

## Goals

- When an EPUB's `dc:language` starts with `en`, read aloud uses nu-en. Any other value,
  or no value at all, uses somjeed.
- The read-aloud menu has a "voice" choice for the open book: Auto / Thai (ส้มจี๊ด) /
  English. A choice other than Auto is remembered for that book only.
- Speed and behaviour stay like somjeed: highlight, control bar, screen-off listening,
  and page turns all work the same way.

## Non-goals

- Switching voices inside a book or a sentence. English text in a Thai book still uses
  somjeed and th_en. Thai text in an English book is skipped by nu-en.
- Speed control and more than two voices.
- Delivering voice files from the flasher or OTA (item 8 of the split).
- Putting voice data in a flash partition. The owner chose to keep all voices on SD.

## Constraints

- All voice files stay on SD in `/voice/`. Nothing goes into flash or into the repository,
  and partitions do not change.
- Only one voice is loaded at a time. Both voices together do not fit, because each one
  needs its own model and arena.
- `lex_en.bin` is loaded into PSRAM only when the English voice is used, and it is freed
  on unload.
- Licenses: nu-en is Apache-2.0 (keep the vtts LICENSE and NOTICE). `lex_en.bin` needs the
  CMUdict BSD-2 notice. Record both in `licenses/README.md`, next to the somjeed and th_en
  lines.

## Approaches

- **A. One engine; the voice file is chosen at load (chosen).** `ReadAloudEngine::load()`
  takes a voice path instead of the fixed `kVoicePath`. The model's language decides the
  extra table: Thai loads th_en (as today), English loads `lex_en.bin` into `textOpts.lex`.
  The worker, ring, resampler and highlight do not change, except that English PCM passes through a peak limiter before the resampler. Changing the voice unloads and
  loads again (~2–3 s).
- B. Find voices by scanning `/voice/*.vtts` headers. Rejected: there are only two voices,
  so this is code written for a future need.
- C. Copy `lex_en.bin` into flash (as EchoPoint does). Rejected: the owner chose SD for
  everything.

## Design (decided)

- SD files: `/voice/somjeed.vtts`, `/voice/th_en.bin` (unchanged), and new
  `/voice/vtts-en-nuen-m-v0.11.q8.vtts` and `/voice/lex_en.bin`. The upstream file name is
  kept so the file can be traced to its SHA and license (designer's call).
- `checkVoiceModel` (`src/readaloud/VoiceFile.cpp:5`) today accepts only `TH_EN`. It must
  accept the voice that was asked for: TH_EN for Thai, and VI_EN with text mode `en` for
  English.
- Voice choice: the per-book setting first; if it is Auto, use `Epub::getLanguage()`
  (`lib/Epub/Epub.h:75`).
- The per-book setting is stored in a small file in the book's cache folder, written in the
  same safe way as `progress.bin` (`src/activities/reader/ProgressFile.h`). If the cache is
  cleared, the setting goes back to Auto (designer's call).
- If a file the chosen voice needs is missing (the voice, or `lex_en.bin`), show a short
  message naming what is missing. Never switch to the other voice without telling the user.
- New UI strings go through the translation workflow (EN and TH).

## Left to the builder

- The name and format of the per-book file, and where the voice item sits in the menu.
- How the voice change is shown while it loads.
- Measure on the device: free PSRAM with nu-en loaded, RTF, and first-audio time. If the
  PIE kernel does not run with latent 192, or RTF ≥ 1, stop and bring the numbers to the
  owner.
