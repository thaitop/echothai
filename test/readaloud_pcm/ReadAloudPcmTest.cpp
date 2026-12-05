#include <gtest/gtest.h>

#include <cmath>
#include <cstring>
#include <vector>

#include "src/readaloud/PcmRing.h"
#include "src/readaloud/PeakLimiter.h"
#include "src/readaloud/Resampler.h"

namespace {

TEST(PcmRing, RoundTripsSamples) {
  std::vector<int16_t> buf(8);
  PcmRing r(buf.data(), buf.size());
  const int16_t in[5] = {1, 2, 3, 4, 5};
  EXPECT_EQ(r.write(in, 5), 5u);
  int16_t out[5] = {};
  EXPECT_EQ(r.readForPlayback(out, 5), 5u);
  EXPECT_EQ(std::memcmp(in, out, sizeof in), 0);
}

TEST(PcmRing, WrapsAround) {
  std::vector<int16_t> buf(4);
  PcmRing r(buf.data(), buf.size());
  const int16_t a[3] = {1, 2, 3}, b[3] = {4, 5, 6};
  int16_t out[3];
  r.write(a, 3);
  r.readForPlayback(out, 3);
  EXPECT_EQ(r.write(b, 3), 3u);
  r.readForPlayback(out, 3);
  EXPECT_EQ(out[0], 4);
  EXPECT_EQ(out[2], 6);
}

TEST(PcmRing, WriteStopsWhenFull) {
  std::vector<int16_t> buf(4);
  PcmRing r(buf.data(), buf.size());
  const int16_t in[6] = {1, 2, 3, 4, 5, 6};
  EXPECT_EQ(r.write(in, 6), 4u);
  EXPECT_EQ(r.freeSamples(), 0u);
}

TEST(PcmRing, UnderrunReturnsSilenceNotStaleData) {
  std::vector<int16_t> buf(4);
  PcmRing r(buf.data(), buf.size());
  const int16_t in[4] = {9, 9, 9, 9};
  int16_t out[4];
  r.write(in, 4);
  r.readForPlayback(out, 4);
  const int16_t two[2] = {7, 7};
  r.write(two, 2);
  EXPECT_EQ(r.readForPlayback(out, 4), 4u);
  EXPECT_EQ(out[0], 7);
  EXPECT_EQ(out[1], 7);
  EXPECT_EQ(out[2], 0);
  EXPECT_EQ(out[3], 0);
}

TEST(PcmRing, AudibleSentenceAdvancesOnlyWhenMarkIsPlayed) {
  std::vector<int16_t> buf(16);
  PcmRing r(buf.data(), buf.size());
  const int16_t s[4] = {1, 1, 1, 1};
  int16_t out[4];
  EXPECT_EQ(r.audibleSentence(), -1);
  r.markSentence(3);
  r.write(s, 4);
  r.markSentence(4);
  r.write(s, 4);
  EXPECT_EQ(r.audibleSentence(), -1);
  r.readForPlayback(out, 1);
  EXPECT_EQ(r.audibleSentence(), 3);
  r.readForPlayback(out, 3);
  EXPECT_EQ(r.audibleSentence(), 3);
  r.readForPlayback(out, 1);
  EXPECT_EQ(r.audibleSentence(), 4);
}

TEST(PcmRing, ClearDropsDataAndMarks) {
  std::vector<int16_t> buf(8);
  PcmRing r(buf.data(), buf.size());
  const int16_t s[4] = {5, 5, 5, 5};
  int16_t out[2];
  r.markSentence(1);
  r.write(s, 4);
  r.readForPlayback(out, 1);
  r.clear();
  EXPECT_EQ(r.audibleSentence(), -1);
  EXPECT_EQ(r.available(), 0u);
  r.readForPlayback(out, 2);
  EXPECT_EQ(out[0], 0);
  EXPECT_EQ(r.audibleSentence(), -1);
}

TEST(PcmRing, HeldSamplesStaySilentUntilRelease) {
  std::vector<int16_t> buf(16);
  PcmRing r(buf.data(), buf.size());
  const int16_t s[4] = {3, 3, 3, 3};
  int16_t out[4];
  r.hold();
  r.markSentence(2);
  r.write(s, 4);
  EXPECT_EQ(r.available(), 0u);
  r.readForPlayback(out, 4);
  EXPECT_EQ(out[0], 0);
  EXPECT_EQ(r.audibleSentence(), -1);
  EXPECT_EQ(r.heldSamples(), 4u);
  r.release();
  r.readForPlayback(out, 4);
  EXPECT_EQ(out[0], 3);
  EXPECT_EQ(r.audibleSentence(), 2);
}

TEST(PcmRing, HeldSamplesCountAgainstFreeSpace) {
  std::vector<int16_t> buf(4);
  PcmRing r(buf.data(), buf.size());
  const int16_t s[4] = {1, 1, 1, 1};
  r.hold();
  r.write(s, 3);
  EXPECT_EQ(r.freeSamples(), 1u);
}

TEST(PcmRing, ClearEndsHold) {
  std::vector<int16_t> buf(8);
  PcmRing r(buf.data(), buf.size());
  const int16_t s[2] = {4, 4};
  int16_t out[2];
  r.hold();
  r.write(s, 2);
  r.clear();
  r.write(s, 2);
  r.readForPlayback(out, 2);
  EXPECT_EQ(out[0], 4);
}

TEST(PcmRing, GatedSentenceWaitsUntilOpened) {
  std::vector<int16_t> buf(16);
  PcmRing r(buf.data(), buf.size());
  r.setGated(true);
  const int16_t s[4] = {7, 7, 7, 7};
  int16_t out[4];
  r.markSentence(3);
  r.write(s, 4);
  r.readForPlayback(out, 4);
  EXPECT_EQ(out[0], 0);
  EXPECT_EQ(r.waitingSentence(), 3);
  EXPECT_EQ(r.audibleSentence(), -1);
  r.open(3);
  r.readForPlayback(out, 4);
  EXPECT_EQ(out[0], 7);
  EXPECT_EQ(out[3], 7);
  EXPECT_EQ(r.audibleSentence(), 3);
  EXPECT_EQ(r.waitingSentence(), -1);
}

TEST(PcmRing, GateStopsAtTheNextSentence) {
  std::vector<int16_t> buf(16);
  PcmRing r(buf.data(), buf.size());
  r.setGated(true);
  const int16_t a[4] = {1, 1, 1, 1}, b[4] = {2, 2, 2, 2};
  int16_t out[6];
  r.open(3);
  r.markSentence(3);
  r.write(a, 4);
  r.markSentence(4);
  r.write(b, 4);
  r.readForPlayback(out, 6);
  EXPECT_EQ(out[3], 1);
  EXPECT_EQ(out[4], 0);
  EXPECT_EQ(r.audibleSentence(), 3);
  EXPECT_EQ(r.waitingSentence(), 4);
  r.open(4);
  r.readForPlayback(out, 4);
  EXPECT_EQ(out[0], 2);
  EXPECT_EQ(r.audibleSentence(), 4);
}

TEST(PcmRing, ClearDropsTheWaitingSentence) {
  std::vector<int16_t> buf(8);
  PcmRing r(buf.data(), buf.size());
  r.setGated(true);
  const int16_t s[2] = {5, 5};
  int16_t out[2];
  r.markSentence(1);
  r.write(s, 2);
  r.readForPlayback(out, 2);
  EXPECT_EQ(r.waitingSentence(), 1);
  r.clear();
  EXPECT_EQ(r.waitingSentence(), -1);
}

TEST(Resampler, Resample22050To16000Length) {
  Resampler rs(22050, 16000);
  std::vector<float> in(22050, 0.5f);
  std::vector<int16_t> out(20000);
  size_t got = 0;
  const size_t chunks[] = {1000, 7, 4096, 13, 22050 - 1000 - 7 - 4096 - 13};
  size_t off = 0;
  for (size_t c : chunks) {
    got += rs.process(in.data() + off, c, out.data() + got, out.size() - got);
    off += c;
  }
  EXPECT_NEAR(static_cast<double>(got), 16000.0, 1.0);
  EXPECT_EQ(out[got / 2], static_cast<int16_t>(0.5f * 32767.0f));
}

TEST(Resampler, ClipsToInt16) {
  Resampler rs(16000, 16000);
  const float in[3] = {2.0f, -2.0f, 0.0f};
  int16_t out[3];
  ASSERT_GE(rs.process(in, 3, out, 3), 2u);
  EXPECT_EQ(out[0], 32767);
  EXPECT_EQ(out[1], -32768);
}

TEST(Resampler, AppliesGain) {
  Resampler rs(16000, 16000);
  rs.setGain(2.0f);
  const float in[3] = {0.1f, 0.1f, 0.1f};
  int16_t out[3];
  ASSERT_GE(rs.process(in, 3, out, 3), 1u);
  EXPECT_NEAR(out[0], 0.2f * 32767.0f, 2.0f);
}

TEST(Resampler, GainNeverWrapsPastFullScale) {
  Resampler rs(16000, 16000);
  rs.setGain(3.0f);
  const float in[3] = {0.9f, -0.9f, 0.0f};
  int16_t out[3];
  ASSERT_GE(rs.process(in, 3, out, 3), 2u);
  EXPECT_EQ(out[0], 32767);
  EXPECT_EQ(out[1], -32768);
}

// 22050 Hz: 2 ms lookahead = 44 samples.
TEST(PeakLimiter, QuietSignalPassesUnchanged) {
  PeakLimiter lim(22050, 0.25f);
  std::vector<float> in(200, 0.1f), out(200);
  lim.process(in.data(), 200, 0, 200, out.data());
  for (float v : out) EXPECT_FLOAT_EQ(v, 0.1f);
}

TEST(PeakLimiter, NeverExceedsThreshold) {
  PeakLimiter lim(22050, 0.082f);
  std::vector<float> in(2000), out(2000);
  for (size_t i = 0; i < in.size(); i++) in[i] = (i % 97 == 0) ? 0.3f : 0.01f * static_cast<float>(i % 7);
  lim.process(in.data(), 2000, 0, 2000, out.data());
  for (float v : out) EXPECT_LE(std::fabs(v), 0.082f + 1e-6f);
}

TEST(PeakLimiter, ReducesBeforeThePeak) {
  PeakLimiter lim(22050, 0.095f);
  std::vector<float> in(300, 0.05f), out(300);
  in[100] = 0.5f;
  lim.process(in.data(), 300, 0, 300, out.data());
  EXPECT_NEAR(out[100], 0.095f, 1e-5f);
  EXPECT_LT(out[99], 0.05f);        // already turned down inside the lookahead
  EXPECT_FLOAT_EQ(out[50], 0.05f);  // more than 44 samples before: untouched
}

TEST(PeakLimiter, RecoversAfterThePeak) {
  PeakLimiter lim(22050, 0.095f);
  std::vector<float> in(6000, 0.05f), out(6000);
  in[100] = 0.5f;
  lim.process(in.data(), 6000, 0, 6000, out.data());
  EXPECT_LT(out[101], out[1000]);
  EXPECT_GT(out[5999], 0.049f);  // ~270 ms later: back near full level
}

TEST(PeakLimiter, BlocksOfOneChunkMatchOneCall) {
  PeakLimiter whole(22050, 0.095f), blocks(22050, 0.095f);
  std::vector<float> in(512, 0.05f), a(512), b(512);
  in[70] = 0.5f;  // in the second 64-sample block, within lookahead of the first
  whole.process(in.data(), 512, 0, 512, a.data());
  for (long off = 0; off < 512; off += 64) blocks.process(in.data(), 512, off, 64, b.data() + off);
  for (size_t i = 0; i < a.size(); i++) EXPECT_FLOAT_EQ(a[i], b[i]) << i;
}

TEST(PeakLimiter, StateCarriesAcrossChunksUntilReset) {
  PeakLimiter lim(22050, 0.095f);
  std::vector<float> peak(10, 0.05f), quiet(10, 0.05f), out(10);
  peak[9] = 0.5f;
  lim.process(peak.data(), 10, 0, 10, out.data());
  lim.process(quiet.data(), 10, 0, 10, out.data());
  EXPECT_LT(out[0], 0.05f);  // still recovering from the last chunk's peak
  lim.reset();
  lim.process(quiet.data(), 10, 0, 10, out.data());
  EXPECT_FLOAT_EQ(out[0], 0.05f);
}

TEST(StreamWav, HeaderIs16kMono16Bit) {
  uint8_t h[44];
  makeStreamWavHeader(h);
  EXPECT_EQ(std::memcmp(h, "RIFF", 4), 0);
  EXPECT_EQ(std::memcmp(h + 8, "WAVEfmt ", 8), 0);
  EXPECT_EQ(h[20] | h[21] << 8, 1);  // PCM
  EXPECT_EQ(h[22] | h[23] << 8, 1);  // mono
  EXPECT_EQ(h[24] | h[25] << 8 | h[26] << 16, 16000);
  EXPECT_EQ(h[34] | h[35] << 8, 16);  // bits
  EXPECT_EQ(std::memcmp(h + 36, "data", 4), 0);
}

}  // namespace
