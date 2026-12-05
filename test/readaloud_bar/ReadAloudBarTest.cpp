#include <gtest/gtest.h>

#include <cstdlib>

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

constexpr RaBarMetrics kM{84, 66, 92, 24, 9, 18};
constexpr int kW = 1072, kH = 1448;

TEST(ReadAloudBar, PillCentredAtBottom) {
  const RaBarLayout l = layoutBar(kW, kH, kM, false);
  EXPECT_EQ(l.bar.y + l.bar.h, kH - kM.margin);
  EXPECT_LE(std::abs((l.bar.x * 2 + l.bar.w) - kW), 1);
  EXPECT_EQ(l.bar.w, 2 * kM.pad + 3 * kM.button + kM.speedWidth + 3 * kM.gap);
  EXPECT_EQ(l.bar.h, kM.height);
}

TEST(ReadAloudBar, PillAtTop) {
  const RaBarLayout l = layoutBar(kW, kH, kM, true);
  EXPECT_EQ(l.bar.y, kM.margin);
}

TEST(ReadAloudBar, HitTestMapsFourButtons) {
  const RaBarLayout l = layoutBar(kW, kH, kM, false);
  const RaBarAction expected[4] = {RaBarAction::PlayPause, RaBarAction::Voice, RaBarAction::Speed, RaBarAction::Close};
  for (int i = 0; i < 4; i++) {
    const RaRect& b = l.buttons[i];
    EXPECT_EQ(hitBar(l, b.x + b.w / 2, b.y + b.h / 2), expected[i]) << i;
    EXPECT_EQ(b.y - l.bar.y, l.bar.y + l.bar.h - (b.y + b.h)) << i;  // vertically centred
    if (i > 0) EXPECT_GE(b.x, l.buttons[i - 1].x + l.buttons[i - 1].w + kM.gap) << i;
  }
  EXPECT_EQ(l.buttons[2].w, kM.speedWidth);
  EXPECT_EQ(hitBar(l, 10, 10), RaBarAction::None);
  const RaRect& a = l.buttons[0];
  EXPECT_EQ(hitBar(l, a.x + a.w + kM.gap / 2, a.y + a.h / 2), RaBarAction::None);  // in a gap
}

TEST(ReadAloudBar, SpeedTable) {
  ASSERT_EQ(kRaSpeedCount, 7);
  ASSERT_EQ(kRaDefaultSpeed, 3);
  const char* labels[kRaSpeedCount] = {"0.8×", "0.9×", "0.95×", "1.0×", "1.15×", "1.25×", "1.3×"};
  const float scales[kRaSpeedCount] = {1 / 0.8f, 1 / 0.9f, 1 / 0.95f, 1.0f, 1 / 1.15f, 1 / 1.25f, 1 / 1.3f};
  for (uint8_t i = 0; i < kRaSpeedCount; i++) {
    EXPECT_STREQ(raSpeedLabel(i), labels[i]) << int(i);
    EXPECT_NEAR(raLengthScale(i), scales[i], 1e-4) << int(i);
  }
  EXPECT_EQ(raLengthScale(9), 1.0f);
  EXPECT_STREQ(raSpeedLabel(9), "1.0×");
}

TEST(ReadAloudBar, SentenceOnLastLineIsUnderBar) {
  const RaBarLayout l = layoutBar(kW, kH, kM, false);
  const RaWord words[3] = {word(4, 500), word(4, l.bar.y + 10), word(5, 50)};
  EXPECT_TRUE(sentenceUnderBar(l, words, RaSentence{0, 2}, 4));
}

TEST(ReadAloudBar, SentenceAboveBarIsNot) {
  const RaBarLayout l = layoutBar(kW, kH, kM, false);
  // The word on the next page sits where the bar is, but that page is not shown.
  const RaWord words[3] = {word(4, 500), word(4, 540), word(5, l.bar.y + 10)};
  EXPECT_FALSE(sentenceUnderBar(l, words, RaSentence{0, 2}, 4));
}

constexpr RaSpeedMetrics kS{120, 86, 17, 26, 60, 21};

TEST(ReadAloudBar, SpeedPanelAbovePill) {
  const RaBarLayout b = layoutBar(kW, kH, kM, false);
  const RaSpeedLayout p = layoutSpeedPanel(b, kH, kS);
  EXPECT_EQ(p.panel.y + p.panel.h, b.bar.y - kS.offset);
  EXPECT_EQ(p.panel.w, 4 * kS.chipW + 3 * kS.gap + 2 * kS.pad);
  EXPECT_LE(std::abs((p.panel.x * 2 + p.panel.w) - (b.bar.x * 2 + b.bar.w)), 1);
}

TEST(ReadAloudBar, SpeedPanelBelowTopPill) {
  const RaBarLayout b = layoutBar(kW, kH, kM, true);
  const RaSpeedLayout p = layoutSpeedPanel(b, kH, kS);
  EXPECT_EQ(p.panel.y, b.bar.y + b.bar.h + kS.offset);
}

TEST(ReadAloudBar, SpeedPanelChipsAndHits) {
  const RaSpeedLayout p = layoutSpeedPanel(layoutBar(kW, kH, kM, false), kH, kS);
  for (int i = 0; i < kRaSpeedCount; i++) {
    const RaRect& c = p.chips[i];
    EXPECT_EQ(c.w, kS.chipW) << i;
    EXPECT_EQ(c.h, kS.chipH) << i;
    EXPECT_EQ(c.y, i < 4 ? p.chips[0].y : p.chips[0].y + kS.chipH + kS.gap) << i;
    EXPECT_EQ(hitSpeedPanel(p, c.x + c.w / 2, c.y + c.h / 2), i) << i;
  }
  for (int i = 1; i < 4; i++) EXPECT_EQ(p.chips[i].x, p.chips[i - 1].x + kS.chipW + kS.gap) << i;
  // Row two (three chips) is centred under row one (four chips).
  EXPECT_LE(std::abs((p.chips[4].x - p.chips[0].x) - (p.chips[3].x + p.chips[3].w - (p.chips[6].x + p.chips[6].w))), 1);
  EXPECT_EQ(hitSpeedPanel(p, p.header.x + p.header.w / 2, p.header.y + p.header.h / 2), kRaHitNone);
  EXPECT_EQ(hitSpeedPanel(p, p.panel.x + p.panel.w / 2, p.panel.y - 5), kRaHitOutside);
}

}  // namespace
