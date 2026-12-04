#pragma once

#if CROSSPOINT_READ_ALOUD
#include <cstddef>
#include <cstdint>

extern "C" {
#include "vtts.h"
}

enum class VoiceError { None, Missing, ReadFailed, BadModel, WrongTokenSet, NoMemory };

// The voice must be a Thai (th-en) vtts model with a sample rate.
VoiceError checkVoiceModel(const vtts_model& m);

// Parses blob into *out (which keeps pointers into blob) and checks it.
VoiceError validateVoiceBlob(const uint8_t* blob, size_t n, vtts_model* out);
#endif
