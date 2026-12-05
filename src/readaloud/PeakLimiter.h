#pragma once

// Look-ahead peak limiter: turns the level down just before a sample above the threshold
// so that sample lands on it, then recovers. Gain is applied after it, by the Resampler.
class PeakLimiter {
 public:
  PeakLimiter(int sampleRate, float threshold);
  // Writes chunk[off .. off+count) limited to out[0 .. count). Looks ahead up to
  // chunkLen, so blocks of one chunk give the same result as one call. It cannot see
  // into the next chunk: a peak there still lands on the threshold, without lead time.
  void process(const float* chunk, long chunkLen, long off, long count, float* out);
  // Back to full level (audio dropped).
  void reset() { env = 1.0f; }

 private:
  float threshold;
  long lookahead;     // samples
  float releaseCoef;  // per sample, toward full level
  float env = 1.0f;   // current gain reduction, 0..1
};
