#include <gtest/gtest.h>

#include "src/readaloud/ReadAloudBar.h"

namespace {

RaWord word(uint16_t page, int16_t y, int16_t h = 30) {
  RaWord w{};
  w.text = "x";
  w.page = page;
  w.x = 40;
  w.y = y;
  w.w = 50;
  w.h = h;
  return w;
}

TEST(ReadAloudBar, BarAtBottomByDefault) {
  const RaBarLayout l = layoutBar(600, 800, 80, false);
  EXPECT_GT(l.bar.y, 600);
  EXPECT_LE(l.bar.y + l.bar.h, 800);
  EXPECT_GE(l.bar.x, 0);
  EXPECT_LE(l.bar.x + l.bar.w, 600);
  const RaBarLayout top = layoutBar(600, 800, 80, true);
  EXPECT_LT(top.bar.y, 100);
  EXPECT_EQ(top.bar.h, 80);
}

TEST(ReadAloudBar, HitTestMapsSixButtons) {
  const RaBarLayout l = layoutBar(600, 800, 80, false);
  const RaBarAction expected[6] = {RaBarAction::Prev,    RaBarAction::PlayPause, RaBarAction::Next,
                                   RaBarAction::VolDown, RaBarAction::VolUp,     RaBarAction::Close};
  for (int i = 0; i < 6; i++) {
    const RaRect& b = l.buttons[i];
    EXPECT_EQ(hitBar(l, b.x + b.w / 2, b.y + b.h / 2), expected[i]) << i;
    if (i > 0) EXPECT_GE(b.x, l.buttons[i - 1].x + l.buttons[i - 1].w);
  }
  EXPECT_EQ(hitBar(l, 300, 100), RaBarAction::None);
}

TEST(ReadAloudBar, SentenceOnLastLineIsUnderBar) {
  const RaBarLayout l = layoutBar(600, 800, 80, false);
  const RaWord words[3] = {word(4, 500), word(4, l.bar.y + 10), word(5, 50)};
  EXPECT_TRUE(sentenceUnderBar(l, words, RaSentence{0, 2}, 4));
}

TEST(ReadAloudBar, SentenceAboveBarIsNot) {
  const RaBarLayout l = layoutBar(600, 800, 80, false);
  // The word on the next page sits where the bar is, but that page is not shown.
  const RaWord words[3] = {word(4, 500), word(4, 540), word(5, l.bar.y + 10)};
  EXPECT_FALSE(sentenceUnderBar(l, words, RaSentence{0, 2}, 4));
}

}  // namespace
