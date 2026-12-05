# Library rows with covers and reading progress

Date: 2026-12-05. Target: Metalio E-Ink4-Plus (the only EchoThai board).

## Intent

The owner wants to see, on the Library screen, how far they have read each
book, and to recognise books by their cover. Today a Library row shows only a
title, an author and a file-type icon
(`src/activities/library/LibraryListActivity.cpp:846`),
so the reader cannot tell which books are started, finished or untouched.

The owner's reference is a phone-style e-reader shelf: one book per row, the
cover on the left, then title, author, a progress bar and a percentage.

## Goals

- Every book row shows its cover, title, author, a progress bar and a
  progress label.
- Every EPUB/XTC book gets a real cover, including books never opened. Missing
  covers are generated after the screen first appears (owner's choice "ก").
- The header reads "ชั้นหนังสือ N เล่ม" (book count).
- Everything the Library does today keeps working: Recent/Title/Author tabs,
  sort-direction toggle, search, group headings and collapsed groups,
  long-press menus and delete, swipe-to-delete, button and touch navigation,
  the position readout, and the index rebuild.

## Non-goals

- Chapter text such as "บทที่ 2 จาก 6 บท". The saved position is an EPUB
  spine index, which often does not match real chapters (cover and contents
  pages are spine items), so the label would mislead. Percent only.
- Loan dates and book source ("คืน 24/10/2026", "(Hibrary)"): the device has
  no such data.
- A list/grid view toggle and a separate filter button. The existing sort tabs
  stay; the grid layout already exists on the Home screen.
- Generating covers for the whole card in one pass.

## Anti-goals

- The Library must not become slow to open. The list paints at once; covers
  fill in afterwards.
- No allocation proportional to the size of the library. Per-row state stays
  bounded by one page, as today (`LibraryListActivity.h:176`).
- No change in look or behaviour for any other screen that uses `fui::list`.

## Constraints

- `fui::list` (`freeink-sdk/libs/ui/FreeInkUI/include/components/lists/list.h`)
  draws a square icon, a label, a subtitle and a value slot. It has no hook for
  custom row content and no progress bar.
- The SDK is the owner's fork (`thaitop/freeink-sdk`, branch
  `thai-eink4plus-readaloud`), so it can be changed and bumped here.
- Cover thumbnails are BMP files in each book's cache directory. The path comes
  from `Epub::getThumbBmpPath(height)` / `Xtc::getThumbBmpPath(height)` and
  needs no parsed book. `Epub::generateThumbBmpFromSource()` builds one
  without opening the book (`HomeActivity.cpp:174`). Each takes about 0.5-1 s.
- `loadBookProgress()` (`src/util/BookProgress.cpp`) returns a percent or -1.
  It parses book metadata, so it is not free: call it only for visible rows.
- Only one `Epub`/`Xtc` object may live at a time (stack and heap budget; see
  the comment at `HomeActivity.cpp:150`).
- The visible window is decided on the render task: `syncTabListViewport` /
  `ListNav::syncToProps` set `topIndex` inside `buildRows` (`list.h:395-408`),
  and touch drags move it without the activity seeing it. The main task cannot
  know the page in advance.
- The render task already reads the index and the SD in `buildRows`
  (`rowTextFor`), under the render lock. SD access must stay under that lock,
  because SD fonts read glyphs at draw time (`LibraryListActivity.cpp:85-88`).
- Precedent: Home loads covers (including `generateThumbBmpFromSource`) and
  progress on the render task, after the first `displayBuffer`, then calls
  `requestUpdate()` for a second paint (`HomeActivity.cpp:756-762`). The Plus
  render task has a 16 KB stack (`ActivityManager.cpp:61`).

## Approaches considered

1. **Draw rows with `bookCard` inside the existing list.** First proposal.
   Not possible as is: `fui::list` cannot host custom row content.
2. **1ก — add an optional row painter to `fui::list` (chosen).** The list keeps
   layout, paging, selection, touch, long press, swipe-delete and section
   headings. The Library supplies a function that draws the cover, text and
   progress inside each row. About 20-30 lines in the SDK; other callers do not
   set the painter and are unchanged.
3. **1ข — the Library draws `bookCard`s itself.** No SDK change, but paging,
   selection and touch handling would be rewritten in the activity, duplicating
   `fui::list`. Swipe-to-delete and group headings would be lost or rewritten.
4. **Cover grid like Home.** Rejected: too little room for progress text.

The owner chose approach 2 (1ก).

## Design

### SDK: row painter hook

Add to `ListProps`:

```cpp
// Optional custom content for selectable rows. Called after the row background
// is drawn, with the row's padded content rect and resolved style. Return true
// when the row was drawn; false falls back to the normal icon/label layout.
// Header rows never use it. Row height comes from rowHeight (a minimum) and
// the normal measurement, so set rowHeight to the painter's height.
bool (*rowPainter)(DrawTarget& target, Rect content, const ListItem& item,
                   const BoxStyle& style, void* ctx) = nullptr;
void* rowPainterCtx = nullptr;
```

In the row draw loop, after the background/border fill and the `content`
rect (`list.h`, around the `Rect content = row.inset(...)` line), call the
painter if set; if it returns true, skip icon, value and label drawing but
still draw the selection marker. Layout, hit testing, swipe reveal and nav
feedback do not change. Partial trailing rows use the same painter (clipped).

### Library row

- Row height fixed (`props.rowHeight`) to fit a cover of about 2:3 and three
  text lines; target four rows per page on the Plus portrait screen. The
  builder picks the exact value from the theme metrics.
- Left: the cover, drawn from the thumbnail BMP with
  `BaseTheme::drawCoverThumbFill`, or `BaseTheme::drawCoverPlaceholder` while
  the cover is missing or for files without a cover (TXT without a companion
  image, other types). The same pattern exists in
  `HomeWidgets.cpp:drawCover`.
- Right: title (bold, up to 2 lines, ellipsized), author (1 line), then at the
  bottom a progress bar and a label:
  - progress -1 or 0 → "ยังไม่ได้อ่าน", no bar fill
  - 100 → "อ่านจบแล้ว", full bar
  - otherwise → "อ่านแล้ว" on the left and "32%" on the right, bar filled
- In the Author sort the author line still shows (today it is hidden there
  because the heading carries it); the builder may keep it hidden if the
  heading makes it redundant.
- Selected row: draw in `style.foreground` over `style.background`, as the
  list does today, so selection stays visible.
- Collapsed group rows (headings only) keep the normal text layout: the
  painter returns false for them.

### Per-page data (render task, in `buildRows`)

A small per-window cache in the activity, sized like `winTitles` (one page
plus one), keyed by entry index:

- progress percent (`int8_t`, -1 = none),
- cover state: present / missing / none-possible / failed,
- the thumbnail path (`std::string`, one per visible row).

`buildRows` already knows the real window after `syncTabListViewport`. For
each row it materializes, it fills the cache entry if the entry changed: book
path from the index, thumb path from a temporary `Epub`/`Xtc` (one at a time,
no `load()`), `Storage.exists()`, and `loadBookProgress()`. This follows the
Home precedent and keeps one paint per page turn with progress already shown.
Cost: `loadBookProgress()` returns at once for unread books (no
`progress.bin`, `BookProgress.cpp:27`); read books cost a metadata load each.

### Filling missing covers

Same shape as Home: in `render()`, after `displayBuffer`, if the cache has rows
marked missing, generate their covers one at a time, still on the render task
under the lock, then `requestUpdate()` once so a second paint shows them all.
Failed covers are marked failed for this visit and keep the placeholder.

Owner's choice: one batch and one refresh per page. While a page's covers are
being made (about 2-4 s, only the first time that page is seen), input waits
until the batch ends. Per-cover refreshes were rejected as too much flashing.

The generation core (pick the thumb path, companion cover for TXT,
`generateThumbBmpFromSource` / `Xtc::generateThumbBmp`) is extracted from
`HomeActivity::loadGridCover` into a helper with no popup and no
`RecentBook` side effects. Home keeps its popup, its `coverBmpPath` updates and
its gray-copy remake by calling the helper; Home's behaviour does not change.
The Library only makes missing covers; it does not remake old ones that lack a
gray copy.

### Header and footer

- New string `STR_LIBRARY_SHELF_COUNT` ("ชั้นหนังสือ %d เล่ม" / "Library: %d
  books"), N = `index.bookCount()` (every indexed book, independent of tab,
  grouping or filter), formatted into a member string after the index opens
  or is rebuilt, so `headerTitle()` returns a stable pointer. Search and
  degraded titles keep priority.
- Position readout and hold-help stay as they are.

## Memory and performance

- Per-window cache: at most ~7 rows; strings for thumb paths, ~100 bytes each.
  Bounded by the page, not the library.
- Thumbnail drawing streams the BMP from SD row by row; no full-image buffer.
- `loadBookProgress()` per visible row whose entry changed: near zero for
  unread books, a metadata load for read ones, on the render task.
- Cover generation: about 0.5-1 s per new cover, only once per book (the file
  is kept in the book's cache).

## Verification

- Host build for the Plus env and the existing host tests.
- On the device (owner): open the Library with a card that has never-opened
  books; the list appears at once with placeholders, covers fill in, and a
  second visit shows them immediately. Check started, finished and unread
  labels against books in each state. Check all three tabs, search, long press,
  swipe-delete, collapsed groups, and button navigation.
- Serial screenshot of the Library page for visual review.

## Left to the builder

- Exact row height, cover size, fonts, and spacing from theme metrics.
- Thumbnail height: prefer a height already used elsewhere, so the Home screen
  and the Library share files where possible.
- Name and location of the shared cover-generation helper.
