#include "ListeningScreen.h"

uint8_t fadeLevel(const int y, const int screenH) {
  const int start = screenH - screenH * 35 / 100;
  const int solid = screenH - screenH * 15 / 100;
  if (y < start) return 0;
  if (y >= solid) return 255;
  return static_cast<uint8_t>((y - start) * 255 / (solid - start));
}

#if CROSSPOINT_READ_ALOUD
#include <Bitmap.h>
#include <GfxRenderer.h>

#include "fontIds.h"

namespace {
// 4x4 ordered dither thresholds, spread over 0..255.
constexpr uint8_t kBayer[4][4] = {{8, 136, 40, 168}, {200, 72, 232, 104}, {56, 184, 24, 152}, {248, 120, 216, 88}};
}  // namespace

void drawListeningScreen(GfxRenderer& renderer, const Bitmap* cover, const char* title, const char* status) {
  const int w = renderer.getScreenWidth();
  const int h = renderer.getScreenHeight();
  renderer.clearScreen();
  if (cover) {
    renderer.drawBitmap(*cover, 0, 0, w, h, 0, 0);
  } else {
    renderer.fillRect(0, 0, w, h, true);
  }
  for (int y = h - h * 35 / 100; y < h; y++) {
    const uint8_t level = fadeLevel(y, h);
    for (int x = 0; x < w; x++) {
      if (kBayer[y & 3][x & 3] < level) renderer.drawPixel(x, y, true);
    }
  }
  const int textTop = h - h * 15 / 100;
  const int lineH = renderer.getLineHeight(UI_12_FONT_ID);
  renderer.drawCenteredText(UI_12_FONT_ID, textTop + lineH / 2, title, false, EpdFontFamily::BOLD);
  renderer.drawCenteredText(UI_12_FONT_ID, textTop + lineH * 2, status, false);
}
#endif
