// The Thai front-end in lib/Vtts must give the same token ids as somjeed's
// tools/text_ids (patched vendor copy) that the voice was trained with.
#include <gtest/gtest.h>

#include <cstdlib>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

extern "C" {
#include "vtts.h"
#include "vtts_text.h"
}

extern "C" {
int g_tableAllocs = 0;
// Overrides the weak hook: counts scratch the front-end takes outside the workspace.
void* vtts_table_alloc(size_t n) {
  g_tableAllocs++;
  return malloc(n);
}
}

namespace {

struct Golden {
  std::string text;
  std::string ids;  // " 1 2 3 | 1 4 5" like text_ids prints
  int chunks;
};

std::vector<Golden> loadGolden() {
  std::vector<Golden> out;
  std::ifstream in(VTTS_GOLDEN_PATH);
  std::string line;
  while (std::getline(in, line)) {
    const size_t t1 = line.find('\t');
    const size_t t2 = line.find('\t', t1 + 1);
    if (t1 == std::string::npos || t2 == std::string::npos) continue;
    Golden g{line.substr(0, t1), line.substr(t1 + 1 + 3, t2 - t1 - 1 - 3), std::stoi(line.substr(t2 + 1))};
    out.push_back(g);
  }
  return out;
}

int collect(const int32_t* ids, int n, void* user) {
  auto* s = static_cast<std::string*>(user);
  if (!s->empty()) *s += " |";
  for (int i = 0; i < n; i++) *s += " " + std::to_string(ids[i]);
  return 0;
}

int runThai(const std::string& text, std::string& out) {
  vtts_lang lang;
  if (vtts_text_lang_for(VTTS_TOKSET_TH_EN, "th", &lang)) return -100;
  auto ws = std::make_unique<vtts_text_ws>();
  vtts_text_opts o{};
  o.lang = lang;
  return vtts_text_to_ids_ex(text.c_str(), ws.get(), &o, collect, &out);
}

TEST(VttsThaiFrontend, MatchesSomjeedGolden) {
  const auto golden = loadGolden();
  ASSERT_GE(golden.size(), 14u);
  for (const auto& g : golden) {
    std::string got;
    const int chunks = runThai(g.text, got);
    EXPECT_EQ(chunks, g.chunks) << g.text;
    EXPECT_EQ(got, g.ids) << g.text;
  }
}

TEST(VttsThaiFrontend, LatinOnlyTextGivesNoIds) {
  std::string got;
  EXPECT_EQ(runThai("Hello world", got), 0);
  EXPECT_TRUE(got.empty());
}

TEST(VttsThaiFrontend, OnlyThaiFrontEndIsBuilt) {
  vtts_lang lang;
  EXPECT_EQ(vtts_text_lang_for(VTTS_TOKSET_TH_EN, "th", &lang), 0);
  EXPECT_NE(vtts_text_lang_for(VTTS_TOKSET_ZH_EN, "zh", &lang), 0);  // other front-ends are compiled out
}

TEST(VttsThaiFrontend, EnglishScratchComesFromTheAllocHook) {
  std::string got;
  ASSERT_GE(runThai("ฉันชอบ iPhone มาก", got), 1);
  EXPECT_GT(g_tableAllocs, 0);
}

}  // namespace
