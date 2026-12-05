#include "VoiceFile.h"

#if CROSSPOINT_READ_ALOUD
extern "C" {
#include "vtts_text.h"
}

VoicePaths voicePaths(const ReadAloudVoice v) {
  if (v == ReadAloudVoice::English) return {"/voice/vtts-en-nuen-m-v0.11.q8.vtts", "/voice/lex_en.bin"};
  return {"/voice/somjeed.vtts", "/voice/th_en.bin"};
}

bool isEnglishLanguage(const std::string& tag) {
  size_t b = tag.find_first_not_of(' ');
  if (b == std::string::npos) return false;
  const size_t e = tag.find_last_not_of(' ') + 1;
  std::string t = tag.substr(b, e - b);
  for (char& c : t) c = static_cast<char>(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
  if (t == "en" || t == "eng") return true;
  return t.size() > 2 && t[0] == 'e' && t[1] == 'n' && (t[2] == '-' || t[2] == '_');
}

ReadAloudVoice resolveVoice(const VoiceChoice c, const std::string& bookLanguage) {
  if (c == VoiceChoice::Thai) return ReadAloudVoice::Thai;
  if (c == VoiceChoice::English) return ReadAloudVoice::English;
  return isEnglishLanguage(bookLanguage) ? ReadAloudVoice::English : ReadAloudVoice::Thai;
}

VoiceChoice voiceChoiceFromByte(const int b) {
  if (b == 1) return VoiceChoice::Thai;
  if (b == 2) return VoiceChoice::English;
  return VoiceChoice::Auto;
}

VoiceError checkVoiceModel(const vtts_model& m, const ReadAloudVoice v) {
  if (v == ReadAloudVoice::Thai) {
    if (m.token_set != VTTS_TOKSET_TH_EN) return VoiceError::WrongTokenSet;
  } else {
    vtts_lang lang;
    if (vtts_text_model_lang(m.token_set, m.text_mode, &lang) != 0 || lang != VTTS_LANG_EN) {
      return VoiceError::WrongTokenSet;
    }
  }
  if (m.sample_rate <= 0) return VoiceError::BadModel;
  return VoiceError::None;
}

VoiceError validateVoiceBlob(const uint8_t* blob, const size_t n, const ReadAloudVoice v, vtts_model* out) {
  if (!blob || n == 0 || vtts_init(out, blob, n) != VTTS_OK) return VoiceError::BadModel;
  return checkVoiceModel(*out, v);
}
#endif
