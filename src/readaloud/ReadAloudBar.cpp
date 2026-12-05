#include "ReadAloudBar.h"

namespace {
constexpr RaBarAction kOrder[4] = {RaBarAction::PlayPause, RaBarAction::Voice, RaBarAction::Speed, RaBarAction::Close};
constexpr const char* kSpeedLabels[kRaSpeedCount] = {"0.8×", "0.9×", "0.95×", "1.0×", "1.15×", "1.25×", "1.3×"};
// Append only: settings store the index.
constexpr float kSpeeds[kRaSpeedCount] = {0.8f, 0.9f, 0.95f, 1.0f, 1.15f, 1.25f, 1.3f};
}  // namespace

RaBarLayout layoutBar(const int screenW, const int screenH, const RaBarMetrics& m, const bool atTop) {
  RaBarLayout l{};
  const int w = 2 * m.pad + 3 * m.button + m.speedWidth + 3 * m.gap;
  l.bar = {(screenW - w) / 2, atTop ? m.margin : screenH - m.height - m.margin, w, m.height};
  const int by = l.bar.y + (m.height - m.button) / 2;
  int x = l.bar.x + m.pad;
  for (int i = 0; i < 4; i++) {
    const int bw = kOrder[i] == RaBarAction::Speed ? m.speedWidth : m.button;
    l.buttons[i] = {x, by, bw, m.button};
    x += bw + m.gap;
  }
  return l;
}

RaBarAction hitBar(const RaBarLayout& layout, const int x, const int y) {
  for (int i = 0; i < 4; i++) {
    if (layout.buttons[i].contains(x, y)) return kOrder[i];
  }
  return RaBarAction::None;
}

const char* raSpeedLabel(const uint8_t index) { return kSpeedLabels[index < kRaSpeedCount ? index : kRaDefaultSpeed]; }

float raLengthScale(const uint8_t index) { return 1.0f / kSpeeds[index < kRaSpeedCount ? index : kRaDefaultSpeed]; }

RaSpeedLayout layoutSpeedPanel(const RaBarLayout& bar, const int screenH, const RaSpeedMetrics& m) {
  RaSpeedLayout l{};
  const int w = 4 * m.chipW + 3 * m.gap + 2 * m.pad;
  const int h = 2 * m.pad + m.headerH + 2 * m.gap + 2 * m.chipH;
  const bool below = bar.bar.y + bar.bar.h / 2 < screenH / 2;
  l.panel = {bar.bar.x + (bar.bar.w - w) / 2, below ? bar.bar.y + bar.bar.h + m.offset : bar.bar.y - m.offset - h, w,
             h};
  l.header = {l.panel.x + m.pad, l.panel.y + m.pad, w - 2 * m.pad, m.headerH};
  const int rowY = l.header.y + m.headerH + m.gap;
  for (int i = 0; i < kRaSpeedCount; i++) {
    const int row = i < 4 ? 0 : 1;
    const int col = row == 0 ? i : i - 4;
    const int x0 = l.header.x + (row == 0 ? 0 : (m.chipW + m.gap) / 2);
    l.chips[i] = {x0 + col * (m.chipW + m.gap), rowY + row * (m.chipH + m.gap), m.chipW, m.chipH};
  }
  return l;
}

int hitSpeedPanel(const RaSpeedLayout& layout, const int x, const int y) {
  if (!layout.panel.contains(x, y)) return kRaHitOutside;
  for (int i = 0; i < kRaSpeedCount; i++) {
    if (layout.chips[i].contains(x, y)) return i;
  }
  return kRaHitNone;
}

bool sentenceUnderBar(const RaBarLayout& layout, const RaWord* words, const RaSentence& sentence, const uint16_t page) {
  const RaRect& b = layout.bar;
  for (uint16_t i = sentence.firstWord; i <= sentence.lastWord; i++) {
    const RaWord& w = words[i];
    if (w.page == page && w.y < b.y + b.h && w.y + w.h > b.y) return true;
  }
  return false;
}

#if CROSSPOINT_READ_ALOUD
#include <FreeInkUIIcon.h>
#include <GfxRenderer.h>

#include "components/UiAppHelpers.h"
#include "components/icons/readAloudIcons.h"

namespace fui = freeink::ui;

namespace {
// Icons are 24 logical px, scaled down from the 48 px artwork.
void drawIconIn(const GfxRenderer& renderer, const RaRect& r, const freeink::Icon& art, const bool white) {
  const int size = static_cast<int>(24 * renderer.uiScale() + 0.5f);
  fui::GfxRendererTarget target = makeUiTarget(renderer);
  const fui::Rect rect{static_cast<int16_t>(r.x + (r.w - size) / 2), static_cast<int16_t>(r.y + (r.h - size) / 2),
                       static_cast<int16_t>(size), static_cast<int16_t>(size)};
  target.bitmap(rect, fui::bitmapFromIcon(art), fui::BitmapMode::Contain,
                fui::Paint::solid(white ? fui::Color::White : fui::Color::Black));
}

void drawTextIn(const GfxRenderer& renderer, const RaRect& r, const int font, const char* text, const bool black) {
  const int tw = renderer.getTextWidth(font, text, EpdFontFamily::BOLD);
  renderer.drawText(font, r.x + (r.w - tw) / 2, r.y + (r.h - renderer.getLineHeight(font)) / 2, text, black,
                    EpdFontFamily::BOLD);
}

// A capsule on every theme: fully round ends.
void capsule(const GfxRenderer& renderer, const RaRect& r, const int border, const bool filled) {
  renderer.fillRoundedRect(r.x, r.y, r.w, r.h, r.h / 2, filled ? Color::Black : Color::White);
  if (border > 0) renderer.drawRoundedRect(r.x, r.y, r.w, r.h, border, r.h / 2, true);
}
}  // namespace

void drawBar(const GfxRenderer& renderer, const RaBarLayout& layout, const bool paused, const uint8_t speedIndex,
             const bool speedOpen) {
  capsule(renderer, layout.bar, 2, false);
  const RaRect& play = layout.buttons[0];
  capsule(renderer, play, 0, true);  // a circle
  drawIconIn(renderer, play, paused ? icon_ra_play_48 : icon_ra_pause_48, true);
  drawIconIn(renderer, layout.buttons[1], icon_ra_voice_48, false);
  const RaRect& speed = layout.buttons[2];
  if (speedOpen) renderer.drawRoundedRect(speed.x, speed.y, speed.w, speed.h, 2, speed.h / 2, true);
  drawTextIn(renderer, speed, uiScaleSpec().titleFontId, raSpeedLabel(speedIndex), true);
  drawIconIn(renderer, layout.buttons[3], icon_ra_close_48, false);
}

void drawSpeedPanel(const GfxRenderer& renderer, const RaSpeedLayout& layout, const uint8_t selected) {
  const RaRect& p = layout.panel;
  renderer.fillRoundedRect(p.x, p.y, p.w, p.h, layout.chips[0].h / 2 + 12, Color::White);
  renderer.drawRoundedRect(p.x, p.y, p.w, p.h, 2, layout.chips[0].h / 2 + 12, true);
  const RaRect& h = layout.header;
  drawIconIn(renderer, {h.x, h.y, h.h, h.h}, icon_ra_slow_48, false);
  drawIconIn(renderer, {h.x + h.w - h.h, h.y, h.h, h.h}, icon_ra_fast_48, false);
  drawTextIn(renderer, h, uiScaleSpec().titleFontId, raSpeedLabel(selected), true);
  const int font = uiScaleSpec().bodyFontId;
  for (int i = 0; i < kRaSpeedCount; i++) {
    const bool on = i == selected;
    capsule(renderer, layout.chips[i], on ? 0 : 2, on);
    drawTextIn(renderer, layout.chips[i], font, raSpeedLabel(static_cast<uint8_t>(i)), !on);
  }
}
#endif
