// The Thai front-end in lib/Vtts must give the same token ids as somjeed's
// tools/text_ids (patched vendor copy) that the voice was trained with.
#include <gtest/gtest.h>

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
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

int runThai(const std::string& text, std::string& out, const vtts_th_en* thEn = nullptr) {
  vtts_lang lang;
  if (vtts_text_lang_for(VTTS_TOKSET_TH_EN, "th", &lang)) return -100;
  auto ws = std::make_unique<vtts_text_ws>();
  vtts_text_opts o{};
  o.lang = lang;
  o.th_en = thEn;
  return vtts_text_to_ids_ex(text.c_str(), ws.get(), &o, collect, &out);
}

// somjeed's corpus/data/th_en.bin, the table the device reads from /voice/th_en.bin.
std::vector<uint32_t> loadTable() {
  std::ifstream in(VTTS_TH_EN_PATH, std::ios::binary);
  std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  std::vector<uint32_t> words((bytes.size() + 3) / 4);  // u32 storage: the table must be aligned
  std::memcpy(words.data(), bytes.data(), bytes.size());
  words.push_back(static_cast<uint32_t>(bytes.size()));  // the size, removed by tableSize()
  return words;
}

size_t tableSize(const std::vector<uint32_t>& t) { return t.back(); }

const uint8_t* tableBytes(const std::vector<uint32_t>& t) { return reinterpret_cast<const uint8_t*>(t.data()); }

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

TEST(VttsThaiFrontend, LatinOnlyTextGivesNoIdsWithoutTable) {
  std::string got;
  EXPECT_EQ(runThai("Hello world", got), 0);
  EXPECT_TRUE(got.empty());
}

// English words read as their Thai spelling, with no space token added around them.
TEST(VttsThaiFrontend, EnglishWordReadsLikeItsThaiSpelling) {
  const auto table = loadTable();
  vtts_th_en t;
  ASSERT_EQ(vtts_th_en_init(&t, tableBytes(table), tableSize(table)), 0);
  std::string en, th, letters, spelled;
  ASSERT_EQ(runThai("ผมใช้ computer ทุกวัน", en, &t), 1);
  ASSERT_EQ(runThai("ผมใช้คอมพิวเตอร์ทุกวัน", th, &t), 1);
  EXPECT_EQ(en, th);
  // an unlisted word is spelled by its letters' Thai names
  ASSERT_EQ(runThai("xq", letters, &t), 1);
  ASSERT_EQ(runThai("เอ็กซ์คิว", spelled, &t), 1);
  EXPECT_EQ(letters, spelled);
}

// The voice was trained without the table, so it must not change text with no Latin letters.
TEST(VttsThaiFrontend, TableKeepsThaiOnlyIds) {
  const auto table = loadTable();
  vtts_th_en t;
  ASSERT_EQ(vtts_th_en_init(&t, tableBytes(table), tableSize(table)), 0);
  std::vector<std::string> texts{"ขาย/เช่า", "ไป#มา", "กรุงเทพ-เชียงใหม่"};
  for (const auto& g : loadGolden()) {
    const bool latin =
        std::any_of(g.text.begin(), g.text.end(), [](char c) { return (c | 0x20) >= 'a' && (c | 0x20) <= 'z'; });
    if (!latin) texts.push_back(g.text);
  }
  for (const auto& text : texts) {
    std::string without, with;
    EXPECT_EQ(runThai(text, without), runThai(text, with, &t)) << text;
    EXPECT_EQ(without, with) << text;
  }
}

TEST(VttsThaiFrontend, SingleLetterReadsItsName) {
  const auto table = loadTable();
  vtts_th_en t;
  ASSERT_EQ(vtts_th_en_init(&t, tableBytes(table), tableSize(table)), 0);
  std::string usa, spelled;
  ASSERT_EQ(runThai("USA", usa, &t), 1);
  ASSERT_EQ(runThai("ยูเอสเอ", spelled, &t), 1);
  EXPECT_EQ(usa, spelled);
  EXPECT_EQ(usa.substr(usa.size() - std::string(" 117 137 157 2").size()), " 117 137 157 2");  // เอ
}

TEST(VttsThaiFrontend, DamagedTableIsRefused) {
  auto table = loadTable();
  const size_t size = tableSize(table);
  vtts_th_en t;
  EXPECT_NE(vtts_th_en_init(&t, tableBytes(table), size - 1), 0);
  reinterpret_cast<uint8_t*>(table.data())[size - 1] = 200;  // an id outside th-en's Thai ids
  EXPECT_NE(vtts_th_en_init(&t, tableBytes(table), size), 0);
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
