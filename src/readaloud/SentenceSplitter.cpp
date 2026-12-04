#include "SentenceSplitter.h"

#include <cstring>

namespace {

size_t codepoints(const char* s) {
  size_t n = 0;
  for (; *s; ++s) n += (static_cast<unsigned char>(*s) & 0xC0) != 0x80;
  return n;
}

bool endsWith(const char* s, const char* tail) {
  const size_t a = std::strlen(s), b = std::strlen(tail);
  return a >= b && std::memcmp(s + a - b, tail, b) == 0;
}

bool endsSentence(const char* s) {
  return endsWith(s, ".") || endsWith(s, "?") || endsWith(s, "!") || endsWith(s, "…") || endsWith(s, "ฯ");
}

// Thai block U+0E00..U+0E7F is E0 B8 80 .. E0 B9 BF in UTF-8.
bool startsThai(const char* s) {
  const auto* u = reinterpret_cast<const unsigned char*>(s);
  return u[0] == 0xE0 && (u[1] == 0xB8 || u[1] == 0xB9);
}

bool sourceGap(const RaWord& prev, const RaWord& next) {
  return prev.srcEnd != UINT32_MAX && next.srcStart != UINT32_MAX && next.srcStart > prev.srcEnd;
}

}  // namespace

void splitSentences(const RaWord* words, const size_t n, const size_t from, const uint16_t maxLetters,
                    std::vector<RaSentence>& out) {
  size_t start = from, letters = 0;
  for (size_t i = from; i < n; ++i) {
    const size_t len = codepoints(words[i].text);
    if (i > start) {
      const RaWord& prev = words[i - 1];
      const bool brk = endsSentence(prev.text) || words[i].paragraphStart ||
                       (letters >= kRaMinThaiSpaceLetters && sourceGap(prev, words[i]) && startsThai(words[i].text)) ||
                       letters + len > maxLetters;
      if (brk) {
        out.push_back({static_cast<uint16_t>(start), static_cast<uint16_t>(i - 1)});
        start = i;
        letters = 0;
      }
    }
    letters += len;
  }
  if (start < n) out.push_back({static_cast<uint16_t>(start), static_cast<uint16_t>(n - 1)});
}

std::string sentenceText(const RaWord* words, const RaSentence& s) {
  std::string text;
  for (size_t i = s.firstWord; i <= s.lastWord; ++i) {
    if (i > s.firstWord && sourceGap(words[i - 1], words[i])) text += ' ';
    text += words[i].text;
  }
  return text;
}
