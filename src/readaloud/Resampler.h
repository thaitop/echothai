#pragma once

#include <cstddef>
#include <cstdint>

// Linear-interpolation resampler from the voice's rate to the speaker's, float in, int16 out.
class Resampler {
 public:
  Resampler(int inRate, int outRate) : step(static_cast<double>(inRate) / outRate) {}
  // Returns the samples written to out (at most cap); keeps its position across calls.
  size_t process(const float* in, size_t n, int16_t* out, size_t cap);
  // Scales the voice before conversion; samples past full scale are clipped.
  void setGain(float g) { gain = g; }
  void reset() {
    t = 0;
    last = 0;
  }

 private:
  double step;
  double t = 0;     // next output position, in input samples from in[0]
  float last = 0;   // in[-1]
  float gain = 1.0f;
};

// Header of an endless 16 kHz mono 16-bit WAV stream.
void makeStreamWavHeader(uint8_t (&h)[44]);
