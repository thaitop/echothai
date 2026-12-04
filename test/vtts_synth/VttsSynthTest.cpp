// lib/Vtts must synthesize the same PCM as somjeed's tools/vtts_ids (the runtime the
// voice was checked with). The voice file is not in the repo: set SOMJEED_MODEL, or the
// default path in the somjeed checkout is used; the parity test is skipped without it.
#include <gtest/gtest.h>

#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

extern "C" {
#include "vtts.h"
}

extern "C" {
int g_tableAllocs = 0;
// Overrides the weak hook: counts the synthesizer's table allocations.
void* vtts_table_alloc(size_t n) {
  g_tableAllocs++;
  return malloc(n);
}
}

namespace {

const int32_t kIds[] = {1, 119, 129, 152, 160, 122, 128, 156, 161, 113, 127, 129, 158, 113, 139, 155, 159, 2};
constexpr int kNumIds = sizeof(kIds) / sizeof(kIds[0]);

std::vector<char> readFile(const std::string& path) {
  std::ifstream f(path, std::ios::binary);
  return std::vector<char>(std::istreambuf_iterator<char>(f), {});
}

std::string modelPath() {
  if (const char* p = std::getenv("SOMJEED_MODEL")) return p;
  const char* home = std::getenv("HOME");
  return std::string(home ? home : "") + "/Documents/GitHub/somjeed/build/device-sd/voice/somjeed112.vtts";
}

struct Collect {
  std::vector<float> pcm;
};

int onPcm(const float* pcm, long n, void* user) {
  auto* c = static_cast<Collect*>(user);
  c->pcm.insert(c->pcm.end(), pcm, pcm + n);
  return 0;
}

class VttsSynth : public ::testing::Test {
 protected:
  void SetUp() override {
    blob = readFile(modelPath());
    if (blob.empty()) GTEST_SKIP() << "voice file not found: " << modelPath();
    ASSERT_EQ(vtts_init(&m, blob.data(), blob.size()), 0);
    const auto raw = readFile(VTTS_REF_PCM_PATH);
    ref.resize(raw.size() / sizeof(float));
    memcpy(ref.data(), raw.data(), ref.size() * sizeof(float));
    ASSERT_EQ(ref.size(), 24064u);
  }
  std::vector<char> blob;
  vtts_model m{};
  std::vector<float> ref;
};

TEST_F(VttsSynth, StreamMatchesSomjeedRuntime) {
  const size_t bytes = vtts_stream_arena_bytes(&m, kNumIds, 64);
  std::vector<char> arena(bytes);
  Collect c;
  const long n = vtts_synthesize_stream_ex(&m, kIds, kNumIds, 1.0f, 8, 64, onPcm, &c, arena.data(), bytes);
  ASSERT_EQ(n, static_cast<long>(ref.size()));
  ASSERT_EQ(c.pcm.size(), ref.size());
  float worst = 0;
  for (size_t i = 0; i < ref.size(); i++) worst = std::max(worst, std::fabs(c.pcm[i] - ref[i]));
  EXPECT_LE(worst, 1e-4f);
}

TEST_F(VttsSynth, TablesComeFromTheAllocHook) {
  const size_t bytes = vtts_stream_arena_bytes(&m, kNumIds, 64);
  std::vector<char> arena(bytes);
  Collect c;
  ASSERT_GT(vtts_synthesize_stream_ex(&m, kIds, kNumIds, 1.0f, 8, 64, onPcm, &c, arena.data(), bytes), 0);
  EXPECT_GT(g_tableAllocs, 0);
}

}  // namespace
