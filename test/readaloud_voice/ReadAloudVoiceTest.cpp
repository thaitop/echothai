#include <gtest/gtest.h>

#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "src/readaloud/VoiceFile.h"

namespace {

std::vector<uint8_t> readFile(const std::string& path) {
  std::ifstream f(path, std::ios::binary);
  return std::vector<uint8_t>(std::istreambuf_iterator<char>(f), {});
}

TEST(ReadAloudVoice, RejectsEmptyBlob) {
  vtts_model m{};
  EXPECT_EQ(validateVoiceBlob(nullptr, 0, ReadAloudVoice::Thai, &m), VoiceError::BadModel);
}

TEST(ReadAloudVoice, RejectsGarbage) {
  std::vector<uint8_t> junk(4096, 0x5A);
  vtts_model m{};
  EXPECT_EQ(validateVoiceBlob(junk.data(), junk.size(), ReadAloudVoice::Thai, &m), VoiceError::BadModel);
}

TEST(ReadAloudVoice, RejectsWrongTokenSet) {
  vtts_model m{};
  m.token_set = VTTS_TOKSET_VI_EN;
  m.sample_rate = 22050;
  EXPECT_EQ(checkVoiceModel(m, ReadAloudVoice::Thai), VoiceError::WrongTokenSet);
  EXPECT_EQ(checkVoiceModel(m, ReadAloudVoice::English), VoiceError::WrongTokenSet);  // vi-en starts in "vi"
}

TEST(ReadAloudVoice, RejectsMissingRate) {
  vtts_model m{};
  m.token_set = VTTS_TOKSET_TH_EN;
  m.sample_rate = 0;
  EXPECT_EQ(checkVoiceModel(m, ReadAloudVoice::Thai), VoiceError::BadModel);
}

TEST(ReadAloudVoice, AcceptsSomjeed) {
  const char* env = std::getenv("SOMJEED_MODEL");
  const char* home = std::getenv("HOME");
  const std::string path =
      env ? env : std::string(home ? home : "") + "/Documents/GitHub/somjeed/build/device-sd/voice/somjeed112.vtts";
  auto blob = readFile(path);
  if (blob.empty()) GTEST_SKIP() << "voice file not found: " << path;
  vtts_model m{};
  EXPECT_EQ(validateVoiceBlob(blob.data(), blob.size(), ReadAloudVoice::Thai, &m), VoiceError::None);
  EXPECT_EQ(m.sample_rate, 22050);
}

TEST(ReadAloudVoice, DetectsEnglishLanguageTags) {
  for (const char* t : {"en", "en-US", "EN-gb", "en_GB", "eng", " en "}) EXPECT_TRUE(isEnglishLanguage(t)) << t;
  for (const char* t : {"", "th", "enm", "fr-en", "e"}) EXPECT_FALSE(isEnglishLanguage(t)) << t;
}

TEST(ReadAloudVoice, ResolvesChoice) {
  EXPECT_EQ(resolveVoice(VoiceChoice::Auto, "en-US"), ReadAloudVoice::English);
  EXPECT_EQ(resolveVoice(VoiceChoice::Auto, "th"), ReadAloudVoice::Thai);
  EXPECT_EQ(resolveVoice(VoiceChoice::Auto, ""), ReadAloudVoice::Thai);
  EXPECT_EQ(resolveVoice(VoiceChoice::Thai, "en"), ReadAloudVoice::Thai);
  EXPECT_EQ(resolveVoice(VoiceChoice::English, "th"), ReadAloudVoice::English);
}

TEST(ReadAloudVoice, ChoiceFromByteFallsBackToAuto) {
  EXPECT_EQ(voiceChoiceFromByte(0), VoiceChoice::Auto);
  EXPECT_EQ(voiceChoiceFromByte(1), VoiceChoice::Thai);
  EXPECT_EQ(voiceChoiceFromByte(2), VoiceChoice::English);
  for (int b : {-1, 3, 255}) EXPECT_EQ(voiceChoiceFromByte(b), VoiceChoice::Auto) << b;
}

TEST(ReadAloudVoice, EnglishNeedsEnMode) {
  vtts_model m{};
  m.token_set = VTTS_TOKSET_VI_EN;
  m.sample_rate = 22050;
  m.text_mode = 'e' | ('n' << 8);
  EXPECT_EQ(checkVoiceModel(m, ReadAloudVoice::English), VoiceError::None);
  EXPECT_EQ(checkVoiceModel(m, ReadAloudVoice::Thai), VoiceError::WrongTokenSet);
  m.text_mode = 'v' | ('i' << 8);
  EXPECT_EQ(checkVoiceModel(m, ReadAloudVoice::English), VoiceError::WrongTokenSet);
}

TEST(ReadAloudVoice, PathsPerVoice) {
  EXPECT_STREQ(voicePaths(ReadAloudVoice::Thai).model, "/voice/somjeed.vtts");
  EXPECT_STREQ(voicePaths(ReadAloudVoice::Thai).table, "/voice/th_en.bin");
  EXPECT_STREQ(voicePaths(ReadAloudVoice::English).model, "/voice/vtts-en-nuen-m-v0.11.q8.vtts");
  EXPECT_STREQ(voicePaths(ReadAloudVoice::English).table, "/voice/lex_en.bin");
}

TEST(ReadAloudVoice, AcceptsNuEn) {
  const char* env = std::getenv("NUEN_MODEL");
  const char* home = std::getenv("HOME");
  const std::string path =
      env ? env : std::string(home ? home : "") + "/Documents/GitHub/echothai-voices/vtts-en-nuen-m-v0.11.q8.vtts";
  auto blob = readFile(path);
  if (blob.empty()) GTEST_SKIP() << "voice file not found: " << path;
  vtts_model m{};
  EXPECT_EQ(validateVoiceBlob(blob.data(), blob.size(), ReadAloudVoice::English, &m), VoiceError::None);
  EXPECT_EQ(validateVoiceBlob(blob.data(), blob.size(), ReadAloudVoice::Thai, &m), VoiceError::WrongTokenSet);
  EXPECT_EQ(m.sample_rate, 22050);
}

}  // namespace
