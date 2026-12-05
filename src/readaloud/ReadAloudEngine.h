#pragma once

#if CROSSPOINT_READ_ALOUD
#include <AudioManager.h>
#include <HalMemory.h>
#include <HalPowerManager.h>

#include <atomic>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <optional>
#include <string>

#include "PcmRing.h"
#include "PeakLimiter.h"
#include "Resampler.h"
#include "VoiceFile.h"

extern "C" {
#include "vtts_text.h"
}

// Speaks queued sentences with the vtts voice on the SD card. The model stays in PSRAM
// until unload(). A worker task on core 1 (the core with the int8 SIMD unit) turns text into
// 16 kHz PCM ahead of playback and is the only user of the speaker. Every public method is
// for the loop task; none blocks for long except load() and unload(). While loaded, the
// task that called load() runs above the worker, so keys stay responsive.
class ReadAloudEngine {
 public:
  // Thai: the optional TH-EN table reads English words as Thai; without it they are skipped.
  static constexpr size_t kMaxEnglishBytes = 1024 * 1024;  // the table is ~177 KB
  // English: the required lexicon (lex_en.bin is 1.86 MB).
  static constexpr size_t kMaxLexBytes = 4 * 1024 * 1024;
  // Sentences waiting for synthesis; the session keeps this many ahead.
  static constexpr size_t kMaxQueued = 4;

  ~ReadAloudEngine() { unload(); }

  // Reads and checks the voice and its table, allocates buffers and starts the worker
  // (~0.6 s; the first play also brings the speaker up, ~1.3 s more).
  VoiceError load(ReadAloudVoice v);
  void unload();
  bool loaded() const { return worker != nullptr; }
  ReadAloudVoice voice() const { return loadedVoice; }

  // Queues a sentence; false when kMaxQueued are already waiting. Playback stops before
  // each sentence: waitingSentence() names it until openSentence() lets it play.
  bool enqueue(uint16_t sentence, const std::string& text);
  size_t queued() const;
  // Drops queued text and audio (skip, previous, jump). The model stays loaded.
  void restart();
  void pause() { wantPaused.store(true); }
  void resume() { wantPaused.store(false); }
  bool paused() const { return wantPaused.load(); }
  int32_t waitingSentence() const { return ring ? ring->waitingSentence() : -1; }
  void openSentence(uint16_t sentence) {
    if (ring) ring->open(sentence);
  }
  // Nothing queued, nothing being synthesized and nothing left to play.
  bool idle() const;
  void setVolume(uint8_t percent) { volume.store(percent); }
  // vtts length_scale for the next sentences; > 1 is slower.
  void setLengthScale(float s) { lengthScale.store(s); }
  // Stops synthesis (not playback) for up to `ms`, or until called with 0, while at least
  // 1.5 s of audio is queued: a page repaint needs core 1, and the ring carries the voice.
  void holdSynthesis(uint32_t ms);

 private:
  struct Item {
    uint16_t sentence;
    std::string text;
  };

  static void workerEntry(void* self);
  void workerLoop();
  void applyControls();
  void speak(const Item& item);
  bool waitForRoom(size_t samples);
  bool held() const;
  bool cancelled() const { return quit.load() || generation.load() != seenGeneration; }
  static int onIds(const int32_t* ids, int n, void* self);
  static int onPcm(const float* pcm, long n, void* self);
  void writeSilence(uint32_t ms);
  void loadThaiTable(const char* path);
  VoiceError loadLexicon(const char* path);

  HalMemory::PsramBuffer blob, arenaBuf, ringBuf, wsBuf, modelBuf, thEnBuf, lexBuf, lexStructBuf;
  vtts_th_en thEn{};  // points into thEnBuf
  ReadAloudVoice loadedVoice = ReadAloudVoice::Thai;
  size_t arenaBytes = 0;
  vtts_model* model = nullptr;  // in modelBuf: the tensor table is ~9 KB
  vtts_text_opts textOpts{};
  std::unique_ptr<PcmRing> ring;
  std::unique_ptr<Resampler> resampler;
  freeink::AudioManager audio;
  // 64 input samples give at most 128 output samples for model rates of 8 kHz and up.
  static constexpr long kPcmBlock = 64;
  static constexpr size_t kPcmOutBlock = 128;
  int16_t pcmOut[kPcmOutBlock];        // resampled block, kept off the worker stack
  std::optional<PeakLimiter> limiter;  // English only: its peaks are far above its level
  float limited[kPcmBlock];            // one limited input block, kept off the worker stack

  void* worker = nullptr;    // TaskHandle_t
  void* loopTask = nullptr;  // the task that loaded the voice, raised above the worker
  unsigned loopPriority = 1;
  std::atomic<bool> quit{false}, workerDone{false}, wantPaused{false}, busy{false};
  std::atomic<uint32_t> generation{0};
  uint32_t seenGeneration = 0;
  std::atomic<uint8_t> volume{85};
  std::atomic<float> lengthScale{1.0f};
  std::atomic<uint32_t> holdUntil{0};  // millis(); 0 = not held
  uint8_t appliedVolume = 255;
  bool playing = false;
  std::optional<HalPowerManager::Lock> fullSpeed;  // worker only: held while not paused
  size_t wavPos = 0;                               // audio task only: bytes of the endless WAV served so far
  bool firstChunk = false;
  uint16_t currentSentence = 0;

  mutable std::mutex queueLock;
  std::deque<Item> items;
};
#endif
