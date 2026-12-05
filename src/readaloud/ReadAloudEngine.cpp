#include "ReadAloudEngine.h"

#if CROSSPOINT_READ_ALOUD
#include <HalPowerManager.h>
#include <HalStorage.h>
#include <Logging.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <new>

namespace {
// Streaming chunk: 128 frames keeps synthesis ahead of playback on core 1 (RTF ~0.9
// measured with the speaker playing).
constexpr int kChunkFrames = 128;
constexpr uint32_t kSentenceGapMs = 250;
// From silence, this much audio is queued before playback starts (measured on the Plus:
// with 12-frame first steps, 250 ms removes every underrun; first audio ~0.65 s).
constexpr uint32_t kPrebufferMs = 250;
constexpr int kFirstFrames = 12;
// somjeed peaks near 0.28 of full scale; 3.5x is the loudest without audible clipping on the speaker.
constexpr float kThaiGain = 3.5f;
// nu-en is ~4x quieter than somjeed with high peaks, so gain alone clips. Its peaks are
// limited to kLimitCeiling after gain; 11.6x was set by ear on the Plus speaker.
constexpr float kEnglishGain = 11.6f;
constexpr float kLimitCeiling = 0.95f;
constexpr int kOutRate = 16000;
constexpr uint32_t kHoldMinLeadMs = 1500;
// 16 KB as in the speed spike; internal RAM, held only while a book's voice is loaded.
constexpr uint32_t kWorkerStack = 16384;
// Above the render task (priority 1, also on core 1): a page repaint takes ~1 s of core 1
// and, sharing it equally, starved synthesis into audible gaps. The worker sleeps whenever
// the ring is full, so the UI still runs. The loop task is raised above it (below).
constexpr UBaseType_t kWorkerPriority = 3;
// The loop task polls the keys and shares core 1 too. Below the worker it went 3 s without
// running while synthesis kept up (measured), so Power clicks were missed or read as holds.
// It sleeps at the end of every pass, so above the worker it costs synthesis little; the
// reader keeps that sleep while the voice is loaded (EpubReaderActivity::skipLoopDelay).
constexpr UBaseType_t kLoopPriority = kWorkerPriority + 1;
}  // namespace

VoiceError ReadAloudEngine::load(const ReadAloudVoice v) {
  if (loaded()) return VoiceError::None;  // ReadAloudSession::start unloads another voice first
  const uint32_t startMs = millis();
  const VoicePaths paths = voicePaths(v);
  HalFile f;
  if (!Storage.openFileForRead("RA", paths.model, f)) return VoiceError::Missing;
  const size_t size = f.size();
  // Free PSRAM can be split after a voice change; the model needs one block.
  LOG_INF("RA", "PSRAM largest block %u B before loading",
          static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM)));
  blob = HalMemory::allocatePsram(size, 16);
  modelBuf = HalMemory::allocatePsram(sizeof(vtts_model), 16);
  wsBuf = HalMemory::allocatePsram(sizeof(vtts_text_ws), 16);
  ringBuf = HalMemory::allocatePsram(kRaRingSamples * sizeof(int16_t), 16);
  if (!blob || !modelBuf || !wsBuf || !ringBuf) {
    f.close();
    unload();
    return VoiceError::NoMemory;
  }
  const bool readOk = f.read(blob.get(), size) == static_cast<int>(size);
  f.close();
  if (!readOk) {
    unload();
    return VoiceError::ReadFailed;
  }
  model = new (modelBuf.get()) vtts_model{};
  const VoiceError err = validateVoiceBlob(blob.get(), size, v, model);
  if (err != VoiceError::None) {
    unload();
    return err;
  }
  arenaBytes = vtts_stream_arena_bytes(model, VTTS_TEXT_MAX_IDS, kChunkFrames);
  arenaBuf = HalMemory::allocatePsram(arenaBytes, 16);
  vtts_lang lang;
  if (!arenaBuf || vtts_text_model_lang(model->token_set, model->text_mode, &lang) != 0) {
    unload();
    return arenaBuf ? VoiceError::BadModel : VoiceError::NoMemory;
  }
  textOpts = vtts_text_opts{};
  textOpts.lang = lang;
  if (v == ReadAloudVoice::English) {
    const VoiceError lexErr = loadLexicon(paths.table);
    if (lexErr != VoiceError::None) {
      unload();
      return lexErr;
    }
  } else {
    loadThaiTable(paths.table);
  }
  loadedVoice = v;
  ring.reset(new (std::nothrow) PcmRing(reinterpret_cast<int16_t*>(ringBuf.get()), kRaRingSamples));
  resampler.reset(new (std::nothrow) Resampler(model->sample_rate, kOutRate));
  if (resampler) resampler->setGain(v == ReadAloudVoice::English ? kEnglishGain : kThaiGain);
  if (v == ReadAloudVoice::English) limiter.emplace(model->sample_rate, kLimitCeiling / kEnglishGain);
  if (ring) ring->setGated(true);
  if (!ring || !resampler) {
    unload();
    return VoiceError::NoMemory;
  }
  quit.store(false);
  workerDone.store(false);
  TaskHandle_t handle = nullptr;
  if (xTaskCreatePinnedToCore(workerEntry, "readaloud", kWorkerStack, this, kWorkerPriority, &handle, 1) != pdPASS) {
    unload();
    return VoiceError::NoMemory;
  }
  worker = handle;
  loopTask = xTaskGetCurrentTaskHandle();
  loopPriority = uxTaskPriorityGet(nullptr);
  vTaskPrioritySet(nullptr, kLoopPriority);
  LOG_INF("RA", "voice loaded in %u ms: %u B model, %u B arena, %u B PSRAM free",
          static_cast<unsigned>(millis() - startMs), static_cast<unsigned>(size), static_cast<unsigned>(arenaBytes),
          static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)));
  return VoiceError::None;
}

// ~177 KB of PSRAM while the voice is loaded. A missing or damaged table only turns English off.
void ReadAloudEngine::loadThaiTable(const char* path) {
  HalFile f;
  if (!Storage.openFileForRead("RA", path, f)) return;
  const size_t size = f.size();
  // A wrong file at this path must not take megabytes of PSRAM and load time.
  if (size <= kMaxEnglishBytes) thEnBuf = HalMemory::allocatePsram(size, 16);
  const bool ok = thEnBuf && f.read(thEnBuf.get(), size) == static_cast<int>(size) &&
                  vtts_th_en_init(&thEn, thEnBuf.get(), size) == 0;
  f.close();
  if (!ok) {
    thEnBuf.reset();
    LOG_ERR("RA", "English table not loaded: %s, %u B", path, static_cast<unsigned>(size));
    return;
  }
  textOpts.th_en = &thEn;
}

// 1.86 MB of PSRAM while the English voice is loaded. Without it English words are not
// pronounced, so the voice does not start.
VoiceError ReadAloudEngine::loadLexicon(const char* path) {
  HalFile f;
  if (!Storage.openFileForRead("RA", path, f)) return VoiceError::LexMissing;
  const size_t size = f.size();
  if (size > kMaxLexBytes) {
    LOG_ERR("RA", "English lexicon too large: %s, %u B", path, static_cast<unsigned>(size));
    return VoiceError::BadModel;
  }
  // The lexicon struct (~1 KB) goes to PSRAM too: internal RAM is short while a voice is loaded.
  lexBuf = HalMemory::allocatePsram(size, 16);
  lexStructBuf = HalMemory::allocatePsram(sizeof(vtts_lex), 16);
  if (!lexBuf || !lexStructBuf) {
    LOG_ERR("RA", "no PSRAM for the English lexicon: %u B", static_cast<unsigned>(size));
    return VoiceError::NoMemory;
  }
  auto* lex = new (lexStructBuf.get()) vtts_lex{};
  if (f.read(lexBuf.get(), size) != static_cast<int>(size) ||
      vtts_lex_init(lex, static_cast<const uint8_t*>(lexBuf.get()), size) != 0) {
    LOG_ERR("RA", "English lexicon not loaded: %s, %u B", path, static_cast<unsigned>(size));
    return VoiceError::BadModel;
  }
  textOpts.lex = lex;
  return VoiceError::None;
}

void ReadAloudEngine::unload() {
  if (worker) {
    LOG_INF("RA", "worker stack never used: %u B",
            static_cast<unsigned>(uxTaskGetStackHighWaterMark(static_cast<TaskHandle_t>(worker))));
    quit.store(true);
    while (!workerDone.load()) vTaskDelay(pdMS_TO_TICKS(5));
    worker = nullptr;
    vTaskPrioritySet(static_cast<TaskHandle_t>(loopTask), loopPriority);
  }
  {
    std::lock_guard<std::mutex> lock(queueLock);
    items.clear();
  }
  ring.reset();
  resampler.reset();
  limiter.reset();
  model = nullptr;
  arenaBuf.reset();
  ringBuf.reset();
  wsBuf.reset();
  modelBuf.reset();
  blob.reset();
  textOpts.th_en = nullptr;
  thEnBuf.reset();
  textOpts.lex = nullptr;
  lexBuf.reset();
  lexStructBuf.reset();
}

bool ReadAloudEngine::enqueue(const uint16_t sentence, const std::string& text) {
  std::lock_guard<std::mutex> lock(queueLock);
  if (items.size() >= kMaxQueued) return false;
  items.push_back({sentence, text});
  return true;
}

size_t ReadAloudEngine::queued() const {
  std::lock_guard<std::mutex> lock(queueLock);
  return items.size();
}

void ReadAloudEngine::restart() {
  std::lock_guard<std::mutex> lock(queueLock);
  items.clear();
  generation.fetch_add(1);
}

void ReadAloudEngine::holdSynthesis(const uint32_t ms) { holdUntil.store(ms ? millis() + ms : 0); }

bool ReadAloudEngine::held() const {
  if (wantPaused.load()) return true;  // paused: the CPU and the next repaint get core 1
  const uint32_t until = holdUntil.load();
  if (until == 0 || static_cast<int32_t>(until - millis()) <= 0) return false;
  // Never hold the voice into a gap: with less than this queued, synthesis goes on and the
  // repaint waits instead (holding at sentence starts was audible).
  return ring->available() >= kHoldMinLeadMs * (kOutRate / 1000);
}

bool ReadAloudEngine::idle() const { return queued() == 0 && !busy.load() && (!ring || ring->available() == 0); }

void ReadAloudEngine::workerEntry(void* self) {
  static_cast<ReadAloudEngine*>(self)->workerLoop();
  vTaskDelete(nullptr);
}

void ReadAloudEngine::applyControls() {
  // Synthesis needs full speed; the CPU drops to 80 MHz when idle. Paused, it may drop.
  if (!wantPaused.load() && !fullSpeed) {
    fullSpeed.emplace();
  } else if (wantPaused.load() && fullSpeed) {
    fullSpeed.reset();
  }
  const uint8_t v = volume.load();
  if (v != appliedVolume) {
    audio.setVolume(v);
    appliedVolume = v;
  }
  if (wantPaused.load() && playing) {
    audio.stop();
    playing = false;
  } else if (!wantPaused.load() && !playing) {
    AudioManager::WavSource source;
    // The header, then the ring forever: the player stops only through stop().
    source.read = [this](uint8_t* dst, size_t len) -> int {
      size_t done = 0;
      if (wavPos < 44) {
        uint8_t h[44];
        makeStreamWavHeader(h);
        while (done < len && wavPos < 44) dst[done++] = h[wavPos++];
      }
      const size_t samples = (len - done) / 2;
      ring->readForPlayback(reinterpret_cast<int16_t*>(dst + done), samples);
      wavPos += samples * 2;
      return static_cast<int>(done + samples * 2);
    };
    source.seek = [this](size_t pos) {
      wavPos = pos;
      return true;
    };
    wavPos = 0;
    // The first play() also brings the speaker up (~1.3 s), here rather than on the UI task.
    playing = audio.play(source, false);
    if (!playing) LOG_ERR("RA", "speaker start failed");
  }
}

void ReadAloudEngine::workerLoop() {
  while (!quit.load()) {
    applyControls();
    Item item;
    bool have = false, dropAudio = false;
    {
      // restart() bumps the generation under this lock, so an item popped here always
      // belongs to the generation recorded with it.
      std::lock_guard<std::mutex> lock(queueLock);
      if (generation.load() != seenGeneration) {
        seenGeneration = generation.load();
        dropAudio = true;
      }
      if (!items.empty()) {
        item = std::move(items.front());
        items.pop_front();
        have = true;
        busy.store(true);
      }
    }
    if (dropAudio) {
      // Only this task writes the ring, so dropping its contents cannot race a write.
      ring->clear();
      resampler->reset();
      if (limiter) limiter->reset();
    }
    if (!have) {
      vTaskDelay(pdMS_TO_TICKS(10));
      continue;
    }
    speak(item);
    busy.store(false);
  }
  audio.stop();
  audio.powerDown();
  playing = false;
  fullSpeed.reset();
  workerDone.store(true);
}

void ReadAloudEngine::speak(const Item& item) {
  currentSentence = item.sentence;
  firstChunk = true;
  // From silence, build a cushion first: the stream's short first steps each take longer
  // than the audio before them, which the listener hears as stutters.
  if (ring->available() == 0) ring->hold();
  const int r =
      vtts_text_to_ids_ex(item.text.c_str(), reinterpret_cast<vtts_text_ws*>(wsBuf.get()), &textOpts, onIds, this);
  if (r < 0 && !cancelled()) LOG_ERR("RA", "text to ids failed %d", r);
  if (r > 0 && !cancelled()) writeSilence(kSentenceGapMs);
  ring->release();
}

int ReadAloudEngine::onIds(const int32_t* ids, const int n, void* self) {
  auto* e = static_cast<ReadAloudEngine*>(self);
  e->applyControls();
  if (e->cancelled()) return 1;
  if (e->firstChunk) {
    e->ring->markSentence(e->currentSentence);
    e->firstChunk = false;
  } else {
    e->writeSilence(VTTS_CHUNK_GAP_MS);
  }
  const long got = vtts_synthesize_stream_ex(e->model, ids, n, e->lengthScale.load(), kFirstFrames, kChunkFrames, onPcm,
                                             e, e->arenaBuf.get(), e->arenaBytes);
  if (got < 0 && !e->cancelled()) LOG_ERR("RA", "synthesis failed %ld", got);
  return e->cancelled() ? 1 : 0;
}

int ReadAloudEngine::onPcm(const float* pcm, const long n, void* self) {
  auto* e = static_cast<ReadAloudEngine*>(self);
  for (long off = 0; off < n; off += kPcmBlock) {
    const long take = n - off < kPcmBlock ? n - off : kPcmBlock;
    const float* block = pcm + off;
    if (e->limiter) {
      e->limiter->process(pcm, n, off, take, e->limited);
      block = e->limited;
    }
    const size_t out = e->resampler->process(block, static_cast<size_t>(take), e->pcmOut, kPcmOutBlock);
    if (!e->waitForRoom(out)) return 1;
    e->ring->write(e->pcmOut, out);
    if (e->ring->heldSamples() >= kPrebufferMs * (kOutRate / 1000)) e->ring->release();
  }
  return 0;
}

bool ReadAloudEngine::waitForRoom(const size_t samples) {
  while (ring->freeSamples() < samples || held()) {
    applyControls();
    if (cancelled()) return false;
    vTaskDelay(pdMS_TO_TICKS(20));
  }
  return !cancelled();
}

void ReadAloudEngine::writeSilence(const uint32_t ms) {
  for (int16_t& s : pcmOut) s = 0;
  for (size_t left = kOutRate * ms / 1000; left > 0;) {
    const size_t k = left < kPcmOutBlock ? left : kPcmOutBlock;
    if (!waitForRoom(k)) return;
    ring->write(pcmOut, k);
    left -= k;
  }
}
#endif
