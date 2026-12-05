#include "ReadAloudSession.h"

#if CROSSPOINT_READ_ALOUD
#include <Epub/Page.h>
#include <Epub/Section.h>
#include <GfxRenderer.h>
#include <Logging.h>

#include <algorithm>

#include "CrossPointSettings.h"
#include "clippings/ClippingText.h"

namespace {
// Sentences queued in the engine ahead of the one being heard.
constexpr size_t kAhead = 2;
constexpr size_t kMaxHistory = 32;
// The control pill in logical px (height, button, speed button, gap, pad, margin).
constexpr RaBarMetrics kBarLogical{56, 44, 72, 16, 6, 12};
// The Speed panel in logical px (chip width, chip height, gap, pad, header, offset).
constexpr RaSpeedMetrics kSpeedLogical{60, 40, 8, 10, 28, 8};
// Longest a repaint holds synthesis: a page with gray text takes ~0.7-1 s (measured), and
// the hold ends early when the page is drawn. Bounded so a lost repaint cannot stop the voice.
constexpr uint32_t kPaintHoldMs = 2500;
// A sentence waits this long for its page at most, so a lost repaint cannot stop the voice.
constexpr unsigned long kPaintTimeoutMs = 3000;
}  // namespace

void ReadAloudSession::holdForPaint() {
  if (playing()) engine.holdSynthesis(kPaintHoldMs);
}

void ReadAloudSession::onPainted() {
  engine.holdSynthesis(0);
  const int32_t id = openOnPaint.exchange(-1);
  if (id >= 0) engine.openSentence(static_cast<uint16_t>(id));
}

VoiceError ReadAloudSession::start(Section& section, const int page, const bool play, const ReadAloudVoice v) {
  if (engine.loaded() && engine.voice() != v) {
    stop();
    engine.unload();  // two voices do not fit in PSRAM together
  }
  if (!engine.loaded()) {
    const VoiceError err = engine.load(v);
    if (err != VoiceError::None) return err;
  }
  engine.setVolume(SETTINGS.readAloudVolume);
  engine.setLengthScale(raLengthScale(SETTINGS.readAloudSpeed));
  if (play) engine.resume();
  history.clear();
  seek({static_cast<uint16_t>(std::max(0, std::min(page, static_cast<int>(section.pageCount) - 1))), 0});
  isActive = true;
  return VoiceError::None;
}

void ReadAloudSession::stop() {
  if (!isActive) return;
  isActive = false;
  engine.holdSynthesis(0);
  openOnPaint = -1;
  engine.restart();
  engine.pause();
  pending.clear();
  spoken.clear();
  history.clear();
  shownId = -1;
}

void ReadAloudSession::seek(const Cursor at) {
  engine.restart();
  openOnPaint = -1;
  pending.clear();
  spoken.clear();
  cursor = at;
  chapterDone = false;
  shownId = -1;
}

void ReadAloudSession::togglePause() {
  if (engine.paused()) {
    engine.resume();
  } else {
    engine.pause();
  }
}

void ReadAloudSession::nextSentence() {
  for (size_t i = 0; i < spoken.size(); i++) {
    if (spoken[i].id != shownId) continue;
    if (i + 1 < spoken.size()) {
      seek(spoken[i + 1].at);
    } else if (!pending.empty()) {
      seek(pending.front().at);
    }
    return;
  }
}

void ReadAloudSession::previousSentence() {
  if (history.empty()) return;
  Cursor target = history.back();  // the sentence being heard: restart it
  history.pop_back();
  if (!history.empty()) {
    target = history.back();
    history.pop_back();
  }
  seek(target);
}

void ReadAloudSession::changeVolume(const int delta) {
  const int v = std::max(0, std::min(100, static_cast<int>(SETTINGS.readAloudVolume) + delta));
  if (v == SETTINGS.readAloudVolume) return;
  SETTINGS.readAloudVolume = static_cast<uint8_t>(v);
  engine.setVolume(static_cast<uint8_t>(v));
  SETTINGS.saveToFile();
}

void ReadAloudSession::setSpeed(const uint8_t index) {
  const uint8_t i = std::min<uint8_t>(index, kRaSpeedCount - 1);
  if (i == SETTINGS.readAloudSpeed) return;
  SETTINGS.readAloudSpeed = i;
  engine.setLengthScale(raLengthScale(i));
  SETTINGS.saveToFile();
  // Audio already made at the old speed is dropped: the shown sentence starts again.
  if (spoken.empty()) return;
  Cursor at = spoken.front().at;
  for (const Spoken& s : spoken) {
    if (s.id == shownId) {
      at = s.at;
      if (!history.empty()) history.pop_back();  // shown again: pushed again
      break;
    }
  }
  seek(at);
}

uint8_t ReadAloudSession::speed() const { return SETTINGS.readAloudSpeed; }

ReadAloudSession::Event ReadAloudSession::tick(Section& section, const int shownPage, int& page) {
  if (!isActive) return Event::None;
  while (!chapterDone && engine.queued() < kAhead) {
    if (pending.empty()) {
      if (!prepare(section)) break;
      continue;
    }
    Spoken next = std::move(pending.front());
    pending.pop_front();
    next.id = nextId++;
    if (!engine.enqueue(next.id, next.text)) {
      pending.push_front(std::move(next));
      break;
    }
    spoken.push_back(std::move(next));
  }

  // Playback stops before each sentence: show it, and onPainted() lets it play. Paused after
  // a seek, playback never reaches the gate, so the first sentence is shown at once.
  int32_t waiting = engine.waitingSentence();
  if (waiting < 0 && engine.paused() && shownId < 0 && !spoken.empty()) waiting = spoken.front().id;
  if (waiting >= 0 && waiting != shownId) {
    const auto it = std::find_if(spoken.begin(), spoken.end(), [&](const Spoken& s) { return s.id == waiting; });
    if (it == spoken.end()) {
      engine.openSentence(static_cast<uint16_t>(waiting));  // not ours to show (dropped by a seek)
    } else {
      spoken.erase(spoken.begin(), it);
      shownId = waiting;
      history.push_back(spoken.front().at);
      if (history.size() > kMaxHistory) history.erase(history.begin());
      openOnPaint = waiting;
      paintAskedAt = millis();
      page = spoken.front().words.front().page;
      return page != shownPage ? Event::ShowPage : Event::Redraw;
    }
  }
  if (openOnPaint.load() >= 0 && millis() - paintAskedAt > kPaintTimeoutMs) onPainted();
  if (chapterDone && pending.empty() && engine.idle()) return Event::NextChapter;
  return Event::None;
}

bool ReadAloudSession::prepare(Section& section) {
  const int count = section.pageCount;
  if (cursor.page >= count) {
    // A partial chapter is extended once the reader's page nears its end.
    if (!section.isBuilding() && !section.isPartial()) chapterDone = true;
    return false;
  }
  // A sentence may run onto the next page: wait until the build has laid it out.
  if (cursor.page + 1 >= count && section.isBuilding()) return false;

  std::vector<RaWord> words;
  std::vector<std::unique_ptr<Page>> keep;  // owns the text the words point at
  extractWords(section, cursor.page, words, keep);
  const size_t nextPageStart = words.size();
  if (cursor.page + 1 < count) extractWords(section, cursor.page + 1, words, keep);

  std::vector<RaSentence> sentences;
  splitSentences(words.data(), words.size(), std::min<size_t>(cursor.skip, nextPageStart), kRaMaxSentenceLetters,
                 sentences);
  Cursor next{static_cast<uint16_t>(cursor.page + 1), 0};
  for (const RaSentence& s : sentences) {
    if (s.firstWord >= nextPageStart) break;
    Spoken item;
    item.at = {cursor.page, s.firstWord};
    item.text = sentenceText(words.data(), s);
    item.words.assign(words.begin() + s.firstWord, words.begin() + s.lastWord + 1);
    for (RaWord& w : item.words) w.text = nullptr;
    if (s.lastWord >= nextPageStart) next.skip = static_cast<uint16_t>(s.lastWord - nextPageStart + 1);
    pending.push_back(std::move(item));
  }
  cursor = next;
  return true;
}

// Word boxes relative to the page origin, as ClipSelectionActivity::extractWords measures them.
void ReadAloudSession::extractWords(Section& section, const uint16_t page, std::vector<RaWord>& out,
                                    std::vector<std::unique_ptr<Page>>& keep) const {
  std::unique_ptr<Page> p = section.loadPage(page);
  if (!p) {
    LOG_ERR("RA", "page %u failed to load", page);
    return;
  }
  const int fontId = SETTINGS.getReaderFontId();
  const bool needsFontPrewarm = renderer.isSdCardFont(fontId);
  bool paragraphPending = false;
  for (const auto& element : p->elements) {
    if (element->getTag() != TAG_PageLine) continue;
    const auto& line = static_cast<const PageLine&>(*element);
    const auto& block = line.getBlock();
    if (!block || !block->valid() || block->wordCount() == 0) continue;
    if (needsFontPrewarm) {
      uint8_t styleMask = 0;
      for (uint16_t i = 0; i < block->wordCount(); ++i) {
        styleMask |= static_cast<uint8_t>(1U << (static_cast<uint8_t>(block->wordStyle(i)) & 0x03));
      }
      const char* text = block->wordText(0);
      const uint16_t lastWord = block->wordCount() - 1;
      const size_t textLength = block->wordText(lastWord) + block->wordTextLen(lastWord) + 1 - text;
      renderer.ensureSdCardFontReady(fontId, &text, &textLength, 1, false, false, styleMask);
    }
    const int8_t characterSpacing = block->getBlockStyle().characterSpacing;
    const int lineFont = TextBlock::renderFontId(renderer, block->blockFontId(fontId), fontId);
    const int rubyShift = block->getRubyShift(renderer.getFontAscenderSize(lineFont));
    for (uint16_t i = 0; i < block->wordCount(); ++i) {
      if (block->wordStartsParagraph(i)) paragraphPending = true;
      const char* text = block->wordText(i);
      if (!clippingText::hasVisibleText(text)) continue;
      const auto style = static_cast<EpdFontFamily::Style>(block->wordStyle(i) & ~EpdFontFamily::UNDERLINE);
      const int wordFont = TextBlock::renderFontId(renderer, block->wordFontId(i, fontId), fontId);
      int width = renderer.getTextAdvanceX(wordFont, block->laidOutWord(i), style, characterSpacing);
      if (width <= 0) continue;
      if (i + 1 < block->wordCount() && block->wordXpos(i + 1) > block->wordXpos(i)) {
        width = std::min(width, static_cast<int>(block->wordXpos(i + 1) - block->wordXpos(i)));
      }
      const auto range = block->wordSourceRange(i);
      RaWord w{};
      w.text = text;
      w.srcStart = range.start;
      w.srcEnd = range.end;
      w.page = page;
      w.x = static_cast<int16_t>(line.xPos + block->wordXpos(i));
      w.y = static_cast<int16_t>(line.yPos + rubyShift + block->wordYOffset(renderer, fontId, i));
      w.w = static_cast<int16_t>(width);
      w.h = static_cast<int16_t>(renderer.getLineHeight(wordFont));
      w.paragraphStart = paragraphPending;
      paragraphPending = false;
      out.push_back(w);
    }
  }
  keep.push_back(std::move(p));
}

const ReadAloudSession::Spoken* ReadAloudSession::shown() const {
  if (!isActive || spoken.empty() || spoken.front().id != shownId) return nullptr;
  return &spoken.front();
}

void ReadAloudSession::drawHighlight(const int page, const int marginLeft, const int marginTop) const {
  const Spoken* s = shown();
  if (!s) return;
  for (const RaWord& w : s->words) {
    if (w.page != page) continue;
    renderer.fillRectDither(marginLeft + w.x, marginTop + w.y, w.w, w.h, Color::LightGray,
                            GfxRenderer::DitherMode::PreserveInk);
  }
}

RaBarLayout ReadAloudSession::layoutFor(const bool atTop) const {
  const float s = renderer.uiScale();
  const auto px = [s](const int v) { return static_cast<int>(v * s + 0.5f); };
  const RaBarMetrics m{px(kBarLogical.height), px(kBarLogical.button), px(kBarLogical.speedWidth),
                       px(kBarLogical.gap),    px(kBarLogical.pad),    px(kBarLogical.margin)};
  return layoutBar(renderer.getScreenWidth(), renderer.getScreenHeight(), m, atTop);
}

RaSpeedLayout ReadAloudSession::speedLayout() const {
  const float s = renderer.uiScale();
  const auto px = [s](const int v) { return static_cast<int>(v * s + 0.5f); };
  const RaSpeedMetrics m{px(kSpeedLogical.chipW), px(kSpeedLogical.chipH),   px(kSpeedLogical.gap),
                         px(kSpeedLogical.pad),   px(kSpeedLogical.headerH), px(kSpeedLogical.offset)};
  return layoutSpeedPanel(layoutFor(barAtTop), renderer.getScreenHeight(), m);
}

void ReadAloudSession::drawControls(const int page, const int marginLeft, const int marginTop, const bool speedPanel) {
  if (!isActive) return;
  bool top = false;
  if (const Spoken* s = shown()) {
    std::vector<RaWord> placed(s->words);
    for (RaWord& w : placed) {
      w.x = static_cast<int16_t>(w.x + marginLeft);
      w.y = static_cast<int16_t>(w.y + marginTop);
    }
    const RaSentence all{0, static_cast<uint16_t>(placed.size() - 1)};
    top = sentenceUnderBar(layoutFor(false), placed.data(), all, static_cast<uint16_t>(page));
  }
  barAtTop = top;
  drawBar(renderer, layoutFor(top), engine.paused(), speed(), speedPanel);
  if (speedPanel) drawSpeedPanel(renderer, speedLayout(), speed());
}

RaBarAction ReadAloudSession::hitControls(const int x, const int y) const {
  return isActive ? hitBar(layoutFor(barAtTop), x, y) : RaBarAction::None;
}

int ReadAloudSession::hitSpeedPanel(const int x, const int y) const { return ::hitSpeedPanel(speedLayout(), x, y); }
#endif
