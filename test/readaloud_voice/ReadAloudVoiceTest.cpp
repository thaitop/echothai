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
  EXPECT_EQ(validateVoiceBlob(nullptr, 0, &m), VoiceError::BadModel);
}

TEST(ReadAloudVoice, RejectsGarbage) {
  std::vector<uint8_t> junk(4096, 0x5A);
  vtts_model m{};
  EXPECT_EQ(validateVoiceBlob(junk.data(), junk.size(), &m), VoiceError::BadModel);
}

TEST(ReadAloudVoice, RejectsWrongTokenSet) {
  vtts_model m{};
  m.token_set = VTTS_TOKSET_VI_EN;
  m.sample_rate = 22050;
  EXPECT_EQ(checkVoiceModel(m), VoiceError::WrongTokenSet);
}

TEST(ReadAloudVoice, RejectsMissingRate) {
  vtts_model m{};
  m.token_set = VTTS_TOKSET_TH_EN;
  m.sample_rate = 0;
  EXPECT_EQ(checkVoiceModel(m), VoiceError::BadModel);
}

TEST(ReadAloudVoice, AcceptsSomjeed) {
  const char* env = std::getenv("SOMJEED_MODEL");
  const char* home = std::getenv("HOME");
  const std::string path =
      env ? env : std::string(home ? home : "") + "/Documents/GitHub/somjeed/build/device-sd/voice/somjeed112.vtts";
  auto blob = readFile(path);
  if (blob.empty()) GTEST_SKIP() << "voice file not found: " << path;
  vtts_model m{};
  EXPECT_EQ(validateVoiceBlob(blob.data(), blob.size(), &m), VoiceError::None);
  EXPECT_EQ(m.sample_rate, 22050);
}

}  // namespace
