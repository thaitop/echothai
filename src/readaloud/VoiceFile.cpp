#include "VoiceFile.h"

#if CROSSPOINT_READ_ALOUD
VoiceError checkVoiceModel(const vtts_model& m) {
  if (m.token_set != VTTS_TOKSET_TH_EN) return VoiceError::WrongTokenSet;
  if (m.sample_rate <= 0) return VoiceError::BadModel;
  return VoiceError::None;
}

VoiceError validateVoiceBlob(const uint8_t* blob, const size_t n, vtts_model* out) {
  if (!blob || n == 0 || vtts_init(out, blob, n) != VTTS_OK) return VoiceError::BadModel;
  return checkVoiceModel(*out);
}
#endif
