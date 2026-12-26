// CRANE DANCE: the beats of the songs and the dance steps built from them.
// The beats come from tools/analyse_music.py (data/music/<song>.txt). The steps are made here, with a fixed seed per
// stage, level and mode, so a dance is the same every time and can be learned.
#include <algorithm>
#include <cmath>
#include <fstream>
#include <map>
#include <sstream>
#include "paths.h"
#include "game.h"

namespace CD {
const char* LEVEL_NAME[3] = {"Gentle", "Graceful", "Lively"};

const Beats& beatsOf(const std::string& song) {
  static std::map<std::string, Beats> cache;
  auto it = cache.find(song);
  if (it != cache.end()) return it->second;
  Beats b;
  std::ifstream f(osPath(dataDir + "/music/" + song + ".txt"));
  std::string line;
  if (std::getline(f, line)) {
    std::istringstream in(line);
    std::string k;
    while (in >> k) {
      if (k == "bpm") in >> b.bpm;
      else if (k == "bar") in >> b.bar;
      else if (k == "length") in >> b.length;
    }
  }
  while (std::getline(f, line)) {
    Beat x{};
    std::istringstream in(line);
    if (in >> x.t >> x.acc >> x.half) b.b.push_back(x);
  }
  if (b.b.empty()) {
    // no beat file: a plain grid, so the game still runs
    for (double t = 0.5; t < b.length; t += 60 / b.bpm) b.b.push_back({t, 1, 0.5f});
  }
  return cache.emplace(song, std::move(b)).first->second;
}

// one bar: positions in beats (0, 1, 2, 3 and halves) with their steps
struct BarPat { std::vector<float> pos; std::vector<int> moves; };

static std::vector<float> rhythm(int level, U::Rng& r) {
  double x = r();
  switch (level) {
    case GENTLE:
      if (x < 0.62) return {0, 2};
      if (x < 0.82) return {0};
      return {0, 1, 2};
    case GRACEFUL:
      if (x < 0.38) return {0, 1, 2, 3};
      if (x < 0.62) return {0, 1, 2};
      if (x < 0.82) return {0, 2, 3};
      return {0, 2};
    default:
      if (x < 0.30) return {0, 1, 2, 3};
      if (x < 0.52) return {0, 1, 1.5f, 2, 3};
      if (x < 0.70) return {0, 0.5f, 1, 2, 3};
      if (x < 0.86) return {0, 1, 2, 2.5f, 3};
      return {0, 1, 2};
  }
}
// steps for a rhythm: random, but never the same step three times in a row; gentle dances repeat more
static std::vector<int> steps(size_t n, int level, U::Rng& r, int& last, int& run) {
  std::vector<int> m;
  for (size_t i = 0; i < n; i++) {
    int s;
    if (last >= 0 && run < 2 && r() < (level == GENTLE ? 0.3 : 0.15)) s = last;
    else {
      do s = (int)(r() * 4) & 3; while (s == last);
    }
    run = s == last ? run + 1 : 1;
    last = s;
    m.push_back(s);
  }
  return m;
}

std::vector<Note> makeChart(int stage, int level, int mode) {
  const Beats& B = beatsOf(STAGES[stage].song);
  std::vector<Note> out;
  int n = (int)B.b.size();
  if (n < 16) return out;
  // start on the first downbeat after 3 s (the cranes bow in time before), end 6 s before the song does
  int first = 0;
  while (first < n && (B.b[first].t < 3.0 || ((first - B.bar) % 4 + 4) % 4 != 0)) first++;
  int last = n - 1;
  while (last > first && B.b[last].t > B.length - 6) last--;
  int bars = (last - first + 1) / 4;
  U::Rng r((uint32_t)(1000 * (stage + 1) + 17 * level + 5 * mode + 3));
  int lastMove = -1, run = 0;
  auto newBar = [&](bool calmer) {
    BarPat p;
    p.pos = rhythm(calmer ? std::max(0, level - 1) : level, r);
    p.moves = steps(p.pos.size(), level, r, lastMove, run);
    return p;
  };
  // phrases of four bars, repeated with small changes (A A' B A ...), so the dance can be learned while dancing
  std::vector<BarPat> plan;
  std::vector<BarPat> phraseA, phraseB;
  for (int i = 0; i < 4; i++) phraseA.push_back(newBar(i == 3));
  for (int i = 0; i < 4; i++) phraseB.push_back(newBar(i == 3));
  int ph = 0;
  while ((int)plan.size() < bars) {
    std::vector<BarPat> p;
    switch (ph % 4) {
      case 0: p = phraseA; break;
      case 1: p = phraseA; p[2] = newBar(false); break;
      case 2: p = phraseB; break;
      default: phraseA.clear(); for (int i = 0; i < 4; i++) phraseA.push_back(newBar(i == 3)); p = phraseA;
               std::swap(phraseA, phraseB); break;
    }
    // a breath at the end of every second phrase
    if (ph % 2 == 1 && level != LIVELY) { p[3].pos = {0}; p[3].moves.resize(1); }
    for (auto& b : p) plan.push_back(b);
    ph++;
  }
  plan.resize(bars);
  // the duel: two bars for the first player, then the same two bars for the second
  if (mode == DUEL) for (int i = 0; i + 3 < bars; i += 4) { plan[i + 2] = plan[i]; plan[i + 3] = plan[i + 1]; }

  auto timeAt = [&](int i, float pos) {
    int k = i + (int)std::floor(pos);
    float f = pos - std::floor(pos);
    if (k >= n - 1) return B.b[n - 1].t;
    return B.b[k].t + (B.b[k + 1].t - B.b[k].t) * f;
  };
  for (int bar = 0; bar < bars; bar++) {
    int bi = first + bar * 4;
    const BarPat& p = plan[bar];
    for (size_t j = 0; j < p.pos.size(); j++) {
      float pos = p.pos[j];
      // a half step only where the music has something on the off-beat
      if (pos != std::floor(pos)) {
        int k = bi + (int)std::floor(pos);
        if (k < n && B.b[k].half < 3.0f) continue;
      }
      Note nt;
      nt.t = timeAt(bi, pos);
      nt.move = p.moves[j];
      nt.who = mode == DUEL ? ((bar / 2) % 2 == 0 ? 1 : 2) : 3;
      out.push_back(nt);
    }
  }
  return out;
}
}  // namespace CD
