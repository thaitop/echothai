# Flasher Launch Page Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Turn `flasher/index.html` into a launch page that lets visitors hear somjeed and see the read-aloud screen first, with install and voice downloads below.

**Architecture:** A host CLI built from this repo's `lib/Vtts` makes the sample clips with the same text front-end and voice files as the device. The owner picks the clips by ear. The page stays static: new sections in `index.html`/`style.css`, a small `samples.js` for the players, and `flasher.js` is not touched.

**Tech Stack:** C++17 + C (`lib/Vtts`), clang on macOS, ffmpeg (`/opt/homebrew/bin/ffmpeg`, libmp3lame), static HTML/CSS/JS, serial screenshot with pyserial.

**Spec:** `docs/superpowers/specs/2026-12-05-flasher-launch-page-design.md`

## Global Constraints

- One page, one link. No `install.html`. `flasher.js`, `assemble.py`, workflows and firmware do not change.
- Clips are made on the computer from the device's voice files and front-end, never recorded from the speaker.
- Thai voice file: `~/Documents/GitHub/somjeed/build/device-sd/voice/somjeed112.vtts` (the padded voice shipped as `somjeed.vtts`); Thai English-words table: `test/vtts_thai_frontend/th_en.bin`.
- English voice: `~/Documents/GitHub/echothai-voices/vtts-en-nuen-m-v0.11.q8.vtts` with `~/Documents/GitHub/echothai-voices/lex_en.bin`.
- Only clips the owner approved by ear go on the page (2–3). The page shows each clip's exact text.
- Clips: mono MP3 in `flasher/audio/`, about 100 KB each, `preload="none"`.
- Screenshots: 684 × 1216 PNG in `flasher/images/`, from the device over serial.
- Never commit `.vtts`, `lex_en.bin` or WAV files. Commits only with the owner's approval; no push.
- Thai copy: plain and short, same tone as the current page; the voice name is written ส้มจี๊ด.

## Review Focus

- Two clips started one after another: the first must pause (one plays at a time). Pinned in Task 4, Step 4.
- Hero "ฟังเสียงส้มจี๊ด" pressed before any clip loaded (`preload="none"`): it must start the first clip, and pressing again must pause it. Task 4, Step 4.
- Phone width (375 px): hero screenshot, clip text and players must not overflow. Task 4, Step 5.
- A Thai sentence with English words in it: the clip must use `th_en.bin`, as the device does; without the table the words are skipped. Task 1, Step 4 checks the duration difference.
- Keyboard only: every play button reachable with Tab and started with Enter/Space (native `<audio controls>` and `<button>`). Task 4, Step 5.

---

### Task 1: Sample synthesis tool

**Files:**
- Create: `scripts/voice_samples/make_sample.cpp`
- Create: `scripts/voice_samples/make_samples.sh`

**Interfaces:**
- Produces: `make_sample <voice.vtts> <table|-> <lex|-> <text.txt> <out.wav>` — writes 16-bit mono WAV at the model's sample rate. `table` is `th_en.bin` for the Thai voice, `lex` is `lex_en.bin` for English; `-` means none.
- Produces: `scripts/voice_samples/make_samples.sh <texts_dir> <out_dir>` — builds the tool into `build/voice_samples/make_sample`, then for each `<texts_dir>/*.txt` writes `<out_dir>/<name>.mp3`. A text file whose name starts with `en-` uses the English voice; others use somjeed. Paths of the voice files can be overridden with `SOMJEED_VTTS`, `NUEN_VTTS`, `NUEN_LEX`, `TH_EN_TABLE`.

- [ ] **Step 1: Write `make_sample.cpp`**

Mirror `ReadAloudEngine` (`src/readaloud/ReadAloudEngine.cpp:60-175, 310-335`) on the host, without FreeRTOS, ring or resampler:
- `vtts_init` on the whole file; `vtts_text_model_lang(model.token_set, model.text_mode, &lang)` into `vtts_text_opts.lang`.
- Thai: `vtts_th_en_init` on the table and set `opts.th_en`. English: `vtts_lex_init` and set `opts.lex`.
- Each non-empty line of the text file is one sentence (the device feeds one sentence at a time). For each: `vtts_text_to_ids_ex`; in the ids callback, write `VTTS_CHUNK_GAP_MS` (150 ms) of silence before every chunk except the first, then `vtts_synthesize_stream_ex` with `length_scale` 1.0 into a float buffer. After each sentence, 250 ms silence (`kSentenceGapMs`).
- No device gain (3.5 / 11.6 is for the speaker). Write float PCM clamped to ±1 as 16-bit WAV. Exit non-zero with a message on any failure.

- [ ] **Step 2: Write `make_samples.sh`**

Compile with `clang++ -std=c++17 -O2 -x c++ make_sample.cpp -x c lib/Vtts/src/*.c -Ilib/Vtts/src -lm` (`set -euo pipefail`), then per text: `make_sample` to a temp WAV, then `ffmpeg -y -loglevel error -i in.wav -af loudnorm=I=-18:TP=-1.5 -ac 1 -ar 24000 -c:a libmp3lame -b:a 48k out.mp3`.

- [ ] **Step 3: Smoke run**

Run: write `ข้าวมันไก่ร้านนี้อร่อยมาก` to `$SCRATCH/t/th-a.txt` and `The quick brown fox jumps over the lazy dog.` to `$SCRATCH/t/en-a.txt`; `bash scripts/voice_samples/make_samples.sh $SCRATCH/t $SCRATCH/o`; `ffprobe -v error -show_entries format=duration -of csv=p=0 $SCRATCH/o/*.mp3`
Expected: two MP3 files, each 1–6 s.

- [ ] **Step 4: English words use the table**

Run: make `th-b.txt` = `ฉันชอบอ่าน email ตอนเช้า`, once with the table and once with `TH_EN_TABLE=-`.
Expected: the clip with the table is longer (the word is read, not skipped). If equal, check `opts.th_en` is set.

- [ ] **Step 5: Commit (owner approval)**

```bash
git add scripts/voice_samples
git commit -m "build: host tool to make read-aloud sample clips"
```

### Task 2: Candidate clips and owner pick

**Files:**
- Create: `scripts/voice_samples/texts/*.txt` (6–8 candidates; only the picked ones stay)
- Create: `flasher/audio/<name>.mp3` (2–3 picked)

**Interfaces:**
- Consumes: `make_samples.sh` from Task 1.
- Produces: `flasher/audio/<name>.mp3` and the matching `scripts/voice_samples/texts/<name>.txt`, whose lines Task 4 shows next to each player. The first picked clip is the hero clip.

- [ ] **Step 1: Write 6–8 candidate texts**, short (15–30 s spoken), original wording (no copyrighted book text), one sentence per line: 3 Thai narrative, 1 Thai dialogue, 2 Thai with English words (common ones in `th_en.bin`), 2 `en-` English passages. Avoid rare names, numbers with units and abbreviations — they are where somjeed is weakest.

- [ ] **Step 2: Generate** into `$SCRATCH/candidates` with `make_samples.sh`, then `open $SCRATCH/candidates`.

- [ ] **Step 3: Owner listens and picks 2–3** (gate: do not continue without the owner's pick). Rewrite or drop any candidate the owner hears a fault in; regenerate if asked.

- [ ] **Step 4: Copy** the picked MP3s to `flasher/audio/`, delete the other texts. Check `ls -l flasher/audio` shows each file under 200 KB.

- [ ] **Step 5: Commit (owner approval)**

```bash
git add scripts/voice_samples/texts flasher/audio
git commit -m "feat(flasher): read-aloud sample clips"
```

### Task 3: Device screenshots

**Files:**
- Create: `flasher/images/readaloud.png`, `flasher/images/readaloud-speed.png`, `flasher/images/library.png`

**Interfaces:**
- Produces: the three PNGs above, 684 × 1216, used by Task 4.

- [ ] **Step 1: Owner connects the Plus** with a Thai EPUB and the voice files on SD (gate).
- [ ] **Step 2: Capture** with the serial method in `echothai-build-release` (send `CMD:SCREENSHOT\n` at 115200, read `SCREENSHOT_START:<n>` + n bytes, `Image.frombytes('1',(1216,h),d).rotate(-90, expand=True)` via `uv run --with pillow`). Navigate with `CMD:KEY …`; ask the owner to bring the device to a state when keys alone cannot (e.g. mid-sentence highlight). Screens: read aloud with highlight and capsule bar; the speed panel open; the library with cover rows.
- [ ] **Step 3: Check** each file: `python3 -c` with PIL prints `(684, 1216)`; owner approves the look.
- [ ] **Step 4: Commit (owner approval)** `git add flasher/images && git commit -m "feat(flasher): read-aloud and library screenshots"`

### Task 4: Launch page

**Files:**
- Modify: `flasher/index.html` (hero `:32-74`, new listen + features sections, voice section `:162-190`, footer licenses `:212-218`)
- Modify: `flasher/style.css` (new classes only; keep existing ones working)
- Create: `flasher/samples.js`

**Interfaces:**
- Consumes: `flasher/audio/*.mp3` + texts (Task 2), `flasher/images/readaloud*.png`, `library.png` (Task 3), existing `home-*.png`.
- Produces: `samples.js` — no exports; binds every `audio[data-sample]` and the `[data-play-first]` button.

- [ ] **Step 1: Hero.** Keep the headline and lead. Replace the 4-theme fan with `readaloud.png` in a `.screen` figure. Actions: `<button class="btn btn-lg" data-play-first>▶ ฟังเสียงส้มจี๊ด</button>` and the existing "ติดตั้งเลย" link.

- [ ] **Step 2: Listen section** `<section class="listen" id="listen">`: per picked clip, a `<figure>` with the clip's text lines as `<blockquote>` and `<audio controls preload="none" data-sample src="audio/<name>.mp3">`. Below: one line that the clips are made with the same voice files the device uses, and their licenses (somjeed CC BY-NC-ND 4.0, nu-en Apache-2.0) with links to `licenses/somjeed-voice.md` and `lib/Vtts/NOTICE` on GitHub. Add `<a href="#listen">ฟังเสียง</a>` to the masthead nav.

- [ ] **Step 3: Features section** `<section class="features">` with the six items from the spec, screenshots where named (`readaloud-speed.png` with the speed item, `library.png` with library rows), and the existing 4-theme fan moved here unchanged.

- [ ] **Step 4: `samples.js`** — on any sample's `play`, pause the others; `[data-play-first]` toggles the first sample (play if paused, else pause) and updates its label (`▶ ฟังเสียงส้มจี๊ด` / `❚❚ หยุด`) on `play`/`pause`/`ended`. Load with `<script type="module" src="samples.js">`. Check in Chrome devtools: start clip 2, then clip 1 → clip 2 paused; hero button from a fresh load starts clip 1, second press pauses.

- [ ] **Step 5: Layout check.** `cd flasher && python3 -m http.server 8080`; in Chrome devtools at 1280 px and 375 px: no horizontal scroll (`document.documentElement.scrollWidth <= innerWidth`), images not cut, Tab reaches the hero button and each player. The install card still shows (manifest missing locally is fine: the button shows, the release badge stays `—`).

- [ ] **Step 6: Voice section.** Keep the Thai zip as is. Add the English download `https://github.com/thaitop/echothai/releases/download/voice-1/echothai-voice-english.zip` with the SD paths `/voice/vtts-en-nuen-m-v0.11.q8.vtts` and `/voice/lex_en.bin` (`src/readaloud/VoiceFile.cpp:9`), "ไม่บังคับ: ใช้อ่านหนังสือภาษาอังกฤษ", and its license line (Apache-2.0 voice, CMUdict BSD-2 lexicon) linking `licenses/README.md`.

- [ ] **Step 7: Owner review** of the page in the browser (gate), then commit (owner approval):

```bash
git add flasher/index.html flasher/style.css flasher/samples.js
git commit -m "feat(flasher): launch page with read-aloud samples"
```

### Task 5: English voice zip recipe

**Files:**
- Modify: `docs/echothai-handoff.md:108-122` (item 8)

- [ ] **Step 1:** Add the English zip to item 8: `echothai-voice-english.zip` holds `voice/vtts-en-nuen-m-v0.11.q8.vtts` (SHA-256 `8aac3fd8…`), `voice/lex_en.bin` (SHA-256 `334d4ddd…`), `voice/LICENSE-nu-en.txt` (copy of `licenses/Apache-2.0.txt` plus `lib/Vtts/NOTICE`) and `voice/LICENSE-lex_en.md` (copy of `licenses/th-en-table.md`); uploaded to `voice-1` with the Thai zip by the owner when ready.
- [ ] **Step 2: Build the zip into `$SCRATCH`** and check `shasum -a 256` of both files against `licenses/README.md:55-56`. Do not upload; tell the owner the path.
- [ ] **Step 3: Commit (owner approval)** `git add docs/echothai-handoff.md && git commit -m "docs: English voice zip for voice-1"`

The page goes live with the first `et-*` release (`pages-flasher.yml`); nothing in this plan deploys it.
