# English read-aloud voice (nu-en) Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Read English EPUBs aloud with the vtts voice nu-en M. The voice is chosen
automatically from the book's language, and the user can change it for each book.

**Architecture:** One `ReadAloudEngine`, as today. `load()` now takes the voice to load. A
Thai voice loads the optional th_en table; an English voice loads the required
`lex_en.bin` into PSRAM. Small pure functions in `VoiceFile` decide the voice and check the
model. The reader keeps the choice for each book in a one-byte file in the book's cache
folder, and the reader menu gets a "voice" row.

**Tech Stack:** C++ (Arduino/ESP-IDF, PlatformIO env `metalio_eink4_plus`), vendored C
runtime `lib/Vtts`, GoogleTest host tests under `test/`.

**Spec:** `docs/superpowers/specs/2026-12-05-english-voice-design.md`

## Global Constraints

- All voice files are on SD in `/voice/`: `somjeed.vtts`, `th_en.bin`,
  `vtts-en-nuen-m-v0.11.q8.vtts`, `lex_en.bin`. Never commit `.vtts` or `.bin` voice data.
  No partition change.
- Only one voice is loaded at a time. `lex_en.bin` lives in PSRAM only while the English
  voice is loaded.
- Never edit `lib/Vtts` (it is maintained in the somjeed repo).
- The Thai i18n blob has **13 bytes free** (measured 2026-12-05 with
  `--strip-unused --builtin-langs th`; limit 32767). Task 3 frees space before adding any
  Thai string. App flash has ~104 KB free.
- Every firmware change goes through `.agents/skills/firmware-handoff`. Commit only after
  the owner approves; never push.
- Host tests: `export PATH="$HOME/.platformio/packages/tool-cmake/bin:$HOME/.platformio/packages/tool-ninja:$PATH"; cmake -S test -B build/test -G Ninja -DCMAKE_BUILD_TYPE=Release; cmake --build build/test --target <Test> && build/test/<dir>/<Test>`
- Firmware build: `PLATFORMIO_CORE_DIR=~/.platformio-eink4plus ~/.platformio-eink4plus/penv/bin/pio run -e metalio_eink4_plus`

## Review Focus

1. `dc:language` values seen in real EPUBs: `en`, `en-US`, `EN-gb`, `en_GB`, `eng`, an
   empty string, `enm`, and ` en ` with spaces. Expected: the first four, `eng` and ` en `
   are English. `enm` and the empty string are not. → Task 1 test `DetectsEnglishLanguageTags`.
2. A Vietnamese vtts voice renamed to the English file name (token set vi-en, text mode
   `vi`). Expected: rejected with WrongTokenSet, never read as English. → Task 1 test
   `EnglishNeedsEnMode`.
3. The English voice is present but `lex_en.bin` is missing or damaged. Expected: read aloud
   does not start, and the message names `/voice/lex_en.bin`. → Task 2 device check 3.
4. A damaged `voice.bin` (empty, or a byte outside 0–2). Expected: treated as Auto. → Task 1
   test `ChoiceFromByteFallsBackToAuto`.
5. The voice is changed while reading aloud. Expected: the old voice is unloaded before the
   new one loads (never both in PSRAM), and reading restarts on the same page. → Task 3
   device check 2.

---

### Task 1: Voice identity and choice (pure, host-tested)

**Files:**
- Modify: `src/readaloud/VoiceFile.h`, `src/readaloud/VoiceFile.cpp`
- Test: `test/readaloud_voice/ReadAloudVoiceTest.cpp`

**Interfaces:**
- Produces (in `VoiceFile.h`, inside `#if CROSSPOINT_READ_ALOUD`):
  - `enum class ReadAloudVoice : uint8_t { Thai, English };`
  - `enum class VoiceChoice : uint8_t { Auto = 0, Thai = 1, English = 2 };`
  - `VoiceError` gains `LexMissing` (append it after `NoMemory`).
  - `struct VoicePaths { const char* model; const char* table; };` and
    `VoicePaths voicePaths(ReadAloudVoice v);` Thai → `{"/voice/somjeed.vtts", "/voice/th_en.bin"}`,
    English → `{"/voice/vtts-en-nuen-m-v0.11.q8.vtts", "/voice/lex_en.bin"}`.
  - `bool isEnglishLanguage(const std::string& tag);` Trim spaces and compare without
    case. English when the tag is `en` or `eng`, or starts with `en-` or `en_`.
  - `ReadAloudVoice resolveVoice(VoiceChoice c, const std::string& bookLanguage);` Thai →
    Thai, English → English, Auto → English if `isEnglishLanguage`, else Thai.
  - `VoiceChoice voiceChoiceFromByte(int b);` 0/1/2 map to Auto/Thai/English; anything else
    (including -1 for "no file") → Auto.
  - `VoiceError checkVoiceModel(const vtts_model& m, ReadAloudVoice v);` and
    `VoiceError validateVoiceBlob(const uint8_t* blob, size_t n, ReadAloudVoice v, vtts_model* out);`
    (both replace the old one-argument forms). Thai needs `VTTS_TOKSET_TH_EN`. English needs
    `vtts_text_model_lang(token_set, text_mode)` to give `VTTS_LANG_EN`. Otherwise
    `WrongTokenSet`. `sample_rate <= 0` → `BadModel`, as today.

- [ ] **Step 1: Write the failing tests** (update the existing ones to the two-argument forms)

```cpp
TEST(ReadAloudVoice, DetectsEnglishLanguageTags) {
  for (const char* t : {"en", "en-US", "EN-gb", "en_GB", "eng", " en "}) EXPECT_TRUE(isEnglishLanguage(t)) << t;
  for (const char* t : {"", "th", "enm", "fr-en", "e"}) EXPECT_FALSE(isEnglishLanguage(t)) << t;
}
TEST(ReadAloudVoice, ResolvesChoice) {
  EXPECT_EQ(resolveVoice(VoiceChoice::Auto, "en-US"), ReadAloudVoice::English);
  EXPECT_EQ(resolveVoice(VoiceChoice::Auto, "th"), ReadAloudVoice::Thai);
  EXPECT_EQ(resolveVoice(VoiceChoice::Auto, ""), ReadAloudVoice::Thai);
  EXPECT_EQ(resolveVoice(VoiceChoice::Thai, "en"), ReadAloudVoice::Thai);
  EXPECT_EQ(resolveVoice(VoiceChoice::English, "th"), ReadAloudVoice::English);
}
TEST(ReadAloudVoice, ChoiceFromByteFallsBackToAuto) {
  EXPECT_EQ(voiceChoiceFromByte(2), VoiceChoice::English);
  EXPECT_EQ(voiceChoiceFromByte(1), VoiceChoice::Thai);
  for (int b : {-1, 3, 255}) EXPECT_EQ(voiceChoiceFromByte(b), VoiceChoice::Auto);
}
TEST(ReadAloudVoice, EnglishNeedsEnMode) {
  vtts_model m{};
  m.token_set = VTTS_TOKSET_VI_EN;
  m.sample_rate = 22050;
  m.text_mode = 'e' | ('n' << 8);
  EXPECT_EQ(checkVoiceModel(m, ReadAloudVoice::English), VoiceError::None);
  EXPECT_EQ(checkVoiceModel(m, ReadAloudVoice::Thai), VoiceError::WrongTokenSet);
  m.text_mode = 'v' | ('i' << 8);
  EXPECT_EQ(checkVoiceModel(m, ReadAloudVoice::English), VoiceError::WrongTokenSet);
}
TEST(ReadAloudVoice, AcceptsNuEn) {  // same skip pattern as AcceptsSomjeed; env NUEN_MODEL
  // default path: the nu-en model in a local voices folder
  // expect validateVoiceBlob(..., English, &m) == None, m.sample_rate == 22050
}
```

`RejectsWrongTokenSet` keeps its VI_EN model with `text_mode = 0`. Check it against both
voices: Thai gives WrongTokenSet, and English gives WrongTokenSet too (the default mode of
vi-en is `vi`).

- [ ] **Step 2: Run, expect a compile failure** (`isEnglishLanguage` is not declared):
  target `ReadAloudVoiceTest`.
- [ ] **Step 3: Implement the interfaces above** in `VoiceFile.h`/`.cpp`. The test target
  already compiles `lib/Vtts/src/*.c`, so `vtts_text_model_lang` links.
- [ ] **Step 4: Run `ReadAloudVoiceTest`, expect every test to PASS** (AcceptsNuEn may skip
  when the file is missing; put it at the default path to see it pass).
- [ ] **Step 5: Ask the owner before committing** — `feat(readaloud): voice identity for Thai and English`

### Task 2: Engine loads the chosen voice and its table

**Files:**
- Modify: `src/readaloud/ReadAloudEngine.h`, `src/readaloud/ReadAloudEngine.cpp`,
  `src/readaloud/ReadAloudSession.h`, `src/readaloud/ReadAloudSession.cpp`,
  `licenses/README.md`, `platformio.ini:267` (comment only: list both voices)

**Interfaces:**
- Consumes: Task 1 (`ReadAloudVoice`, `voicePaths`, `validateVoiceBlob(…, v, …)`, `VoiceError::LexMissing`).
- Produces:
  - `VoiceError ReadAloudEngine::load(ReadAloudVoice v);` and
    `ReadAloudVoice ReadAloudEngine::voice() const;` (meaningful only while `loaded()`).
  - `VoiceError ReadAloudSession::start(Section&, int page, bool play, ReadAloudVoice v);`
    If the engine is loaded with a different voice, call `engine.unload()` before loading.
  - `ReadAloudVoice ReadAloudSession::voice() const { return engine.voice(); }`

- [ ] **Step 1: Engine.** Remove `kVoicePath` and `kEnglishPath`, and read paths from
  `voicePaths(v)`. Rename `loadEnglishTable()` to `loadTable(ReadAloudVoice)`:
  - Thai: same as today. th_en is optional, its size limit stays `kMaxEnglishBytes`
    (1 MB), and it fills `textOpts.th_en`.
  - English: the table is required. Limit `kMaxLexBytes = 4 * 1024 * 1024`, PSRAM buffer
    `lexBuf`, `vtts_lex lex{}` member, `vtts_lex_init`, and `textOpts.lex = &lex`. If the
    file is missing, too large, can't be read, or fails init, `load()` unloads and returns
    `LexMissing`.
  - `unload()` resets `textOpts.lex`, `lexBuf`, `textOpts.th_en` and `thEnBuf`.
  - Log the free PSRAM after a successful load: `heap_caps_get_free_size(MALLOC_CAP_SPIRAM)`,
    in the existing `voice loaded` LOG_INF.
- [ ] **Step 2: Session** — the new `start` signature and the voice-change unload above.
  Update the one caller (`EpubReaderActivity::startReadAloud`, `:3879`) to pass
  `ReadAloudVoice::Thai` for now, so this task builds on its own.
- [ ] **Step 3: Licenses** — add two rows to `licenses/README.md` beside the somjeed rows:
  - nu-en voice: Apache-2.0, vtts v0.11.0 by tuanpmt, not part of the firmware, SHA-256
    `8aac3fd8d8341a54cac2202ca1ca1809a6c1ab0b9d0cdf3cc1c9f347027cb490`.
  - `lex_en.bin`: built from CMUdict, BSD-2-Clause, not part of the firmware, SHA-256
    `334d4ddddea0032d39f75346fb455f1a960f23725561d2bd8e1b29c39ac25c2a`.
- [ ] **Step 4: Build the firmware; expect SUCCESS.** Report the flash use and how it
  changed from 98.4%.
- [ ] **Step 5: Device check (needs the owner's Plus; the main agent runs it over serial):**
  1. With only Thai files on SD: a Thai book reads aloud as before (regression).
  2. Temporarily pass `ReadAloudVoice::English` and open an English EPUB. Record the free
     PSRAM, the time to first audio, and the RTF from the log. **Stop and report to the
     owner if RTF ≥ 1 or PSRAM runs out.**
  3. Rename `lex_en.bin` on SD → the start fails with `LexMissing` in the log. Then revert
     the temporary English.
- [ ] **Step 6: Ask the owner before committing** — `feat(readaloud): load the English voice with its lexicon`

### Task 3: Per-book voice choice in the reader menu

**Files:**
- Modify: `src/activities/ActivityResult.h:20-24`,
  `src/activities/reader/EpubReaderMenuActivity.h/.cpp`,
  `src/activities/reader/EpubReaderActivity.h/.cpp`,
  `lib/I18n/translations/*.yaml`, plus every source file that uses `STR_CLOCK_DST_AUTO`.

**Interfaces:**
- Consumes: Task 1 (`VoiceChoice`, `voiceChoiceFromByte`, `resolveVoice`, `voicePaths`),
  and Task 2 (`ReadAloudSession::start(…, v)`, `voice()`).
- Produces: `MenuResult::voiceChoice` (`uint8_t`, default 0). `MenuAction::READ_ALOUD_VOICE`.
  The `EpubReaderMenuActivity` constructor gains `uint8_t currentVoiceChoice` after
  `hasClippings`.

- [ ] **Step 1: Free Thai string space, then add strings.**
  - Rename `STR_CLOCK_DST_AUTO` → `STR_AUTO` in every yaml and every code use (`sed`; the
    text is unchanged in each language).
  - Change `STR_VOICE_MISSING` to just "Missing" (en) / "ไม่พบ" (th). Other languages keep
    their own word for "missing" and drop the path. The popup adds the path.
  - Add `STR_READ_ALOUD_VOICE`: "Read-aloud voice" (en) / "เสียงอ่าน" (th).
  - Regenerate:
    `python3 scripts/gen_i18n.py --strip-unused --builtin-langs th lib/I18n/translations <scratch dir>`.
    Expect no "exceeds 15-bit offset limit" error. Leave generated files unstaged.
- [ ] **Step 2: Menu row.**
  - `READ_ALOUD_VOICE` goes right after `READ_ALOUD`, under the same `AudioManager::present()`
    check.
  - Selecting it shows `optionPopup.show(tr(STR_READ_ALOUD_VOICE), labels, 3, pendingVoiceChoice, …)`.
    The labels are `{I18N.get(StrId::STR_AUTO), "ส้มจี๊ด", "English"}`. The two voice names
    are names, so they stay untranslated literals, like the digits in `pageTurnLabels`.
  - The row's value shows the current label, the same way the `ROTATE_SCREEN` row does in
    `buildScreen`.
  - `pendingVoiceChoice` goes into every `MenuResult`.
- [ ] **Step 3: Reader.**
  - Member `VoiceChoice voiceChoice`. Read it on book open from `<cache>/voice.bin`: one
    byte; a missing file is -1, and the value goes through `voiceChoiceFromByte`.
  - In the menu result handler, when `menu.voiceChoice` changed:
    - Write the byte with `ProgressFile`'s tmp-then-rename pattern.
    - If a session is loaded and `resolveVoice(new, epub->getLanguage()) != readAloud->voice()`:
      when it is active, `closeReadAloud()` then `startReadAloud()` (same page); when it is
      only loaded, `closeReadAloud()`.
  - `startReadAloud` passes `resolveVoice(voiceChoice, epub->getLanguage())`.
  - Error popup: `Missing` → `tr(STR_VOICE_MISSING) + " " + paths.model`. `LexMissing` →
    the same with `paths.table`. Anything else → `STR_READ_ALOUD_FAILED`.
- [ ] **Step 4: Build the firmware; expect SUCCESS.** Run `ReadAloudVoiceTest` again.
- [ ] **Step 5: Device check:**
  1. An English EPUB on Auto reads with nu-en; a Thai EPUB on Auto reads with somjeed.
  2. While an English book reads, switch to ส้มจี๊ด → reading restarts on the same page in
     the Thai voice. The log shows the unload before the load.
  3. Close and reopen the book → the choice is still there. Delete the book cache → Auto.
  4. Remove the nu-en file → the popup reads "ไม่พบ /voice/vtts-en-nuen-m-v0.11.q8.vtts".
  5. Serial screenshot of the menu row and the popup in the Thai UI.
- [ ] **Step 6: Ask the owner before committing** — `feat(reader): choose the read-aloud voice per book`

### Task 4: Handoff

- [ ] Run `.agents/skills/firmware-handoff` (required checks, four reviews, owner acceptance).
  Give the owner the measured numbers: RTF, first audio, free PSRAM, flash use, and Thai
  string bytes left.
