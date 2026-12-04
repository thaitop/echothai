#pragma once

#if CROSSPOINT_READ_ALOUD
#include <AudioManager.h>
#include <HalMemory.h>

#include <atomic>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <string>

#include "PcmRing.h"
#include "Resampler.h"
#include "VoiceFile.h"

extern "C" {
#include "vtts_text.h"
}

// Speaks queued sentences with the vtts voice on the SD card. The model stays in PSRAM
// until unload(). A worker task on core 1 (the core with the int8 SIMD unit) turns text into
// 16 kHz PCM ahead of playback and is the only user of the speaker. Every public method is
// for the UI task; none blocks for long except load().
class ReadAloudEngine {
 public:
  static constexpr const char* kVoicePath = "/voice/somjeed.vtts";
  // Sentences waiting for synthesis; the session keeps this many ahead.
  static constexpr size_t kMaxQueued = 4;

  ~ReadAloudEngine() { unload(); }

  // Reads and checks the voice, allocates buffers and starts the worker (~2-3 s).
  VoiceError load();
  void unload();
  bool loaded() const { return worker != nullptr; }

  // Queues a sentence; false when kMaxQueued are already waiting. `sentence` comes back
  // from audibleSentence() once its first sample plays.
  bool enqueue(uint16_t sentence, const std::string& text);
  size_t queued() const;
  // Drops queued text and audio (skip, previous, jump). The model stays loaded.
  void restart();
  void pause() { wantPaused.store(true); }
  void resume() { wantPaused.store(false); }
  bool paused() const { return wantPaused.load(); }
  int32_t audibleSentence() const { return ring ? ring->audibleSentence() : -1; }
  // Nothing queued, nothing being synthesized and nothing left to play.
  bool idle() const;
  void setVolume(uint8_t percent) { volume.store(percent); }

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
  bool cancelled() const { return quit.load() || generation.load() != seenGeneration; }
  static int onIds(const int32_t* ids, int n, void* self);
  static int onPcm(const float* pcm, long n, void* self);
  void writeSilence(uint32_t ms);

  HalMemory::PsramBuffer blob, arenaBuf, ringBuf, wsBuf, modelBuf;
  size_t arenaBytes = 0;
  vtts_model* model = nullptr;  // in modelBuf: the tensor table is ~9 KB
  vtts_text_opts textOpts{};
  std::unique_ptr<PcmRing> ring;
  std::unique_ptr<Resampler> resampler;
  freeink::AudioManager audio;
  int16_t pcmOut[128];  // resampled block, kept off the worker stack

  void* worker = nullptr;  // TaskHandle_t
  std::atomic<bool> quit{false}, workerDone{false}, wantPaused{false}, busy{false};
  std::atomic<uint32_t> generation{0};
  uint32_t seenGeneration = 0;
  std::atomic<uint8_t> volume{85};
  uint8_t appliedVolume = 255;
  bool playing = false;
  size_t wavPos = 0;  // audio task only: bytes of the endless WAV served so far
  bool firstChunk = false;
  uint16_t currentSentence = 0;

  mutable std::mutex queueLock;
  std::deque<Item> items;
};
#endif
