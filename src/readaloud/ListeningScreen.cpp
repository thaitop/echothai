#include "ListeningScreen.h"

#if CROSSPOINT_READ_ALOUD
#include <Bitmap.h>
#include <GfxRenderer.h>

#include "fontIds.h"

namespace {
// The frame around the cover, at the top (physical pixels).
constexpr int kMargin = 24;
constexpr int kBorder = 2;
constexpr int kTextGap = 20;  // logical, above and below the text under the frame
}  // namespace

int drawListeningScreen(GfxRenderer& renderer, const Bitmap* cover, const ListeningText& text) {
  renderer.clearScreen();
  const int small = renderer.getLineHeight(UI_10_FONT_ID);
  const int big = renderer.getLineHeight(UI_12_FONT_ID);
  // The text goes under the frame: title, detail, then status and battery.
  const int textHeight = big + 4 + small + 16 + small + 4 + small;
  int coverBottom;  // physical
  {
    // The cover goes in at its own pixels, so its gray copy lines up with the panel.
    const GfxRenderer::PhysicalScope physical(renderer);
    const int w = renderer.getScreenWidth();
    const int h = renderer.getScreenHeight();
    const int inset = kMargin + kBorder;
    const int textSpace = static_cast<int>((textHeight + 2 * kTextGap) * renderer.uiScale());
    const int maxW = w - 2 * inset, maxH = h - inset - kBorder - textSpace;
    // The whole cover, as wide as the frame allows, at the top; 2:3 without one.
    int cw = maxW, ch = maxW * 3 / 2;
    if (cover && cover->getWidth() > 0 && cover->getHeight() > 0) {
      ch = cover->getHeight() * maxW / cover->getWidth();
    }
    if (ch > maxH) {
      cw = cw * maxH / ch;
      ch = maxH;
    }
    const int cx = (w - cw) / 2, cy = inset;
    coverBottom = cy + ch + kBorder;
    renderer.fillRect(0, 0, w, h, true);
    renderer.drawRect(cx - kBorder, cy - kBorder, cw + 2 * kBorder, ch + 2 * kBorder, kBorder, false);
    if (cover && cover->getWidth() > 0 && cover->getHeight() > 0) {
      renderer.fillRect(cx, cy, cw, ch, false);  // drawBitmap sets only the dark pixels
      renderer.drawBitmap(*cover, cx, cy, cw, ch, 0, 0);
    }
  }
  // Centred in the black space under the frame.
  const int spaceTop = static_cast<int>(coverBottom / renderer.uiScale());
  const int title = spaceTop + (renderer.getScreenHeight() - spaceTop - textHeight) / 2;
  const int detail = title + big + 4;
  const int status = detail + small + 16;
  const int battery = status + small + 4;
  renderer.drawCenteredText(UI_12_FONT_ID, title, text.title, false, EpdFontFamily::BOLD);
  renderer.drawCenteredText(UI_10_FONT_ID, detail, text.detail, false);
  renderer.drawCenteredText(UI_10_FONT_ID, status, text.status, false);
  renderer.drawCenteredText(UI_10_FONT_ID, battery, text.battery, false);
  return battery;
}

void drawListeningBattery(GfxRenderer& renderer, const int y, const char* battery) {
  const int inset = static_cast<int>((kMargin + kBorder) / renderer.uiScale() + 0.999f);
  renderer.fillRect(inset, y, renderer.getScreenWidth() - 2 * inset, renderer.getLineHeight(UI_10_FONT_ID) + 4, true);
  renderer.drawCenteredText(UI_10_FONT_ID, y, battery, false);
}
#endif
