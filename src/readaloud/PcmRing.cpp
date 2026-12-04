#include "PcmRing.h"

#include <algorithm>
#include <cstring>

size_t PcmRing::freeSamples() const {
  const size_t t = tail.load(std::memory_order_acquire), d = dropTo.load(std::memory_order_relaxed);
  return cap - (wHead - (d > t ? d : t));
}

void PcmRing::release() {
  held = false;
  head.store(wHead, std::memory_order_release);
}

size_t PcmRing::write(const int16_t* s, const size_t n) {
  const size_t h = wHead;
  const size_t take = std::min(n, freeSamples());
  for (size_t done = 0; done < take;) {
    const size_t at = (h + done) % cap;
    const size_t run = std::min(take - done, cap - at);
    std::memcpy(buf + at, s + done, run * sizeof(int16_t));
    done += run;
  }
  wHead = h + take;
  if (!held) head.store(wHead, std::memory_order_release);
  return take;
}

void PcmRing::markSentence(const uint16_t sentence) {
  const size_t m = marksWritten.load(std::memory_order_relaxed);
  // A full mark table drops the mark: the highlight then skips that sentence, nothing worse.
  const size_t r = marksRead.load(std::memory_order_acquire), dropped = droppedMarks.load(std::memory_order_relaxed);
  if (m - (r > dropped ? r : dropped) >= kMaxMarks) return;
  marks[m % kMaxMarks] = {wHead, sentence};
  marksWritten.store(m + 1, std::memory_order_release);
}

size_t PcmRing::readForPlayback(int16_t* dst, const size_t n) {
  size_t t = tail.load(std::memory_order_relaxed);
  const size_t d = dropTo.load(std::memory_order_acquire);
  if (d > t) {
    t = d;
    marksRead.store(droppedMarks.load(std::memory_order_acquire), std::memory_order_relaxed);
  }
  size_t limit = head.load(std::memory_order_acquire);
  const size_t written = marksWritten.load(std::memory_order_acquire);
  size_t r = marksRead.load(std::memory_order_relaxed);
  int32_t gateAt = -1;
  if (gated.load(std::memory_order_acquire)) {
    // Stop at the first sentence start ahead that has not been opened.
    const int32_t open = opened.load(std::memory_order_acquire);
    for (size_t m = r; m < written; m++) {
      const Mark& next = marks[m % kMaxMarks];
      if (next.sentence == open) continue;
      if (next.pos < limit) {
        limit = std::max(next.pos, t);
        gateAt = next.sentence;
      }
      break;
    }
  }
  const size_t take = std::min(n, limit - t);
  // Reaching the gate this read means playback now waits there.
  waiting.store(gateAt >= 0 && t + take == limit ? gateAt : -1, std::memory_order_release);
  for (size_t done = 0; done < take;) {
    const size_t at = (t + done) % cap;
    const size_t run = std::min(take - done, cap - at);
    std::memcpy(dst + done, buf + at, run * sizeof(int16_t));
    done += run;
  }
  std::memset(dst + take, 0, (n - take) * sizeof(int16_t));
  tail.store(t + take, std::memory_order_release);
  while (r < written && marks[r % kMaxMarks].pos < t + take) {
    audible.store(marks[r % kMaxMarks].sentence, std::memory_order_release);
    r++;
  }
  marksRead.store(r, std::memory_order_release);
  return n;
}

void PcmRing::clear() {
  droppedMarks.store(marksWritten.load(std::memory_order_relaxed), std::memory_order_relaxed);
  audible.store(-1, std::memory_order_relaxed);
  waiting.store(-1, std::memory_order_relaxed);
  held = false;
  head.store(wHead, std::memory_order_relaxed);
  dropTo.store(wHead, std::memory_order_release);
}
