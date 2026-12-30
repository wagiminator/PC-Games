// MAGIC SMOKE: a circuit board and the logic of finding its faults. Knows nothing about pictures.
//
// Minesweeper on a network: the parts are the squares, and neighbours are the parts at the other end of a trace.
#pragma once
#include <string>
#include <vector>
#include "core.h"

namespace MS {
enum Kind { TESTPOINT, RESISTOR, CAPACITOR, DIODE, LED, TRANSISTOR, CHIP };
enum Status { UNKNOWN = 0, MEASURED, BURNT };

struct Part {
  int gx = 0, gy = 0; float ox = 0, oy = 0;      // place in the grid and a small offset (-1..1)
  Kind kind = RESISTOR; bool bad = false; Status state = UNKNOWN; bool mark = false;
  std::vector<int> links;                        // the parts at the other ends of its traces
  int to = -1;                                   // diode: only this neighbour counts
  int no = 0;                                    // number for its name: R7, C3 ...
};
struct Size { int cols, rows, holes, bad, leds, diodes, hard; };   // hard: at least so many steps that need more than one reading

// one step of reasoning
struct Step { std::vector<int> safe, bad, from; int level = 0; };   // level 1: one reading, 2: two readings, 3: everything together

struct Board {
  int cols = 0, rows = 0; std::vector<Part> parts; uint32_t seed = 0; int total = 0;
  void make(uint32_t seed, const Size& s);       // always solvable without guessing
  int neighbours(int i) const;                   // faults a part sees (for the diode: 0 or 1; for the LED 0 or more)
  std::vector<int> seen(int i) const;            // the parts that count for it
  bool measure(int i, std::vector<int>* opened); // false: it was a faulty one
  bool done() const;                             // every good part has been measured
  int known() const;                             // burnt or marked
  Step think() const;                            // the easiest thing that can be concluded now
  std::string name(int i) const;
 private:
  bool layout(const Size& s, std::mt19937& g);
  bool solvable(int* hard) const;
};
}  // namespace MS
