#include "Resampler.h"

#include <cmath>

namespace {
int16_t toPcm(const float v) {
  const float s = v * 32767.0f;
  return static_cast<int16_t>(s > 32767.0f ? 32767 : s < -32768.0f ? -32768 : s);
}

void put32(uint8_t* p, const uint32_t v) {
  for (int i = 0; i < 4; i++) p[i] = static_cast<uint8_t>(v >> (8 * i));
}
}  // namespace

size_t Resampler::process(const float* in, const size_t n, int16_t* out, const size_t cap) {
  if (n == 0) return 0;
  size_t w = 0;
  while (w < cap) {
    const long i = static_cast<long>(std::floor(t));
    if (i + 1 >= static_cast<long>(n)) break;
    const float a = i < 0 ? last : in[i];
    const float b = in[i + 1];
    out[w++] = toPcm((a + (b - a) * static_cast<float>(t - i)) * gain);
    t += step;
  }
  t -= static_cast<double>(n);
  last = in[n - 1];
  return w;
}

void makeStreamWavHeader(uint8_t (&h)[44]) {
  static const uint8_t base[44] = {'R', 'I', 'F', 'F', 0,  0, 0,   0,   'W', 'A', 'V', 'E', 'f', 'm', 't',
                                   ' ', 16,  0,   0,   0,  1, 0,   1,   0,   0,   0,   0,   0,   0,   0,
                                   0,   0,   2,   0,   16, 0, 'd', 'a', 't', 'a', 0,   0,   0,   0};
  for (int i = 0; i < 44; i++) h[i] = base[i];
  constexpr uint32_t kData = 0x7FFFFFF0u;  // endless: the stream ends by stop()
  put32(h + 4, 36 + kData);
  put32(h + 24, 16000);
  put32(h + 28, 32000);
  put32(h + 40, kData);
}
