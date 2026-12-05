#pragma once

#if CROSSPOINT_READ_ALOUD
#include <atomic>
#include <cstdint>
#include <deque>
#include <memory>
#include <string>
#include <vector>

#include "ReadAloudBar.h"
#include "ReadAloudEngine.h"
#include "SentenceSplitter.h"

class GfxRenderer;
class Section;

// Reads the open chapter aloud from a page: turns its laid-out words into sentences, keeps
// the engine a few sentences ahead, and tells the reader which page to show and when to
// move on to the next chapter. The voice stays loaded until unload() (Close, sleep or
// reader exit).
// Loop-task methods need the render lock; draw() runs on the render task.
class ReadAloudSession {
 public:
  enum class Event { None, Redraw, ShowPage, NextChapter };

  explicit ReadAloudSession(GfxRenderer& renderer) : renderer(renderer) {}

  // Loads voice `v` if needed (unloading another voice first), then reads from the first
  // word of `page`. `play` resumes a paused voice; otherwise a paused voice stays paused
  // with the first sentence shown.
  VoiceError start(Section& section, int page, bool play, ReadAloudVoice v);
  void stop();
  void unload() {
    stop();
    engine.unload();
  }
  bool active() const { return isActive.load(); }
  bool loaded() const { return engine.loaded(); }
  ReadAloudVoice voice() const { return engine.voice(); }
  bool playing() const { return active() && !engine.paused(); }
  void togglePause();
  void pause() { engine.pause(); }
  void resume() { engine.resume(); }
  // Before asking for a repaint: while 1.5 s of audio is queued, synthesis leaves core 1 to
  // the render task, which it would otherwise delay by seconds.
  void holdForPaint();
  // Once the page is on the panel (render task), or at once with the screen off: the
  // highlighted sentence starts playing.
  void onPainted();
  void nextSentence();
  void previousSentence();
  void changeVolume(int delta);
  // Speed index into ReadAloudBar's table, saved in settings; restarts the shown sentence.
  void setSpeed(uint8_t index);
  uint8_t speed() const;

  // Feeds the engine and follows the voice. ShowPage: show `page`, then repaint.
  Event tick(Section& section, int shownPage, int& page);

  // Render task: the spoken sentence's highlight under the text of `page`.
  void drawHighlight(int page, int marginLeft, int marginTop) const;
  // Render task: the control bar over the page; at the top when the sentence is under it.
  // `speedPanel`: the Speed panel is open over the page.
  void drawControls(int page, int marginLeft, int marginTop, bool speedPanel);
  RaBarAction hitControls(int x, int y) const;
  // A chip index, kRaHitNone or kRaHitOutside (ReadAloudBar.h).
  int hitSpeedPanel(int x, int y) const;

 private:
  // A place to start reading: a page and how many of its words were already read.
  struct Cursor {
    uint16_t page;
    uint16_t skip;
  };
  struct Spoken {
    uint16_t id = 0;
    Cursor at{};
    std::string text;
    std::vector<RaWord> words;  // boxes only: text pointers do not outlive the page load
  };

  void seek(Cursor at);
  // Splits the page at `cursor` into sentences for `pending`; false while the next page
  // is still being laid out.
  bool prepare(Section& section);
  void extractWords(Section& section, uint16_t page, std::vector<RaWord>& out,
                    std::vector<std::unique_ptr<class Page>>& keep) const;
  const Spoken* shown() const;
  RaBarLayout layoutFor(bool atTop) const;
  RaSpeedLayout speedLayout() const;

  GfxRenderer& renderer;
  ReadAloudEngine engine;
  std::atomic<bool> isActive{false};
  Cursor cursor{};
  bool chapterDone = false;
  std::deque<Spoken> pending;   // prepared, not yet queued
  std::deque<Spoken> spoken;    // queued and the one being heard
  std::vector<Cursor> history;  // starts of heard sentences, for previous
  uint16_t nextId = 0;
  int32_t shownId = -1;
  std::atomic<bool> barAtTop{false};
  std::atomic<int32_t> openOnPaint{-1};  // the shown sentence, waiting for its page
  unsigned long paintAskedAt = 0;
};
#endif
