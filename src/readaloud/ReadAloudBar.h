#pragma once

#include <cstdint>

#include "SentenceSplitter.h"

struct RaRect {
  int x, y, w, h;
  bool contains(int px, int py) const { return px >= x && px < x + w && py >= y && py < y + h; }
};

enum class RaBarAction { None, Prev, PlayPause, Next, VolDown, VolUp, Close };

// The floating read-aloud controls: six equal buttons in the order of RaBarAction.
struct RaBarLayout {
  RaRect bar;
  RaRect buttons[6];
};

RaBarLayout layoutBar(int screenW, int screenH, int barH, bool atTop);
RaBarAction hitBar(const RaBarLayout& layout, int x, int y);
// True when a word of the sentence on `page` overlaps the bar, which then moves to the top.
bool sentenceUnderBar(const RaBarLayout& layout, const RaWord* words, const RaSentence& sentence, uint16_t page);

#if CROSSPOINT_READ_ALOUD
class GfxRenderer;
void drawBar(const GfxRenderer& renderer, const RaBarLayout& layout, bool paused);
#endif
