# Read-aloud control pill and playback speed — design

Date: 2026-12-05. Status: short design (small change), waiting for owner approval.

## Intent

The owner says the read-aloud control bar looks bad. The icons are rough, the buttons
are too close together, and the bar does not match the UI themes. The owner also wants
to choose the playback speed. The on-screen volume buttons are not needed, because the
device has volume keys.

## Today

- `src/readaloud/ReadAloudBar.cpp`: one floating bar, almost full width, 72 px high
  (`ReadAloudSession.cpp:18`). It has six equal buttons: Prev, Play/Pause, Next, Vol-,
  Vol+ and Close. The icons are drawn from triangles and rectangles.
- The page keys already step to the previous or next sentence, and the volume keys
  already change the volume (`EpubReaderActivity.cpp:4090-4118`).
- The voice picker (Auto / ส้มจี๊ด / English) is stored for each book. It opens only
  from the toolbar **More** panel through `overlayPopup` (`EpubReaderActivity.cpp:3470`).
  `setVoiceChoice()` reloads the voice while reading aloud (`:3944`).
- The speech speed is fixed at `length_scale = 1.0f` (`ReadAloudEngine.cpp:333`).

## Goals

- One pill with four buttons, in this order: **Play/Pause · Gear · Speed · Close**.
  The pill is centred at the bottom and is only as wide as its buttons.
  - Play/Pause has a black fill and shows the Lucide `play` or `pause` icon.
  - Gear (Lucide `settings`) opens the voice dialog.
  - Speed shows the current value as text, for example `1.2×`, and opens the speed
    dialog.
  - Close (Lucide `x`).
- The icons are Lucide bitmaps, generated through an icon manifest like the reader
  toolbar (`src/components/icons/readerToolbarIcons.manifest`). The pill is a full
  capsule on every theme (radius = half its height), and Play/Pause is a black circle
  (owner, after the first device test). The buttons have clear gaps between them.
- The bar still moves to the top when the current sentence is under it.
- **Voice dialog:** the same options and per-book storage as today. The label changes
  from `ส้มจี๊ด` to **`ส้มจี๊ด (Thai)`** everywhere the label appears, including the More
  panel row.
- **Speed dialog:** 0.8× / 0.9× / 0.95× / 1.0× / 1.15× / 1.25× / 1.3×, default 1.0×. Mostly slower, because the voices read fast (owner, after the first device test). It is one global setting,
  saved like `readAloudVolume`.
- When either dialog opens, audio pauses before the dialog is drawn. This prevents
  stutter while the dialog repaints.
- After a choice or dismiss, playback resumes only if it was playing before the dialog
  opened. *(Agent's call, approved.)*
- A new speed starts the current sentence again at the new speed, so about 1.5 s of
  audio already queued at the old speed is not heard. Changing the voice already works
  this way. *(Agent's call, approved.)*

## Non-goals

- No Prev, Next or volume buttons on screen. The device keys already do these.
- No new voice-selection screen. The existing `overlayPopup` is reused.
- No speed values above 1.5×, and no per-book speed.

## Approach

There is one sensible way to build this. Reuse `overlayPopup` for both dialogs. Today it
receives input only from `handleOverlayInput()`, which requires the toolbar
(`EpubReaderActivity.cpp:3091`). The read-aloud input path needs a branch that gives
input to the popup while it is open. A second, new dialog would look different and would
need separate maintenance, so it was rejected.

For speed, pass the speed as `length_scale` to `vtts_synthesize_stream_ex`
(scale = 1 / speed). This changes phoneme durations, so the pitch stays the same.
Faster speech also means fewer frames to synthesise, so real-time margin does not get
worse. No new allocation is needed.

## Constraints

- E-ink: every dialog paint is a refresh. Pausing first keeps the audio worker from
  competing with the repaint.
- The Thai i18n blob is full: after unused strings are stripped, a speed title
  ("ความเร็วอ่าน") puts it at 32799 bytes, over the 32767 limit. So the speed dialog has
  **no title**: its options (`0.8×`…`1.5×`) explain themselves. The voice dialog keeps
  `STR_READ_ALOUD_VOICE`. *(Planning finding; agent's call.)*
- A new persisted setting needs a `SCOPE.md` check and a settings entry. It must cost
  nothing in builds without `CROSSPOINT_READ_ALOUD`.

## Left to the builder

- The exact pill size, button size, gaps, and how the speed text is drawn, within the
  look of the approved mockup (`.superpowers/brainstorm/.../bar-pill.html`).
- How to store the speed value, for example an index 0–3 into a constexpr table.
- Whether the speed row also appears in Settings next to Read-aloud volume.

## Verification

- Host tests for `layoutBar` and `hitBar`: four buttons, a centred pill, and the
  top/bottom move.
- On the Plus, capture each state over serial with `CMD:SCREENSHOT`: playing, paused,
  voice dialog and speed dialog. Check that audio stops when a dialog opens, that 1.5×
  and 0.8× are audibly different, and that playback resumes only when it was playing.
  The owner tests on hardware before any PR.

## Addendum: speed panel (owner-approved, 2026-12-05)

After the device test the owner asked for a nicer speed dialog and chose a chip grid.

- A capsule panel floats above the control pill, or below it when the pill is at the top.
  Its header shows a snail (left), the current value in bold (centre) and a rabbit (right).
  Below the header are capsule chips in two rows: 0.8× 0.9× 0.95× 1.0× / 1.15× 1.25× 1.3×,
  with the second row centred. The current value is a black chip. The pill's Speed button
  is outlined while the panel is open.
- Tapping a chip chooses that speed and closes the panel. Tapping outside, or Back, closes
  it without a change. A tap inside the panel but not on a chip does nothing. Pause and
  resume work as before.
- `ReadAloudBar` draws the panel itself, like the pill (`layoutSpeedPanel`, `hitSpeedPanel`
  and `drawSpeedPanel`, host-tested). The voice dialog keeps `overlayPopup`. Lucide
  `snail` and `rabbit` are added to the icon manifest.
