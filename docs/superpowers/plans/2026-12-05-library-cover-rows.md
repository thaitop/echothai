# Library Cover Rows Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Library rows show cover, title, author, progress bar and progress label; missing covers are generated after the page is first shown.

**Architecture:** An optional `rowPainter` hook in the SDK's `fui::list` lets the Library draw custom row content while the list keeps paging, selection, touch, long press, swipe-delete and headings. The Library fills a one-page cache (progress, thumb path, cover state) inside `buildRows` on the render task, paints, then generates the page's missing covers in one batch and repaints once — the same shape as Home (`HomeActivity.cpp:756-762`).

**Tech Stack:** C++17, FreeInkUI (owner's SDK fork, submodule `freeink-sdk`), PlatformIO env `metalio_eink4_plus`.

**Spec:** `docs/superpowers/specs/2026-12-05-library-cover-rows-design.md`

## Global Constraints

- Target board: Metalio E-Ink4-Plus only. Build: `PLATFORMIO_CORE_DIR=~/.platformio-eink4plus ~/.platformio-eink4plus/penv/bin/pio run -e metalio_eink4_plus`.
- No allocation proportional to library size; per-row state is bounded by one page (like `winTitles`).
- Only one `Epub`/`Xtc` object alive at a time; create with `makeUniqueNoThrow`, log and skip on OOM.
- All SD access stays on the render task under the existing render lock, or on paths that already hold it.
- Other `fui::list` callers and the Home screen must look and behave exactly as before.
- Labels: progress -1 or 0 → `STR_LIBRARY_UNREAD` ("ยังไม่ได้อ่าน" / "Not started"); 100 → existing `STR_HOME_FINISHED` ("อ่านจบแล้ว"); otherwise `STR_LIBRARY_READ_SO_FAR` ("อ่านแล้ว" / "Read") left and "N%" right.
- Header: `STR_LIBRARY_SHELF_COUNT` ("ชั้นหนังสือ %d เล่ม" / "Library: %d books"), N = `index.bookCount()`. Search and degraded titles keep priority.
- One batch of cover generation per page, then exactly one `requestUpdate()`; failed covers keep the placeholder until the Library is entered again.
- Commits: CLAUDE.md requires explicit owner approval for every commit (including in the submodule). "Commit" steps below mean: stop, show the diff summary, commit only after approval. Never push.

## Review Focus

1. A row whose book file was deleted since indexing: path read fails or thumb generation fails → placeholder, no crash, no retry loop. (Task 4 step: delete a book from the card via the web UI without rebuilding, open Library.)
2. Collapsed group rows and section headings: painter must return false for collapsed rows so they keep the plain heading layout. (Task 3 device check.)
3. Selected row on button boards: text, bar and label must use the row's `style.foreground` so they invert/stay visible on the selected background. (Task 1 host test asserts the painter receives the selected style.)
4. Leaving the screen or switching tab while covers are generating: generation runs on the render task under lock, so input waits; after the batch the new state must not paint stale cache entries (cache is keyed by entry and reset on tab/sort/search change). (Task 4 device check.)
5. TXT/other files with no cover source: cover state "none-possible", placeholder, never queued for generation. (Task 4 device check with a .txt book.)

---

### Task 1: SDK row painter hook

**Files:**
- Modify: `freeink-sdk/libs/ui/FreeInkUI/include/components/lists/list.h` (`ListProps`, near `rowProvider`; row draw loop after `Rect content = row.inset(Insets{0, sidePad, 0, sidePad});`)
- Test: `freeink-sdk/libs/ui/FreeInkUI/test/host/test_freeinkui.cpp`

**Interfaces:**
- Produces:
  ```cpp
  // in ListProps
  bool (*rowPainter)(DrawTarget& target, Rect content, const ListItem& item,
                     const BoxStyle& style, void* ctx) = nullptr;
  void* rowPainterCtx = nullptr;
  ```
  Called for non-header rows (including the partial trailing row) after the background/border fill. Returning true skips icon, value slot, label and subtitle drawing; the selection marker, hit registration, swipe reveal and nav feedback are unchanged. Row height measurement is unchanged (callers set `rowHeight`).

- [ ] **Step 1: Write failing tests** in `test_freeinkui.cpp`, registered in `main()`:
  - `testListRowPainterReplacesContent`: 3 items with label "Book" and a 24×24 icon, `rowHeight = 60`, painter records each call's `item.actionValue` and `content` and returns true for actionValue 1, false otherwise. Assert: painter called 3 times with values 0,1,2; `content` of call 1 has `height == 60` and `x == row.x + sidePad`; number of `Op::Text` ops == 2 and `Op::Bitmap` ops == 2 (row 1 drew neither); `interactions.count() == 3`.
  - `testListRowPainterSeesSelectedStyle`: `selectedIndex = 0`, rowStyles.selected.foreground = White; painter stores `style.foreground.color`; assert it is `Color::White` for row 0 and not for row 1.
  - `testListRowPainterSkipsHeaders`: item 0 `isHeader = true`; assert painter never receives actionValue of the header.
- [ ] **Step 2: Run** `sh freeink-sdk/libs/ui/FreeInkUI/test/host/run.sh` — expected: compile error (`rowPainter` not a member).
- [ ] **Step 3: Implement** the two fields and the call in the draw loop (wrap the existing icon/value/label block in `if (!painted) { ... }`).
- [ ] **Step 4: Run** `run.sh` — expected: all tests pass in both GRAY16=0 and GRAY16=1 passes.
- [ ] **Step 5: Commit in the submodule** (after owner approval): `feat(ui): optional row painter for list rows`. Then bump the submodule pointer in the parent repo in Task 3's commit.

### Task 2: Shared cover generation helper

**Files:**
- Create: `src/util/BookCover.h`, `src/util/BookCover.cpp`
- Modify: `src/activities/home/HomeActivity.cpp:137-197` (`loadGridCover`)

**Interfaces:**
- Produces:
  ```cpp
  // Thumb BMP path for this book at thumbPx height; false when the file type
  // has no cover source (not EPUB/XTC, or TXT/MD without a companion image).
  bool bookThumbPath(const std::string& bookPath, int thumbPx, std::string& out);
  // Writes that thumb from the book's source. One parser at a time; no UI.
  bool generateBookThumb(const std::string& bookPath, int thumbPx);
  ```
  `generateBookThumb` holds exactly the generation branches of today's `loadGridCover`: TXT/MD → `setupCacheDir()` + `Txt::convertCoverImageToBmp(companion, thumbPath, thumbPx)`; EPUB → `generateThumbBmpFromSource(thumbPx)`; XTC → `load()` then `generateThumbBmp(thumbPx)`.
- `loadGridCover` keeps its `hadThumb`, gray-copy, popup and `coverBmpPath` logic and calls `generateBookThumb(book.path, UITheme::coverThumbPixels(height))` where it now generates.

- [ ] **Step 1: Implement** the helper and switch `loadGridCover` to it. Pure extraction; no behaviour change.
- [ ] **Step 2: Build** the Plus env — expected: success; note flash use (was ~98.4%).
- [ ] **Step 3: Device check (owner flashes, or serial screenshot):** Home with a never-opened book in recents shows its cover as before; delete one thumb in `/.crosspoint/epub_*/` and confirm Home regenerates it with the loading popup.
- [ ] **Step 4: Commit** (after approval): `refactor: share cover thumb generation between screens`.

### Task 3: Library rows with cover, progress and header count

**Files:**
- Modify: `src/activities/library/LibraryListActivity.h`, `src/activities/library/LibraryListActivity.cpp` (`buildRows` :846, `rowTextFor` :724, `headerTitle` :1055, `onEnter`, `resetAfterRebuild`)
- Modify: `lib/I18n/translations/english.yaml`, `lib/I18n/translations/thai.yaml` (add the 3 keys from Global Constraints; regenerate per `.agents/rules/generated-files-cache.md#translation-workflow`)
- Modify: `freeink-sdk` submodule pointer

**Interfaces:**
- Consumes: Task 1 `ListProps::rowPainter`; Task 2 `bookThumbPath`; `loadBookProgress(path)`; `BaseTheme::drawCoverThumbFill`, `BaseTheme::drawCoverPlaceholder`.
- Produces (activity members, used by Task 4):
  ```cpp
  enum class CoverState : uint8_t { Present, Missing, NonePossible, Failed };
  struct RowExtra { int entry = -1; int8_t progress = -1; CoverState cover = CoverState::NonePossible; std::string thumbPath; };
  std::vector<RowExtra> winExtras;   // sized with winTitles (one page + 1)
  int coverThumbPx = 0;              // thumb height in pixels, from the row geometry
  std::string shelfTitle;            // formatted STR_LIBRARY_SHELF_COUNT
  void invalidateRowExtras();        // on tab, sort, search, rebuild, enter
  static bool paintBookRow(fui::DrawTarget&, fui::Rect, const fui::ListItem&, const fui::BoxStyle&, void* ctx);
  ```
  `rowTextFor` gains an optional `std::string* path` out-parameter (store path for pinned rows, `index.readPath` otherwise).

- [ ] **Step 1: Strings.** Add the keys and regenerate. As built: the Thai blob had reached the 15-bit offset limit, so offsets were widened to `uint32_t` in `scripts/gen_i18n.py` and `lib/I18n/I18n.cpp`. Build.
- [ ] **Step 2: Header.** Format `shelfTitle` after the index opens and after rebuild; `headerTitle()` returns search title, then degraded title, then `shelfTitle`.
- [ ] **Step 3: Row geometry.** Set `props.rowHeight` so four book rows fit the Plus portrait body; cover slot 2:3 at the row's content height minus vertical padding; `coverThumbPx` = cover slot height. Remove the file-type icon for book rows (the cover replaces it).
- [ ] **Step 4: Cache fill in `buildRows`.** For each book row materialized: if `winExtras[row].entry != entry`, resolve path, `bookThumbPath` (false → `NonePossible`), `Storage.exists` → `Present`/`Missing`, `loadBookProgress`. Keep `Failed` entries as `Failed` for this visit (a small fixed array of failed entries, or a flag kept across the reset only while the entry is unchanged — builder's choice, bounded by one page).
- [ ] **Step 5: Painter.** `paintBookRow` (ctx = this): returns false for collapsed group rows. Draws the cover (thumb via `drawCoverThumbFill`, otherwise `drawCoverPlaceholder`, 1 px frame), title (bold, max 2 lines, ellipsized), author (1 line; shown in every sort), and at the bottom the bar (outline + fill to percent) and the label per Global Constraints. All ink uses `style.foreground`.
- [ ] **Step 6: Build and screenshot** (`CMD:SCREENSHOT`, see `echothai-build-release` memory): Library Recent tab, Title tab, Author tab, collapsed groups, a search. Expected: four rows per page, labels correct for an unread, a partly read and a finished book, selection visible on the selected row.
- [ ] **Step 7: Commit** (after approval): `feat(library): cover and reading progress on each row`.

### Task 4: Generate missing covers after the page paints

**Files:**
- Modify: `src/activities/library/LibraryListActivity.cpp` (`render` :1084), `.h`

**Interfaces:**
- Consumes: Task 2 `generateBookThumb`; Task 3 `winExtras`, `coverThumbPx`.
- Produces: `bool generateMissingCovers();` — returns true when at least one cover changed state.

- [ ] **Step 1: Implement.** In `render()`, after `UiTabListActivity::render(...)` has displayed the frame (keep the lock: restructure so the lock stays held — e.g. render through a helper that takes `RenderLock&`), call `generateMissingCovers()`: for each `winExtras` entry with `Missing`, `generateBookThumb(path, coverThumbPx)` → `Present` or `Failed`. If anything changed, `requestUpdate()` once. No popup.
- [ ] **Step 2: Build, flash, device check (owner):**
  - First open with many never-opened books: list appears with placeholders, covers fill in with one refresh; turning back to the page later shows covers at once.
  - Review Focus 1, 4, 5 cases.
  - Heap: serial log free heap before/after a page batch; no growth across 10 page turns.
- [ ] **Step 3: Commit** (after approval): `feat(library): make missing covers after the page shows`.

### Task 5: Handoff

- [ ] Run the `firmware-handoff` skill (`.agents/skills/firmware-handoff/SKILL.md`): its checks, four independent reviews, and the owner's acceptance. Hardware testing on the Plus is the owner's.
