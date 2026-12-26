// The band of the game: it plays small text files (scores) with recorded notes of real instruments, while the game runs, in any thread.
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
  virtual bool from(const std::string& mark) { (void)mark; return false; }           // orchestra only: go on from there
};
// File names are UTF-8. The kind is taken from the ending:
//   .orc   one piece for the orchestra, `name` starts it at that mark
// Sample banks (.bank and .ogg) are looked up next to the piece, then in ../banks, and shared by all pieces that play.
// Returns null and sets `error` when something is wrong with the file.
std::unique_ptr<Generator> open(const std::string& file, const std::string& name = "", std::string* error = nullptr);
// loads a bank ahead of time, for example behind the loading screen; it stays until the program ends
bool preload(const std::string& bankFile);

int noteNumber(const std::string& s, size_t& i);          // reads c4, f#3, bb2 at s[i]: MIDI number, -1 if there is none
}  // namespace Gen
