#include "PeakLimiter.h"

#include <cmath>

namespace {
constexpr float kLookaheadSec = 0.002f;
constexpr float kReleaseSec = 0.06f;
}  // namespace

PeakLimiter::PeakLimiter(const int sampleRate, const float t)
    : threshold(t),
      lookahead(static_cast<long>(sampleRate * kLookaheadSec)),
      releaseCoef(std::exp(-1.0f / (kReleaseSec * static_cast<float>(sampleRate)))) {}

void PeakLimiter::process(const float* chunk, const long chunkLen, const long off, const long count, float* out) {
  for (long i = 0; i < count; i++) {
    const long at = off + i;
    // Loudest sample in [at, at + lookahead]: 45 samples at 22 kHz.
    float peak = 0.0f;
    const long end = at + lookahead < chunkLen ? at + lookahead + 1 : chunkLen;
    for (long j = at; j < end; j++) peak = std::fmax(peak, std::fabs(chunk[j]));
    const float target = peak > threshold ? threshold / peak : 1.0f;
    env = target < env ? target : releaseCoef * env + (1.0f - releaseCoef) * target;
    out[i] = chunk[at] * env;
  }
}
