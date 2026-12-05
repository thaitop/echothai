#pragma once

#if CROSSPOINT_READ_ALOUD
#include <cstddef>
#include <cstdint>
#include <string>

extern "C" {
#include "vtts.h"
}

enum class VoiceError { None, Missing, ReadFailed, BadModel, WrongTokenSet, NoMemory, LexMissing };

// The two read-aloud voices; one is loaded at a time.
enum class ReadAloudVoice : uint8_t { Thai, English };

// The voice a book asks for. Stored as one byte in the book's cache folder.
enum class VoiceChoice : uint8_t { Auto = 0, Thai = 1, English = 2 };

// SD files of a voice. Thai: table is the optional TH-EN table. English: table is the
// required English lexicon.
struct VoicePaths {
  const char* model;
  const char* table;
};
VoicePaths voicePaths(ReadAloudVoice v);

// A dc:language tag for English: "en", "eng", "en-..." or "en_...", any case.
bool isEnglishLanguage(const std::string& tag);
ReadAloudVoice resolveVoice(VoiceChoice c, const std::string& bookLanguage);
// 0, 1, 2 as stored; anything else (-1 = no file) is Auto.
VoiceChoice voiceChoiceFromByte(int b);

// Thai needs a th-en model; English a model that starts in the "en" text mode.
VoiceError checkVoiceModel(const vtts_model& m, ReadAloudVoice v);

// Parses blob into *out (which keeps pointers into blob) and checks it.
VoiceError validateVoiceBlob(const uint8_t* blob, size_t n, ReadAloudVoice v, vtts_model* out);
#endif
