#include "PcmRing.h"

#include <algorithm>
#include <cstring>

size_t PcmRing::write(const int16_t* s, const size_t n) {
  const size_t h = head.load(std::memory_order_relaxed);
  const size_t take = std::min(n, cap - (h - tail.load(std::memory_order_acquire)));
  for (size_t done = 0; done < take;) {
    const size_t at = (h + done) % cap;
    const size_t run = std::min(take - done, cap - at);
    std::memcpy(buf + at, s + done, run * sizeof(int16_t));
    done += run;
  }
  head.store(h + take, std::memory_order_release);
  return take;
}

void PcmRing::markSentence(const uint16_t sentence) {
  const size_t m = marksWritten.load(std::memory_order_relaxed);
  // A full mark table drops the mark: the highlight then skips that sentence, nothing worse.
  if (m - marksRead >= kMaxMarks) return;
  marks[m % kMaxMarks] = {head.load(std::memory_order_relaxed), sentence};
  marksWritten.store(m + 1, std::memory_order_release);
}

size_t PcmRing::readForPlayback(int16_t* dst, const size_t n) {
  const size_t t = tail.load(std::memory_order_relaxed);
  const size_t take = std::min(n, head.load(std::memory_order_acquire) - t);
  for (size_t done = 0; done < take;) {
    const size_t at = (t + done) % cap;
    const size_t run = std::min(take - done, cap - at);
    std::memcpy(dst + done, buf + at, run * sizeof(int16_t));
    done += run;
  }
  std::memset(dst + take, 0, (n - take) * sizeof(int16_t));
  tail.store(t + take, std::memory_order_release);
  const size_t written = marksWritten.load(std::memory_order_acquire);
  while (marksRead < written && marks[marksRead % kMaxMarks].pos < t + take) {
    audible.store(marks[marksRead % kMaxMarks].sentence, std::memory_order_release);
    marksRead++;
  }
  return n;
}

void PcmRing::clear() {
  tail.store(head.load());
  marksRead = marksWritten.load();
  audible.store(-1);
}
