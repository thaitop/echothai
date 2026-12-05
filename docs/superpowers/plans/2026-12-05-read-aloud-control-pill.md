# Read-aloud Control Pill and Speed Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Replace the six-button read-aloud bar with one pill: Play/Pause · Gear (voice dialog) · Speed (speed dialog) · Close. Add a global playback speed.

**Architecture:** `ReadAloudBar` still owns layout, hit testing and drawing. It also gets the speed table, so it stays host-testable. `ReadAloudEngine` passes a stored `length_scale` to vtts. `ReadAloudSession` applies the speed and restarts the current sentence. `EpubReaderActivity` opens the existing `overlayPopup` from the read-aloud input path. It pauses audio first and resumes after the dialog closes if audio was playing before.

**Tech Stack:** C++17 ESP32 firmware (PlatformIO, `metalio_eink4_plus`), host gtest under `test/`, FreeInk UI bitmaps, Lucide icons through `gen_icons.py`.

**Spec:** `docs/superpowers/specs/2026-12-05-read-aloud-control-pill-design.md`

## Global Constraints

- Button order: PlayPause, Voice (gear), Speed, Close. No Prev, Next or volume buttons on screen.
- Speed values are 0.8×, 1.0×, 1.2× and 1.5×. The default is 1.0×. vtts `length_scale` = 1 / speed. Speed is one global setting, saved like `readAloudVolume`.
- Voice label: `ส้มจี๊ด (Thai)`. The other labels do not change.
- The speed dialog has **no title**, because the Thai i18n blob has no room. Do not add any new `StrId`.
- Opening either dialog pauses audio before the dialog paints. After the dialog closes, audio resumes only if it was playing when the dialog opened.
- Corner radius comes from `UITheme::getInstance().getMetrics().controlRadius`. The radius is clamped to half the pill height.
- All new code stays inside `#if CROSSPOINT_READ_ALOUD`, except the pure layout and speed-table code that host tests compile.
- Apply `.agents/rules/coding-standards.md`. Before declaring the work ready, run `firmware-handoff`. Do not commit without the owner's approval.

## Review Focus

1. **Landscape reading orientation:** icons must draw upright, and the pill must be centred on the rotated screen. Check this with a screenshot in landscape (Task 3 Step 6).
2. **The `×` glyph:** the UI font may not contain U+00D7. Check the screenshot. If `×` shows as a box, change both the label table and the test to ASCII `x` (Task 1 test `SpeedTable`).
3. **Dismissing a dialog without choosing:** a tap outside the dialog or the Back key must resume playback only if audio was playing before. Test it on the device (Task 3 Step 6).
4. **Choosing a voice while paused:** `setVoiceChoice()` restarts reading with `readAloud->playing()`, which is false after the pause. The resume flag must then start playback once (Task 3 Step 6).
5. **Keys while a dialog is open:** page keys, volume keys and Power must not turn pages or seek sentences while the dialog is open. The dialog owns the input (Task 3 Step 3).

---

### Task 1: Pill layout, hit test and speed table (host-testable)

**Files:**
- Modify: `src/readaloud/ReadAloudBar.h`, `src/readaloud/ReadAloudBar.cpp` (non-drawing part)
- Test: `test/readaloud_bar/ReadAloudBarTest.cpp`

**Interfaces:**
- Produces:
  - `enum class RaBarAction { None, PlayPause, Voice, Speed, Close, Prev, Next };`. Prev and Next stay, because the page keys still use them. Remove VolDown and VolUp.
  - `struct RaBarMetrics { int height, button, speedWidth, gap, pad, margin; };` with sizes in physical px.
  - `struct RaBarLayout { RaRect bar; RaRect buttons[4]; };`. Buttons are ordered PlayPause, Voice, Speed, Close.
  - `RaBarLayout layoutBar(int screenW, int screenH, const RaBarMetrics& m, bool atTop);`
  - `RaBarAction hitBar(const RaBarLayout&, int x, int y);`. Same name as today.
  - `constexpr int kRaSpeedCount = 4; constexpr uint8_t kRaDefaultSpeed = 1;`
  - `const char* raSpeedLabel(uint8_t index);`. Returns `"0.8×"`, `"1.0×"`, `"1.2×"` or `"1.5×"`. An index out of range returns the default.
  - `float raLengthScale(uint8_t index);`. Returns 1 / speed. An index out of range returns 1.0f.

- [ ] **Step 1: Rewrite the tests in `test/readaloud_bar/ReadAloudBarTest.cpp`.** Use `const RaBarMetrics m{84, 66, 92, 24, 9, 18};` and screen 1072×1448. Keep the two `sentenceUnderBar` tests, using `layoutBar(1072, 1448, m, false)`.
  - `PillCentredAtBottom`: `l.bar.y + l.bar.h == 1448 - m.margin`. `abs((l.bar.x * 2 + l.bar.w) - 1072) <= 1`. `l.bar.w == 2*m.pad + 3*m.button + m.speedWidth + 3*m.gap`. `l.bar.h == m.height`.
  - `PillAtTop`: with `atTop = true`, `l.bar.y == m.margin`.
  - `HitTestMapsFourButtons`: the centre of `buttons[i]` maps to `{PlayPause, Voice, Speed, Close}[i]`. `buttons[i].x >= buttons[i-1].x + buttons[i-1].w + m.gap`. `buttons[2].w == m.speedWidth`. Each button is vertically centred in the bar. `hitBar(l, 10, 10) == None`. A point in a gap between two buttons, but inside the bar, maps to `None`.
  - `SpeedTable`: the labels are `"0.8×"`, `"1.0×"`, `"1.2×"` and `"1.5×"`. `raLengthScale(i)` is within 1e-4 of `1/0.8`, `1`, `1/1.2` and `1/1.5`. `raLengthScale(9) == 1.0f`. `strcmp(raSpeedLabel(9), "1.0×") == 0`.
- [ ] **Step 2: Run the tests and confirm they fail.**
  Run: `cmake -S test -B build/test && cmake --build build/test --target ReadAloudBarTest && build/test/readaloud_bar/ReadAloudBarTest`. Expected: a compile error, because `RaBarMetrics` does not exist yet.
- [ ] **Step 3: Implement the Task 1 interfaces in `ReadAloudBar.h` and `ReadAloudBar.cpp`.** Lay the buttons out from the left with `pad + i*(button+gap)`; the Speed button uses `speedWidth`. Change `drawBar()` only as much as needed to compile against the new layout. Task 3 replaces its body.
- [ ] **Step 4: Run the tests and confirm they pass.** Use the command from Step 2. Expected: all tests PASS.

### Task 2: Speed in the engine, session and settings

**Files:**
- Modify: `src/readaloud/ReadAloudEngine.h` and `ReadAloudEngine.cpp:333`. `src/readaloud/ReadAloudSession.h` and `ReadAloudSession.cpp` (near `changeVolume`, `:107`, and engine setup, `:45`). `src/CrossPointSettings.h:454`. `src/SettingsList.cpp:250`.

**Interfaces:**
- Consumes: `raLengthScale` and `kRaSpeedCount` from Task 1.
- Produces:
  - `void ReadAloudEngine::setLengthScale(float s)`. Stored in `std::atomic<float> lengthScale{1.0f}`. `onIds` reads it and passes it in place of `1.0f`.
  - `void ReadAloudSession::setSpeed(uint8_t index)`. It clamps the index to `kRaSpeedCount - 1`, returns if the value did not change, stores it in `SETTINGS.readAloudSpeed`, calls `engine.setLengthScale(...)`, and calls `SETTINGS.saveToFile()`. Then, if a sentence is shown, it calls `seek()` to that sentence's `at` from `spoken`, so the sentence restarts at the new speed.
  - `void ReadAloudSession::resume()`, which calls `engine.resume()`. Also `uint8_t ReadAloudSession::speed() const`, which returns `SETTINGS.readAloudSpeed`.
  - `uint8_t CrossPointSettings::readAloudSpeed = kRaDefaultSpeed`. This is an index, placed next to `readAloudVolume`. There is no free StrId, so persist it after the volume emit with a borrowed label and `.withWebHidden()`, following the `clockUtcOffsetQ` pattern at `SettingsList.cpp:382`: `emit(SettingInfo::Value(StrId::STR_READ_ALOUD_VOLUME, &CrossPointSettings::readAloudSpeed, {0, 3, 1}, "readAloudSpeed").withWebHidden());`. Add a one-line comment saying the bar's dialog sets it. Check that it does not appear as a row on the on-device Settings screen.

- [ ] **Step 1: Implement the engine, session and settings changes above.** Apply the saved speed where the session already applies the saved volume (`ReadAloudSession.cpp:45`).
- [ ] **Step 2: Build the firmware.**
  Run: `PLATFORMIO_CORE_DIR=~/.platformio-eink4plus ~/.platformio-eink4plus/penv/bin/pio run -e metalio_eink4_plus`. Expected: SUCCESS, and the i18n step does not report a blob size error.
- [ ] **Step 3: Check that the settings key is persisted.** Run `grep -n readAloudSpeed src/SettingsList.cpp src/CrossPointSettings.h`. Expected: one emit line and one field line.

### Task 3: Pill drawing, icons and dialogs

**Files:**
- Create: `src/components/icons/readAloudIcons.manifest` and the generated `src/components/icons/readAloudIcons.h`
- Modify: the `drawBar()` part of `src/readaloud/ReadAloudBar.cpp`. `ReadAloudSession.cpp:18,263-285`, where `kBarHeight` becomes metrics. `src/activities/reader/EpubReaderActivity.h` and `.cpp` (`readAloudAction` at `:3966`, the read-aloud input at `:4090-4130`, and the render site at `:2355`). `src/activities/reader/EpubReaderMenuActivity.cpp:124`.

**Interfaces:**
- Consumes: Task 1 layout and `raSpeedLabel`. Task 2 `setSpeed`, `speed`, `resume`, `pause` and `playing`.
- Produces: `void drawBar(const GfxRenderer&, const RaBarLayout&, bool paused, uint8_t speedIndex);` and `void EpubReaderActivity::openReadAloudDialog(RaBarAction which);`

- [ ] **Step 1: Generate the icons.** The manifest maps `ra-play = play`, `ra-pause = pause`, `ra-voice = settings` and `ra-close = x`. Copy the header comment from `readerToolbarIcons.manifest`, with `--sizes 48 --out src/components/icons/readAloudIcons.h`. Run that command. Expected: the header defines `icon_ra_play_48` and the other three icons.
- [ ] **Step 2: Rewrite `drawBar()` and build the metrics in the session.**
  - Draw the pill: `fillRoundedRect` white, then a 2 px `drawRoundedRect` border. The radius is `min(controlRadius, height/2)`.
  - Draw PlayPause as a black filled rounded square, using the same radius rule, with a white icon.
  - Draw each icon with `makeUiTarget(renderer)` and `target.bitmap(iconRect, fui::bitmapFromIcon(icon), fui::BitmapMode::Contain, …)`. This uses the natural-orientation Mask1 path, not `drawIcon`, whose assets are pre-rotated. Make the icon rect 36 px at uiScale 1.5, which is 24 logical px.
  - Draw the Speed text with `raSpeedLabel(speedIndex)` in `UI_12_FONT_ID` bold, centred.
  - In the session, replace `kBarHeight` with `RaBarMetrics` from logical values {56, 44, 62, 16, 6, 12} multiplied by `renderer.uiScale()`.
- [ ] **Step 3: Wire up the dialogs in `EpubReaderActivity`.**
  - Add the member `bool readAloudResumeAfterDialog = false;`.
  - `openReadAloudDialog`:
    1. Set `readAloudResumeAfterDialog = readAloud->playing()`, then call `readAloud->pause()`.
    2. For Voice, show `overlayPopup.show(StrId::STR_READ_ALOUD_VOICE, labels, idx, [this](int i){ setVoiceChoice(voiceChoiceFromByte(i)); })`. Build `labels` as at `:3470`.
    3. For Speed, show `overlayPopup.show("", labels, kRaSpeedCount, readAloud->speed(), [this](int i){ RenderLock l; readAloud->setSpeed(i); })`, with labels from `raSpeedLabel`.
    4. Call `requestUpdate()`.
  - In `readAloudAction`, route `Voice` and `Speed` to `openReadAloudDialog`, and remove the VolDown and VolUp cases.
  - At the top of the read-aloud input handler, before the Power and volume handling, add: if `overlayPopup.isActive()`, call `overlayPopup.handleInput(mappedInput, [this]{ requestUpdate(); })`. Then, if the dialog is no longer active and `readAloudResumeAfterDialog` is set, clear the flag and call `readAloud->resume()`. Return true.
  - At the render site `:2355`, after `drawControls`, render the dialog with `if (overlayPopup.isActive() && !toolbarUi) overlayPopup.render(renderer);`.
- [ ] **Step 4: Change the voice label at `EpubReaderMenuActivity.cpp:124`** to `"ส้มจี๊ด (Thai)"`.
- [ ] **Step 5: Run the host tests and the firmware build.**
  Run: `cmake --build build/test && ctest --test-dir build/test --output-on-failure -j`, then the pio build from Task 2 Step 2. Expected: all tests PASS, and the build reports SUCCESS.
- [ ] **Step 6: Verify on the device.** Flash with `-t upload --upload-port /dev/cu.usbmodem*`. Use serial `CMD:SCREENSHOT` to capture and inspect each state: playing (pause icon), paused (play icon), the voice dialog, the speed dialog, the bar at the top when the sentence is near the bottom, and one landscape page. Then check the Review Focus 1–5 behaviours by hand. The owner listens to 0.8× and 1.5× to confirm the speed difference.
- [ ] **Step 7: Hand off.** Run `firmware-handoff` and report the results to the owner. Commit only after the owner approves.

### Task 4: Speed panel (addendum)

**Files:** `src/readaloud/ReadAloudBar.h/.cpp`, `ReadAloudSession.h/.cpp`, `EpubReaderActivity.h/.cpp`, `src/components/icons/readAloudIcons.manifest` (+ regenerated header), `test/readaloud_bar/ReadAloudBarTest.cpp`.

**Interfaces:**
- `struct RaSpeedMetrics { int chipW, chipH, gap, pad, headerH, offset; };`, `struct RaSpeedLayout { RaRect panel, header; RaRect chips[kRaSpeedCount]; };`
- `RaSpeedLayout layoutSpeedPanel(const RaBarLayout& bar, int screenH, const RaSpeedMetrics& m);`: the panel is centred on the pill, `offset` above it, or below it when the pill is in the top half. The panel width is `4*chipW + 3*gap + 2*pad`. The second row of 3 chips is centred.
- `constexpr int kRaHitNone = -1, kRaHitOutside = -2; int hitSpeedPanel(const RaSpeedLayout&, int x, int y);`: returns the chip index, `kRaHitNone` inside the panel, or `kRaHitOutside`.
- `void drawSpeedPanel(const GfxRenderer&, const RaSpeedLayout&, uint8_t selected);` and `drawBar(..., bool speedOpen)`. The session adds `drawControls(..., bool speedPanel)` and `int hitSpeedPanel(int x, int y) const`.

- [ ] **Step 1: Write the tests.**
  - `SpeedPanelAbovePill`: the panel's bottom is at `bar.y - offset`, and the panel is centred on the bar to within 1 px.
  - `SpeedPanelBelowTopPill`: when the pill is at the top, the panel's top is at `bar.y + bar.h + offset`.
  - `SpeedPanelChipsAndHits`: chips 0–3 are in row 1 and chips 4–6 in row 2; row 2 is centred. The centre of each chip maps to its index. The header maps to `kRaHitNone`, and a point above the panel maps to `kRaHitOutside`.
  - Then run the tests and confirm they fail.
- [ ] **Step 2: Implement the layout and hit test, then run the tests and confirm they pass.**
- [ ] **Step 3: Drawing, icons and wiring.**
  - Draw the panel, the icons and the Speed button outline.
  - Wire the activity: `raSpeedOpen` replaces the speed `overlayPopup`. Chips: tap → `setSpeed`, then close. Outside or Back: close. Every other input is consumed.
- [ ] **Step 4: Build, flash, and check on the device with serial screenshots** in portrait and landscape.
