// Three music generators behind one interface: a SID style synthesizer, an Amiga style sample tracker and an orchestra.
// They play small text files instead of recordings. Everything is generated while it plays, in any thread.
#pragma once
#include <cstddef>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace Gen {
class Generator {
 public:
  virtual ~Generator() = default;
  // fills interleaved stereo samples (-1 .. 1); returns fewer frames than asked for only when a piece that plays once is over
  virtual size_t render(float* out, size_t frames) = 0;
  virtual int rate() const = 0;          // sample rate of render()
  virtual double length() const = 0;     // seconds of one pass, without the intro repeated
  virtual int voices() const = 0;        // sounding right now
  virtual double position() const { return 0; }                                      // seconds, orchestra only
  virtual std::vector<std::pair<std::string, double>> marks() const { return {}; }   // orchestra only: the parts of a long piece and where they begin
  // orchestra only: how tense the scene is, 0 calm .. 3 fight. The piece says what that does: staves that join in, tempo, loudness. now: without a transition
  virtual void tension(float t, bool now = false) { (void)t; (void)now; }
  virtual float tension() const { return 0; }
  virtual bool from(const std::string& mark) { (void)mark; return false; }           // orchestra only: go on from there
};
// File names are UTF-8. The kind is taken from the ending:
//   .tune  tunes for the SID synthesizer, `name` picks one of the file
//   .trk   one piece for the tracker
//   .orc   one piece for the orchestra, `name` starts it at that mark
// Sample banks (.bank and .ogg) are looked up next to the piece, then in ../banks, and shared by all pieces that play.
// Returns null and sets `error` when something is wrong with the file.
std::unique_ptr<Generator> open(const std::string& file, const std::string& name = "", std::string* error = nullptr);
std::vector<std::string> list(const std::string& file);   // names of the tunes in a .tune file
// loads a bank ahead of time, for example behind the loading screen; it stays until the program ends
bool preload(const std::string& bankFile);

int noteNumber(const std::string& s, size_t& i);          // reads c4, f#3, bb2 at s[i]: MIDI number, -1 if there is none
}  // namespace Gen
