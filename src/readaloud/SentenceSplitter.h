#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// One laid-out word of the book, as read aloud: its text, where it came from in the
// chapter's visible text (UINT32_MAX when unknown), and its box on its page.
struct RaWord {
  const char* text;
  uint32_t srcStart, srcEnd;
  uint16_t page;
  int16_t x, y, w, h;
  bool paragraphStart;
};

// Words [firstWord, lastWord] of the list, inclusive.
struct RaSentence {
  uint16_t firstWord, lastWord;
};

// Keeps the first audio of a sentence quick when Thai text runs on without spaces.
constexpr uint16_t kRaMaxSentenceLetters = 150;
// A space between Thai words ends a sentence only after this many letters: Thai uses
// spaces between phrases too, and very short sentences stutter and repaint too often.
constexpr uint16_t kRaMinThaiSpaceLetters = 60;

// Appends the sentences of words[from, n) to out. A sentence ends after a word ending in
// . ? ! … or ฯ, before a new paragraph, before a Thai word that follows a source space once
// kRaMinThaiSpaceLetters are reached, or
// before the word that would take it past maxLetters (a single longer word stays whole).
void splitSentences(const RaWord* words, size_t n, size_t from, uint16_t maxLetters, std::vector<RaSentence>& out);

// The sentence's words joined, with a space wherever the source had one.
std::string sentenceText(const RaWord* words, const RaSentence& s);
