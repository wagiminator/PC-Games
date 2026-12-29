// COLD BEARING: what the hydrophone picks up – water, screws, torpedoes, whales – calculated while the game runs.
#pragma once
#include <atomic>
#include <memory>
#include "music/generator.h"

struct Ear {                       // written by the game, read by the sound thread
  enum { SLOTS = 8 };
  struct Slot {
    std::atomic<int> kind, id; std::atomic<float> gain, pan, rate, dist;   // (not "far": windows.h defines that word)
    Slot() : kind(-1), id(0), gain(0), pan(0), rate(1), dist(0) {}
  } s[SLOTS];
  std::atomic<float> sea{0}, own{0}, engine{0}, master{1};
};
std::unique_ptr<Gen::Generator> makeSeaSound(Ear& ear);
