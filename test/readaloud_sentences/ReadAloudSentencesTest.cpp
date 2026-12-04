#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "src/readaloud/SentenceSplitter.h"

namespace {

// Builds words laid out one after another in the source; gapBefore marks a source space.
struct Builder {
  std::vector<std::string> texts;
  std::vector<RaWord> words;
  uint32_t pos = 0;
  Builder& add(const std::string& t, bool gapBefore = false, uint16_t page = 0, bool paragraph = false) {
    if (gapBefore) pos++;
    texts.push_back(t);
    RaWord w{};
    w.srcStart = pos;
    pos += static_cast<uint32_t>(t.size());
    w.srcEnd = pos;
    w.page = page;
    w.paragraphStart = paragraph;
    words.push_back(w);
    return *this;
  }
  std::vector<RaWord>& done() {
    for (size_t i = 0; i < words.size(); i++) words[i].text = texts[i].c_str();
    return words;
  }
};

std::vector<RaSentence> split(std::vector<RaWord>& w, uint16_t cap = kRaMaxSentenceLetters) {
  std::vector<RaSentence> out;
  splitSentences(w.data(), w.size(), 0, cap, out);
  return out;
}

TEST(ReadAloudSentences, SplitsAtThaiSpace) {
  // 60 Thai letters before the space: long enough to end a sentence there.
  std::string longPart;
  for (int i = 0; i < 60; i++) longPart += "ก";
  Builder b;
  auto& w = b.add(longPart).add("เขา", true).add("ไป").add("วัด").done();
  const auto s = split(w);
  ASSERT_EQ(s.size(), 2u);
  EXPECT_EQ(s[0].lastWord, 0);
  EXPECT_EQ(s[1].firstWord, 1);
  EXPECT_EQ(s[1].lastWord, 3);
}

TEST(ReadAloudSentences, ShortThaiPiecesJoinAcrossSpaces) {
  // "หวังหลง พรสวรรค์ ควบคุมเพลิง ระดับ" read as one sentence, not four.
  Builder b;
  auto& w = b.add("หวังหลง").add("พรสวรรค์", true).add("ควบคุม", true).add("เพลิง").add("ระดับ", true).done();
  const auto s = split(w);
  ASSERT_EQ(s.size(), 1u);
  EXPECT_EQ(s[0].firstWord, 0);
  EXPECT_EQ(s[0].lastWord, 4);
}

TEST(ReadAloudSentences, SplitsAtPunctuation) {
  Builder b;
  auto& w = b.add("Hi.").add("there", true).add("you?", true).add("ok", true).done();
  const auto s = split(w);
  ASSERT_EQ(s.size(), 3u);
  EXPECT_EQ(s[0].lastWord, 0);
  EXPECT_EQ(s[1].lastWord, 2);
  EXPECT_EQ(s[2].lastWord, 3);
}

TEST(ReadAloudSentences, LatinSpaceDoesNotSplit) {
  Builder b;
  auto& w = b.add("read").add("this", true).add("book", true).done();
  EXPECT_EQ(split(w).size(), 1u);
}

TEST(ReadAloudSentences, NoSplitInsideThaiRunWithoutGap) {
  Builder b;
  auto& w = b.add("นอกนั้น").add("มี").add("น้ำ").add("ใส").done();
  EXPECT_EQ(split(w).size(), 1u);
}

TEST(ReadAloudSentences, SplitsAtParagraphStart) {
  Builder b;
  auto& w = b.add("หนึ่ง").add("สอง", false, 0, true).done();
  EXPECT_EQ(split(w).size(), 2u);
}

TEST(ReadAloudSentences, CapsLongSentenceAtWordBoundary) {
  Builder b;
  for (int i = 0; i < 40; i++) b.add("กขคงจฉชซฌญ");  // 10 Thai letters, no gaps
  auto& w = b.done();
  const auto s = split(w, 150);
  ASSERT_GT(s.size(), 1u);
  size_t covered = 0;
  for (const auto& x : s) {
    const int words = x.lastWord - x.firstWord + 1;
    EXPECT_LE(words * 10, 150);
    covered += words;
  }
  EXPECT_EQ(covered, 40u);
}

TEST(ReadAloudSentences, OverlongSingleWordIsItsOwnSentence) {
  Builder b;
  auto& w = b.add("ก").add(std::string(200 * 3, 'a')).add("ข").done();
  const auto s = split(w, 150);
  ASSERT_EQ(s.size(), 3u);
  EXPECT_EQ(s[1].firstWord, 1);
  EXPECT_EQ(s[1].lastWord, 1);
}

TEST(ReadAloudSentences, SentenceSpansPages) {
  Builder b;
  auto& w = b.add("ฉัน", false, 3).add("ไป", false, 3).add("ตลาด", false, 4).done();
  const auto s = split(w);
  ASSERT_EQ(s.size(), 1u);
  EXPECT_EQ(s[0].lastWord, 2);
}

TEST(ReadAloudSentences, SkipsPagesWithoutText) {
  std::vector<RaWord> none;
  EXPECT_TRUE(split(none).empty());
}

TEST(ReadAloudSentences, StartsFromGivenWord) {
  Builder b;
  auto& w = b.add("ก").add("ข.", true).add("ค", true).done();
  std::vector<RaSentence> out;
  splitSentences(w.data(), w.size(), 1, kRaMaxSentenceLetters, out);
  ASSERT_EQ(out.size(), 2u);
  EXPECT_EQ(out[0].firstWord, 1);
}

TEST(ReadAloudSentences, SentenceTextKeepsSourceSpaces) {
  Builder b;
  auto& w = b.add("ปี").add("2567", true).add("ดี").done();
  EXPECT_EQ(sentenceText(w.data(), RaSentence{0, 2}), "ปี 2567ดี");
}

}  // namespace
