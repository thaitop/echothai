#pragma once

#include <cstdint>

#if CROSSPOINT_READ_ALOUD
class Bitmap;
class GfxRenderer;

struct ListeningText {
  const char* title;
  const char* detail;   // author and progress
  const char* status;   // reading aloud, since when
  const char* battery;  // refreshed every few minutes, see drawListeningBattery()
};

// The screen-off listening screen: on black, the whole cover in a white frame at the top,
// and the text in the space under the frame. Leaves the frame in the buffer and returns the
// battery line's y for drawListeningBattery().
int drawListeningScreen(GfxRenderer& renderer, const Bitmap* cover, const ListeningText& text);
// Redraws only the battery line of a drawn listening screen.
void drawListeningBattery(GfxRenderer& renderer, int y, const char* battery);
#endif
