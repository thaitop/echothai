#include "ReadAloudBar.h"

namespace {
constexpr int kMargin = 12;
constexpr RaBarAction kOrder[6] = {RaBarAction::Prev,    RaBarAction::PlayPause, RaBarAction::Next,
                                   RaBarAction::VolDown, RaBarAction::VolUp,     RaBarAction::Close};
}  // namespace

RaBarLayout layoutBar(const int screenW, const int screenH, const int barH, const bool atTop) {
  RaBarLayout l{};
  l.bar = {kMargin, atTop ? kMargin : screenH - barH - kMargin, screenW - 2 * kMargin, barH};
  const int step = l.bar.w / 6;
  for (int i = 0; i < 6; i++) l.buttons[i] = {l.bar.x + i * step, l.bar.y, step, barH};
  return l;
}

RaBarAction hitBar(const RaBarLayout& layout, const int x, const int y) {
  for (int i = 0; i < 6; i++) {
    if (layout.buttons[i].contains(x, y)) return kOrder[i];
  }
  return RaBarAction::None;
}

bool sentenceUnderBar(const RaBarLayout& layout, const RaWord* words, const RaSentence& sentence,
                      const uint16_t page) {
  const RaRect& b = layout.bar;
  for (uint16_t i = sentence.firstWord; i <= sentence.lastWord; i++) {
    const RaWord& w = words[i];
    if (w.page == page && w.y < b.y + b.h && w.y + w.h > b.y) return true;
  }
  return false;
}

#if CROSSPOINT_READ_ALOUD
#include <GfxRenderer.h>

namespace {
void triangle(const GfxRenderer& r, const int cx, const int cy, const int s, const bool right) {
  const int d = right ? s : -s;
  const int xs[3] = {cx - d / 2, cx - d / 2, cx + d / 2};
  const int ys[3] = {cy - s / 2, cy + s / 2, cy};
  r.fillPolygon(xs, ys, 3, true);
}

void drawIcon(const GfxRenderer& r, const RaBarAction action, const RaRect& b, const bool paused) {
  const int cx = b.x + b.w / 2, cy = b.y + b.h / 2;
  const int s = b.h * 2 / 5;
  switch (action) {
    case RaBarAction::Prev:
      r.fillRect(cx - s / 2 - 3, cy - s / 2, 4, s, true);
      triangle(r, cx + 2, cy, s, false);
      break;
    case RaBarAction::Next:
      triangle(r, cx - 2, cy, s, true);
      r.fillRect(cx + s / 2 - 1, cy - s / 2, 4, s, true);
      break;
    case RaBarAction::PlayPause:
      if (paused) {
        triangle(r, cx + 2, cy, s, true);
      } else {
        r.fillRect(cx - s / 2, cy - s / 2, s / 3, s, true);
        r.fillRect(cx + s / 2 - s / 3, cy - s / 2, s / 3, s, true);
      }
      break;
    case RaBarAction::VolDown:
    case RaBarAction::VolUp: {
      // Speaker: a box and a cone, then - or +.
      const int sx = cx - s / 2 - 4;
      r.fillRect(sx, cy - s / 6, s / 4, s / 3, true);
      const int xs[4] = {sx + s / 4, sx + s / 2, sx + s / 2, sx + s / 4};
      const int ys[4] = {cy - s / 6, cy - s / 2, cy + s / 2, cy + s / 6};
      r.fillPolygon(xs, ys, 4, true);
      const int mx = sx + s / 2 + s / 3;
      r.fillRect(mx, cy - 2, s / 2, 4, true);
      if (action == RaBarAction::VolUp) r.fillRect(mx + s / 4 - 2, cy - s / 4, 4, s / 2, true);
      break;
    }
    case RaBarAction::Close:
      r.drawLine(cx - s / 2, cy - s / 2, cx + s / 2, cy + s / 2, 4, true);
      r.drawLine(cx - s / 2, cy + s / 2, cx + s / 2, cy - s / 2, 4, true);
      break;
    case RaBarAction::None:
      break;
  }
}
}  // namespace

void drawBar(const GfxRenderer& renderer, const RaBarLayout& layout, const bool paused) {
  const RaRect& b = layout.bar;
  renderer.fillRoundedRect(b.x, b.y, b.w, b.h, 12, Color::White);
  renderer.drawRoundedRect(b.x, b.y, b.w, b.h, 2, 12, true);
  for (int i = 0; i < 6; i++) drawIcon(renderer, kOrder[i], layout.buttons[i], paused);
}
#endif
