# Read-aloud (Metalio E-Ink4-Plus) Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Read the open EPUB aloud with the somjeed vtts voice on the Plus, highlighting the spoken sentence, with a floating control bar and screen-off listening.

**Architecture:** A vendored vtts library (`lib/Vtts`) with the Thai front-end and the spike's PIE/dual-core kernels. A `ReadAloud` module in `src/readaloud/` with three host-tested pure parts (sentence splitter, PCM ring, WAV stream source) and one device part (engine: worker task on core 1, model kept in PSRAM, streams 16 kHz PCM to `AudioManager`). `EpubReaderActivity` owns one session: it feeds sentences, polls the audible sentence, draws highlight and controls, and runs the screen-off state.

**Tech Stack:** C++20 / C11, Arduino-ESP32 4.0 on ESP32-S31, FreeRTOS, PlatformIO (`metalio_eink4_plus`), gtest host suites under `test/`.

**Spec:** `docs/superpowers/specs/2026-12-04-plus-read-aloud-design.md`


> **As built:** some values and steps below were changed or dropped during implementation
> (chunk and first-step sizes, default volume, the listening-screen fade and its tests).
> The spec's "As built" section describes the shipped behavior.

## Global Constraints

- Worktree `../crosspoint-thai-eink4plus-up`; branch `echothai/read-aloud` from `thai-eink4plus`, **no upstream, never pushed**.
- Build: `PLATFORMIO_CORE_DIR=~/.platformio-eink4plus ~/.platformio-eink4plus/penv/bin/pio run -e metalio_eink4_plus`. Host tests: same `pio` with `-t unit-tests` (or `ctest --test-dir build/test -R <Suite>`).
- No partition change. App partition is 0x640000; if the firmware exceeds it, stop and report to the owner (fallback: G2P tables on SD).
- Model `/voice/somjeed.vtts` on SD (sample_rate 22050, latent padded to 112). Speaker accepts 16 kHz 16-bit mono only.
- Synthesis holds `HalPowerManager::Lock`; int8 PIE work runs on core 1 only; `ola_range` single-core.
- Model + arena in PSRAM, kept while the book is open, freed on reader exit.
- No code from GPLv3 `hva-org/echopoint`. Keep vtts LICENSE/NOTICE; record Som-TTS CC-BY-4.0 credit.
- Every commit needs explicit owner approval (repo rule); firmware-handoff skill before declaring done.
- UI strings go through `lib/I18n/translations/{english,thai}.yaml` (translation workflow).
- Plus keys during a session: volume up/down = volume (also screen off); PREV/NEXT bezel = previous/next sentence; Confirm = pause/play; HOME = close; Power short = screen-off listening; Power long hold = normal sleep (stops reading).

## Review Focus

1. A page with no readable text (image page, blank page) at session start or mid-book — reading must skip forward, not stall or crash. → Task 2 test `SkipsPagesWithoutText`, Task 6 device check.
2. A Thai paragraph with no spaces or punctuation for hundreds of letters — sentence must be capped at a word boundary so first audio stays fast. → Task 2 test `CapsLongSentenceAtWordBoundary`.
3. Synthesis slower than playback for a moment (SD/Wi-Fi load) — audio must pad silence, never replay old samples or crash. → Task 3 test `UnderrunReturnsSilenceNotStaleData`.
4. Volume keys and bezel PREV/NEXT both arrive as BTN_UP/BTN_DOWN today — a volume press must not skip a sentence. → Task 5 test.
5. Voice file missing, truncated or wrong token set — show a message, never start a session. → Task 4 test `RejectsWrongTokenSet` + Task 6 device check.

---

### Task 0: Branch and spike import

**Files:**
- Move from `spike/somjeed-device` working tree: `lib/Vtts/`, `src/util/VttsPieKernels.c` (becomes `lib/Vtts/src/vtts_pie.c` in Task 1). Drop `src/util/SerialVttsBench.*` and the `src/main.cpp` hook.

- [ ] **Step 1:** `git stash -u` on `spike/somjeed-device`, `git switch -c echothai/read-aloud thai-eink4plus`, `git stash pop`, then `git branch --unset-upstream` if one was set. Expected: `git status` shows the spike files untracked, `git rev-parse --abbrev-ref @{u}` fails.
- [ ] **Step 2:** Delete `SerialVttsBench.*` and revert `src/main.cpp`. Expected: `git diff --stat src/main.cpp` empty.

### Task 1: `lib/Vtts` — runtime, Thai front-end, PIE kernels, notices

**Files:**
- Create/replace: `lib/Vtts/src/` with somjeed `vendor/vtts` runtime files needed for synth + Thai/English front-end (`vtts_synth.c`, `vtts_model.c`, `vtts_text.c` parts used by th, `vtts_text_th.{c,h}`, `vtts_text_th_tables.h`, `vtts_text_en.{c,h}`, `vtts_lex.c`, `vtts_re.{c,h}`, headers), with patch `0001-thai-sara-am-and-overrides-as-words.patch` applied.
- Create: `lib/Vtts/src/vtts_pie.c` (spike kernels: `dot_pie3`, 8-row lconv epilogue, `vtts_par_run`, `vtts_par_run_q`), `lib/Vtts/src/vtts_thai.h` (public wrapper), `lib/Vtts/PIN` (FreeBook `d0196a9` + local patches list), `lib/Vtts/NOTICE` (keep upstream text; add Som-TTS CC-BY-4.0 credit and somjeed model note).
- Test: `test/vtts_thai_frontend/` (CMake + `VttsThaiFrontendTest.cpp` + `golden.txt`).

**Interfaces:**
- Produces (C, `vtts_thai.h`):
  - `int vtts_thai_text_ids(const char* utf8, int32_t* ids, int cap, void* scratch, size_t scratchBytes);` — full normalize + Thai/English G2P to th-en ids incl. BOS/EOS as somjeed `tools/text_ids.c` does; returns count or < 0.
  - `size_t vtts_thai_scratch_bytes(void);`
  - Existing `vtts_init`, `vtts_stream_arena_bytes`, `vtts_synthesize_stream_ex`, `vtts_token_set`, `vtts_token_set_name` unchanged.
  - `extern volatile int g_vtts_pie;` stays (1 = PIE on).

- [ ] **Step 1: Golden data.** In the private training repository run `make tools` and `build/bin/text_ids` on the 7 device sentences (`build/device-sd/voice/s1..s7.txt` source text) plus: `จากอก`, `น้ำ`, `ทำ`, `ปี 2567 เดือนมกราคม`, `Hello world`, `ก` . Write `test/vtts_thai_frontend/golden.txt` as `text<TAB>id id id…` lines.
- [ ] **Step 2: Failing test** `VttsThaiFrontend.MatchesSomjeedGolden`: for each golden line, `vtts_thai_text_ids` returns exactly the golden ids. Plus `VttsThaiFrontend.EmptyTextReturnsZeroOrBosEos` (same result as `text_ids` on "") and `VttsThaiFrontend.SmallCapFails` (cap 2 → `< 0`).
- [ ] **Step 3:** Run `ctest --test-dir build/test -R VttsThaiFrontend` → FAIL (no wrapper).
- [ ] **Step 4:** Implement `vtts_thai.h`/wrapper mirroring `tools/text_ids.c`; add the C sources to the test CMake target. `vtts_pie.c` compiles only for the S31 (`#if CONFIG_IDF_TARGET_ESP32S31`), host uses the reference kernels.
- [ ] **Step 5:** Tests PASS.
- [ ] **Step 6: Firmware size gate.** Build `metalio_eink4_plus` with a temporary call to `vtts_thai_text_ids` + `vtts_synthesize_stream_ex` from a static function so the linker keeps them. Expected: build OK, report "Flash: … used X of 6553600". If X > 6553600, stop and report to the owner.
- [ ] **Step 7:** Commit (after owner approval): `feat(vtts): vendored vtts with Thai front-end and S31 kernels`.

### Task 2: Sentence splitter (pure)

**Files:**
- Create: `src/readaloud/SentenceSplitter.h/.cpp`
- Test: `test/readaloud_sentences/`

**Interfaces:**
- Produces:
  ```cpp
  struct RaWord { const char* text; uint32_t srcStart, srcEnd; uint16_t page; int16_t x, y, w, h; };
  struct RaSentence { uint16_t firstWord, lastWord; };  // inclusive indices into the word list
  // Appends sentences of words[from..n) to out. A sentence ends after a word ending in . ? ! … ฯ
  // or ๆ followed by a gap, or where srcStart(next) > srcEnd(prev) (a source space) and the next
  // word is Thai, or when the sentence reaches maxLetters (cut before the word that would pass it).
  void splitSentences(const RaWord* words, size_t n, size_t from, uint16_t maxLetters, std::vector<RaSentence>& out);
  constexpr uint16_t kRaMaxSentenceLetters = 150;
  std::string sentenceText(const RaWord* words, const RaSentence& s);  // words joined, a space where the source had a gap
  ```
- [ ] **Step 1: Failing tests:** `SplitsAtThaiSpace` (two Thai clauses with a source gap → 2 sentences), `SplitsAtPunctuation` (`"Hi." "there"` → 2), `NoSplitInsideThaiRunWithoutGap`, `CapsLongSentenceAtWordBoundary` (40 words × 10 letters, cap 150 → every sentence ≤ 150 letters and ends on a word), `SentenceSpansPages` (words on page 3 and 4 with no gap → 1 sentence), `SkipsPagesWithoutText` (empty input → no sentences), `SentenceTextKeepsSourceSpaces`.
- [ ] **Step 2:** Run → FAIL. **Step 3:** Implement. **Step 4:** Run → PASS.
- [ ] **Step 5:** Commit (after approval): `feat(readaloud): sentence splitter`.

### Task 3: PCM ring and WAV stream (pure)

**Files:**
- Create: `src/readaloud/PcmRing.h/.cpp`, `src/readaloud/Resampler.h/.cpp`
- Test: `test/readaloud_pcm/`

**Interfaces:**
- Produces:
  ```cpp
  class PcmRing {   // single producer (worker), single consumer (audio task); buffer supplied by caller (PSRAM)
   public:
    PcmRing(int16_t* buf, size_t samples);
    size_t write(const int16_t* s, size_t n);           // returns samples written (may be < n when full)
    void markSentence(uint16_t sentence);               // next written sample starts this sentence
    size_t readForPlayback(int16_t* dst, size_t n);     // always fills n; silence when empty
    int32_t audibleSentence() const;                    // last mark the reader has passed, -1 before any
    void clear();                                       // drop data and marks (skip/prev/stop)
    size_t freeSamples() const;
  };
  constexpr size_t kRaRingSamples = 16000 * 4;          // 4 s at 16 kHz = 128 KB PSRAM
  class Resampler { public: Resampler(int inRate, int outRate); size_t process(const float* in, size_t n, int16_t* out, size_t cap); void reset(); };
  // WAV header for an endless 16 kHz mono stream (data length 0x7FFFFFFF).
  void makeStreamWavHeader(uint8_t (&h)[44]);
  ```
- [ ] **Step 1: Failing tests:** `RoundTripsSamples`, `WriteStopsWhenFull`, `UnderrunReturnsSilenceNotStaleData`, `AudibleSentenceAdvancesOnlyWhenMarkIsPlayed`, `ClearDropsMarks`, `Resample22050To16000Length` (22050 in → 16000 ± 1 out across uneven chunks), `ResampleClipsToInt16`, `StreamHeaderIs16kMono16Bit`.
- [ ] **Step 2:** FAIL. **Step 3:** Implement (atomics for head/tail; marks in a small fixed array of {samplePos, sentence}). **Step 4:** PASS.
- [ ] **Step 5:** Commit (after approval): `feat(readaloud): PCM ring, resampler, stream header`.

### Task 4: ReadAloud engine (device)

**Files:**
- Create: `src/readaloud/ReadAloudEngine.h/.cpp`, `src/readaloud/VoiceFile.h/.cpp` (load + validate)
- Test: `test/readaloud_voice/` (VoiceFile validation only)

**Interfaces:**
- Consumes: Task 1 `vtts_thai_text_ids`, `vtts_*`; Task 3 `PcmRing`, `Resampler`, `makeStreamWavHeader`; `freeink::AudioManager` (`begin`, `play(WavSource,false)`, `stop`, `setVolume`).
- Produces:
  ```cpp
  enum class VoiceError { None, Missing, ReadFailed, BadModel, WrongTokenSet, NoMemory };
  VoiceError validateVoiceBlob(const uint8_t* blob, size_t n, vtts_model* out);   // host-testable
  class ReadAloudEngine {
   public:
    static constexpr const char* kVoicePath = "/voice/somjeed.vtts";
    VoiceError load();                        // blocking ~2–3 s; call from a worker (or with a "loading" popup); keeps model+arena
    void unload();                            // frees model, arena, ring; stops audio
    bool loaded() const;
    // Queue sentence texts; index is the caller's sentence id. Worker synthesizes ahead into the ring.
    void enqueue(uint16_t sentence, std::string text);
    void restart();                           // clear queue + ring (prev/next/jump)
    void pause(); void resume(); bool paused() const;
    int32_t audibleSentence() const;          // from PcmRing
    bool idle() const;                        // queue empty and ring drained
    void setVolume(uint8_t percent);
  };
  ```
  Worker: FreeRTOS task pinned to core 1, holds `HalPowerManager::Lock` only while synthesizing; `audio.begin()` runs on the worker; stream chunk params `kFirst = 8`, `kChunk = 64` (spike values); arena sized by `vtts_stream_arena_bytes` for the longest sentence ids (cap ids at 1024), allocated once.
- [ ] **Step 1: Failing tests** (`test/readaloud_voice`): `RejectsEmptyBlob` → `BadModel`, `RejectsWrongTokenSet` (a tiny blob built by somjeed `student/vttsfile.py` with token set `vi` committed as test data) → `WrongTokenSet`, `AcceptsSomjeedHeader` (header-only fixture) → `None`.
- [ ] **Step 2:** FAIL. **Step 3:** Implement `VoiceFile` then `ReadAloudEngine`. **Step 4:** Host PASS; firmware builds.
- [ ] **Step 5: Device check.** Temporary serial command `CMD:RASAY <thai text>` (remove before commit) → log `first_ms`, `rtf`. Expected on the Plus: `rtf ≤ 0.75`, `first_ms ≤ 500`, audio audible and clean; second call after load starts ≤ 0.5 s.
- [ ] **Step 6:** Commit (after approval): `feat(readaloud): engine with streamed playback`.

### Task 5: Tell volume keys from bezel PREV/NEXT

**Files:**
- Modify: `freeink-sdk/libs/hardware/InputManager/{include,src}/InputManager.*` (Plus path near `src/InputManager.cpp:608` and `:2072`), `lib/hal/HalGPIO.{h,cpp}`
- Test: `freeink-sdk/libs/hardware/InputManager/test/host/` (existing host suite style)

**Interfaces:**
- Produces: `bool InputManager::wasVolumeKeyPressed(bool up) const;` and `HalGPIO::wasVolumeKeyPressed(bool up)` — true on the press edge of the physical volume key only (expander bits), never for bezel PREV/NEXT. BTN_UP/BTN_DOWN behavior for everything else is unchanged.
- [ ] **Step 1: Failing tests:** `VolumeUpKeyReportsVolumeEdge`, `BezelPrevDoesNotReportVolume`, `UpDownButtonsUnchanged`.
- [ ] **Step 2:** FAIL. **Step 3:** Implement (track physical volume bits separately from `cstVirtualButtons`). **Step 4:** PASS.
- [ ] **Step 5:** SDK commit on fork branch `thai-eink4plus` locally (after approval; SDK push needs separate explicit instruction), bump submodule pointer in the app branch.

### Task 6: Reader session — menu, highlight, control bar, keys

**Files:**
- Create: `src/readaloud/ReadAloudSession.h/.cpp` (reader-side glue), `src/readaloud/ReadAloudBar.h/.cpp` (control bar drawing + hit test)
- Modify: `src/activities/reader/EpubReaderMenuActivity.{h,cpp}` (add `MenuAction::READ_ALOUD`, shown only when `AudioManager::present()`), `src/activities/reader/EpubReaderActivity.{h,cpp}` (own `std::unique_ptr<ReadAloudSession>`; route input; render overlay; navigation rules), `src/CrossPointSettings.{h,cpp}` (`uint8_t readAloudVolume = 60`), `lib/I18n/translations/{english,thai}.yaml` (`STR_READ_ALOUD` "Read aloud"/"อ่านออกเสียง", `STR_VOICE_MISSING` "Voice file not found"/"ไม่พบไฟล์เสียง", `STR_VOICE_LOADING` "Loading voice…"/"กำลังโหลดเสียง…", `STR_READING_ALOUD` "Reading aloud"/"กำลังอ่านออกเสียง")
- Test: `test/readaloud_bar/` (layout + hit test)

**Interfaces:**
- Consumes: Task 2 `RaWord`, `splitSentences`, `sentenceText`; Task 4 `ReadAloudEngine`; Task 5 `wasVolumeKeyPressed`.
- Produces:
  ```cpp
  enum class RaBarAction { None, Prev, PlayPause, Next, VolDown, VolUp, Close };
  struct RaBarLayout { Rect bar; Rect buttons[6]; };
  RaBarLayout layoutBar(int screenW, int screenH, int barH, bool atTop);
  RaBarAction hitBar(const RaBarLayout&, int x, int y);
  bool sentenceUnderBar(const RaBarLayout&, const RaWord* words, const RaSentence&, uint16_t page); // → draw bar at top
  ```
  `ReadAloudSession` builds `RaWord`s for the loaded section pages the same way `ClipSelectionActivity::extractWords` builds `WordBox` (`src/activities/reader/ClipSelectionActivity.cpp:125-250`: x/y/width from `wordXpos`, `wordYOffset`, `getTextAdvanceX`, `getLineHeight`, offsets from `wordSourceRange`), splits into sentences, enqueues 2 sentences ahead, and each reader loop compares `audibleSentence()` to the shown one: new sentence on the same page → partial refresh with highlight (`fillRectDither(..., Color::LightGray)` as `ClipSelectionActivity::drawSelection` at `:813`); on another page → turn page (reuse `pageTurn`) then highlight; past the last sentence of the section → load next spine item and continue; end of book → stop.
- Navigation rules: swipe page turn or TOC/percent/bookmark/chapter jump → `restart()` from the first sentence of the new page; opening the reader menu → `pause()`; reader exit → `unload()`.
- `preventAutoSleep()` returns true while a session is playing.
- [ ] **Step 1: Failing tests:** `BarAtBottomByDefault`, `HitTestMapsSixButtons`, `SentenceOnLastLineIsUnderBar`, `SentenceAboveBarIsNot`.
- [ ] **Step 2:** FAIL. **Step 3:** Implement bar, then session, then reader/menu wiring and strings. **Step 4:** Host PASS; firmware builds; translation generation clean.
- [ ] **Step 5: Device check (owner):** start mid-book from menu; highlight follows voice; bar moves to top when the spoken sentence is under it; PREV/NEXT/Confirm/HOME/volume keys and touch buttons; page and chapter turns; image page skipped; missing `/voice/somjeed.vtts` shows "ไม่พบไฟล์เสียง"; second start ≤ 0.5 s.
- [ ] **Step 6:** Commit (after approval): `feat(reader): read aloud with sentence highlight and controls`.

### Task 7: Screen-off listening

**Files:**
- Create: `src/readaloud/ListeningScreen.h/.cpp` (cover + fade drawing)
- Modify: `src/activities/Activity.h` (`virtual bool claimsPowerClick() { return false; }`), `src/main.cpp:1243-1247` and the auto-sleep check at `:1256` (skip `enterDeepSleep()` on `powerSleepClick()` when the activity claims it; long hold still sleeps), `src/activities/reader/EpubReaderActivity.{h,cpp}` (listening state), `src/activities/boot_sleep/SleepActivity.cpp` (expose the existing cover-BMP lookup at `:1150-1182` as a reusable function rather than duplicating it)
- Test: `test/readaloud_listening/` (fade mask math)

**Interfaces:**
- Produces: `void drawListeningScreen(GfxRenderer&, const Bitmap* cover, const char* title, const char* statusText);` — cover fitted to screen; bottom 35% fades to black with an ordered dither, last 15% solid black; title and status drawn in white on black. `uint8_t fadeLevel(int y, int screenH);` (0 = cover untouched, 255 = black) for the host test.
- Listening state in the reader: on Power short click while playing → draw listening screen, full refresh, frontlight off, `display.deepSleep()`-style rail off without CPU sleep (use the driver's existing rail-off path, not `enterDeepSleep`); ignore touch and keys except volume keys and Power; page advance updates position and `saveProgress` without rendering; Power again → redraw reader page + highlight + bar; session ends while listening (end of book, `idle()` after last sentence) or battery low (existing low-battery check) → `enterDeepSleep()`.
- [ ] **Step 1: Failing tests:** `FadeZeroAbove65Percent`, `FadeFullInLast15Percent`, `FadeMonotonic`.
- [ ] **Step 2:** FAIL. **Step 3:** Implement. **Step 4:** Host PASS; firmware builds.
- [ ] **Step 5: Device check (owner):** Power while playing → cover with dark bottom, light off, voice continues ≥ 10 min across a chapter; volume keys work with screen off; Power → back on the right page with highlight; long Power hold sleeps; end of book while off → sleeps; note battery % drop per hour.
- [ ] **Step 6:** Commit (after approval): `feat(reader): screen-off listening for read aloud`.

### Task 8: Handoff

- [ ] Run all host suites and the `metalio_eink4_plus` build; report flash use.
- [ ] Run the `firmware-handoff` skill (four reviews, owner acceptance). Owner hardware test list = Task 6 Step 5 + Task 7 Step 5.
- [ ] Restore th5 firmware on the Plus only if the owner asks (this build replaces it; OTA would revert to public CrossPoint Thai).
