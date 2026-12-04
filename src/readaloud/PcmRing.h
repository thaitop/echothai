#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>

// 16 kHz playback queue between the synthesis worker (the only writer) and the audio task
// (the only reader), with markers saying where each sentence starts so the reader can tell
// which sentence is being heard. The buffer is the caller's (PSRAM).
class PcmRing {
 public:
  PcmRing(int16_t* buf, size_t samples) : buf(buf), cap(samples) {}

  // Writer side. Returns the samples taken (fewer than n when full).
  size_t write(const int16_t* s, size_t n);
  // The next written sample starts this sentence.
  void markSentence(uint16_t sentence);
  size_t freeSamples() const;
  // Writer side: keeps what is written from the reader until release(), so a sentence
  // starting from an empty queue can build a cushion before the first sample plays.
  void hold() { held = true; }
  void release();
  size_t heldSamples() const { return wHead - head.load(std::memory_order_relaxed); }

  // Reader side. Always fills n samples; silence where nothing was queued.
  size_t readForPlayback(int16_t* dst, size_t n);

  size_t available() const {
    const size_t h = head.load(std::memory_order_acquire);
    const size_t t = tail.load(std::memory_order_acquire), d = dropTo.load(std::memory_order_acquire);
    return h - (d > t ? d : t);
  }
  // The last sentence whose first sample was played, or -1.
  int32_t audibleSentence() const { return audible.load(std::memory_order_acquire); }
  // Writer side: drops what is queued and its markers; the reader skips it on its next read.
  void clear();

 private:
  static constexpr size_t kMaxMarks = 16;
  struct Mark {
    size_t pos;
    uint16_t sentence;
  };
  int16_t* buf;
  size_t cap;
  std::atomic<size_t> head{0}, tail{0};  // samples published / read since the start
  size_t wHead = 0;                      // writer only: samples written, published or held
  bool held = false;                     // writer only
  std::atomic<size_t> dropTo{0};         // the reader skips to here (set by clear())
  Mark marks[kMaxMarks] = {};
  std::atomic<size_t> marksWritten{0};
  std::atomic<size_t> marksRead{0};          // written by the reader only
  std::atomic<size_t> droppedMarks{0};        // markers before this were dropped by clear()
  std::atomic<int32_t> audible{-1};
};

// 4 s at 16 kHz: 128 KB of PSRAM, room for the next sentence while one plays.
constexpr size_t kRaRingSamples = 16000 * 4;
