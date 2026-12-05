#pragma once

#include <cstdint>

#include "SentenceSplitter.h"

struct RaRect {
  int x, y, w, h;
  bool contains(int px, int py) const { return px >= x && px < x + w && py >= y && py < y + h; }
};

// Prev and Next are not on the bar: the page keys send them.
enum class RaBarAction { None, PlayPause, Voice, Speed, Close, Prev, Next };

// Bar sizes in physical pixels.
struct RaBarMetrics {
  int height, button, speedWidth, gap, pad, margin;
};

// The floating read-aloud capsule: PlayPause, Voice, Speed and Close, centred.
struct RaBarLayout {
  RaRect bar;
  RaRect buttons[4];
};

RaBarLayout layoutBar(int screenW, int screenH, const RaBarMetrics& m, bool atTop);
RaBarAction hitBar(const RaBarLayout& layout, int x, int y);

// Playback speeds offered by the Speed dialog; the index is what settings store.
constexpr int kRaSpeedCount = 7;
constexpr uint8_t kRaDefaultSpeed = 3;  // 1.0x
const char* raSpeedLabel(uint8_t index);
// vtts length_scale for a speed: 1 / speed. Out of range gives the default.
float raLengthScale(uint8_t index);
// The speed panel: a header (snail, value, rabbit) over chips in rows of 4 and 3.
struct RaSpeedMetrics {
  int chipW, chipH, gap, pad, headerH, offset;
};
struct RaSpeedLayout {
  RaRect panel, header;
  RaRect chips[kRaSpeedCount];
};
// Centred on the pill, `offset` above it, or below it when the pill is at the top.
RaSpeedLayout layoutSpeedPanel(const RaBarLayout& bar, int screenH, const RaSpeedMetrics& m);
constexpr int kRaHitNone = -1;     // inside the panel, not on a chip
constexpr int kRaHitOutside = -2;  // closes the panel
// A chip index, kRaHitNone or kRaHitOutside.
int hitSpeedPanel(const RaSpeedLayout& layout, int x, int y);

// True when a word of the sentence on `page` overlaps the bar, which then moves to the top.
bool sentenceUnderBar(const RaBarLayout& layout, const RaWord* words, const RaSentence& sentence, uint16_t page);

#if CROSSPOINT_READ_ALOUD
class GfxRenderer;
void drawBar(const GfxRenderer& renderer, const RaBarLayout& layout, bool paused, uint8_t speedIndex, bool speedOpen);
void drawSpeedPanel(const GfxRenderer& renderer, const RaSpeedLayout& layout, uint8_t selected);
#endif
