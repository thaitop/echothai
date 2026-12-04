#include <gtest/gtest.h>

#include "src/readaloud/ListeningScreen.h"

namespace {

constexpr int kH = 1216;

TEST(ReadAloudListening, FadeZeroAbove65Percent) {
  for (int y = 0; y < kH * 65 / 100; y++) ASSERT_EQ(fadeLevel(y, kH), 0) << y;
}

TEST(ReadAloudListening, FadeFullInLast15Percent) {
  for (int y = kH - kH * 15 / 100; y < kH; y++) ASSERT_EQ(fadeLevel(y, kH), 255) << y;
}

TEST(ReadAloudListening, FadeMonotonic) {
  int prev = 0;
  for (int y = 0; y < kH; y++) {
    const int level = fadeLevel(y, kH);
    ASSERT_GE(level, prev) << y;
    prev = level;
  }
  EXPECT_GT(fadeLevel(kH * 75 / 100, kH), 0);
  EXPECT_LT(fadeLevel(kH * 75 / 100, kH), 255);
}

}  // namespace
