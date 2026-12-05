// Host tool: synthesizes a read-aloud sample clip the way the device does
// (src/readaloud/ReadAloudEngine.cpp), without the speaker gain.
// Usage: make_sample <voice.vtts> <th_en.bin|-> <lex_en.bin|-> <text.txt> <out.wav>
// Each non-empty line of the text file is one sentence.
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

extern "C" {
#include "vtts.h"
#include "vtts_text.h"
}

namespace {

// Same values as ReadAloudEngine.cpp.
constexpr int kChunkFrames = 128;
constexpr int kFirstFrames = 12;
constexpr int kSentenceGapMs = 250;

std::vector<uint8_t> readFile(const char* path) {
  std::ifstream f(path, std::ios::binary);
  if (!f) {
    std::fprintf(stderr, "cannot read %s\n", path);
    std::exit(1);
  }
  return std::vector<uint8_t>(std::istreambuf_iterator<char>(f), {});
}

struct Synth {
  vtts_model model{};
  std::vector<uint8_t> arena;
  std::vector<float> pcm;
  bool firstChunk = true;
  bool failed = false;

  void silence(int ms) { pcm.insert(pcm.end(), static_cast<size_t>(model.sample_rate) * ms / 1000, 0.0f); }
};

int onPcm(const float* pcm, long n, void* user) {
  auto* s = static_cast<Synth*>(user);
  s->pcm.insert(s->pcm.end(), pcm, pcm + n);
  return 0;
}

int onIds(const int32_t* ids, int n, void* user) {
  auto* s = static_cast<Synth*>(user);
  if (!s->firstChunk) s->silence(VTTS_CHUNK_GAP_MS);
  s->firstChunk = false;
  if (vtts_synthesize_stream_ex(&s->model, ids, n, 1.0f, kFirstFrames, kChunkFrames, onPcm, s, s->arena.data(),
                                s->arena.size()) < 0) {
    s->failed = true;
    return 1;
  }
  return 0;
}

void put16(std::FILE* f, uint16_t v) { std::fwrite(&v, 2, 1, f); }
void put32(std::FILE* f, uint32_t v) { std::fwrite(&v, 4, 1, f); }

bool writeWav(const char* path, const std::vector<float>& pcm, int rate) {
  std::FILE* f = std::fopen(path, "wb");
  if (!f) return false;
  const uint32_t bytes = static_cast<uint32_t>(pcm.size() * 2);
  std::fwrite("RIFF", 1, 4, f);
  put32(f, 36 + bytes);
  std::fwrite("WAVEfmt ", 1, 8, f);
  put32(f, 16);
  put16(f, 1);  // PCM
  put16(f, 1);  // mono
  put32(f, rate);
  put32(f, rate * 2);
  put16(f, 2);
  put16(f, 16);
  std::fwrite("data", 1, 4, f);
  put32(f, bytes);
  for (float x : pcm) {
    const auto v = static_cast<int16_t>(std::clamp(x, -1.0f, 1.0f) * 32767.0f);
    std::fwrite(&v, 2, 1, f);
  }
  return std::fclose(f) == 0;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc != 6) {
    std::fprintf(stderr, "usage: make_sample <voice.vtts> <th_en.bin|-> <lex_en.bin|-> <text.txt> <out.wav>\n");
    return 2;
  }
  const std::string table = argv[2], lexPath = argv[3];
  const auto blob = readFile(argv[1]);
  Synth s;
  vtts_text_opts opts{};
  if (vtts_init(&s.model, blob.data(), blob.size()) != 0 ||
      vtts_text_model_lang(s.model.token_set, s.model.text_mode, &opts.lang) != 0) {
    std::fprintf(stderr, "bad voice file %s\n", argv[1]);
    return 1;
  }
  std::vector<uint8_t> tableBlob, lexBlob;
  vtts_th_en thEn{};
  vtts_lex lex{};
  if (table != "-") {
    tableBlob = readFile(table.c_str());
    if (vtts_th_en_init(&thEn, tableBlob.data(), tableBlob.size()) != 0) {
      std::fprintf(stderr, "bad table %s\n", table.c_str());
      return 1;
    }
    opts.th_en = &thEn;
  }
  if (lexPath != "-") {
    lexBlob = readFile(lexPath.c_str());
    if (vtts_lex_init(&lex, lexBlob.data(), lexBlob.size()) != 0) {
      std::fprintf(stderr, "bad lexicon %s\n", lexPath.c_str());
      return 1;
    }
    opts.lex = &lex;
  }
  s.arena.resize(vtts_stream_arena_bytes(&s.model, VTTS_TEXT_MAX_IDS, kChunkFrames));
  auto ws = std::make_unique<vtts_text_ws>();

  std::ifstream text(argv[4]);
  std::string line;
  while (std::getline(text, line)) {
    if (line.find_first_not_of(" \t\r") == std::string::npos) continue;
    s.firstChunk = true;
    const int r = vtts_text_to_ids_ex(line.c_str(), ws.get(), &opts, onIds, &s);
    if (r < 0 || s.failed) {
      std::fprintf(stderr, "synthesis failed (%d) on: %s\n", r, line.c_str());
      return 1;
    }
    if (r > 0) s.silence(kSentenceGapMs);
  }
  if (s.pcm.empty()) {
    std::fprintf(stderr, "no audio: %s has no text\n", argv[4]);
    return 1;
  }
  if (!writeWav(argv[5], s.pcm, s.model.sample_rate)) {
    std::fprintf(stderr, "cannot write %s\n", argv[5]);
    return 1;
  }
  return 0;
}
