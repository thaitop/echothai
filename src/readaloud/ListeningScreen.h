#pragma once

#include <cstdint>

// How dark the screen-off listening screen is at row y: 0 keeps the cover, 255 is black.
// The bottom 35% fades and the last 15% is solid, where the title and status go.
uint8_t fadeLevel(int y, int screenH);

#if CROSSPOINT_READ_ALOUD
class Bitmap;
class GfxRenderer;
// Draws the book cover (or a black screen without one) fading to black at the bottom, with
// the title and status in white. Leaves the frame in the buffer; the caller shows it.
void drawListeningScreen(GfxRenderer& renderer, const Bitmap* cover, const char* title, const char* status);
#endif
