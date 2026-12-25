// DINO HAVEN (native): the music (js/music.js). The orchestra (music/orchestra.cpp) plays the scores in data/music
// with the samples in data/banks. Every piece runs on a deck of its own, so that one can fade while the next begins.
//
// In the park the music stays in the background: one long piece of thirteen parts. Every game begins with the part
// after the one that was heard last. A storm or an escape breaks in at once and is heard for a while even if it is over
// quickly; a short piece of relief leads back to the park.
#include "music.h"
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <future>
#include <map>
#include <memory>
#include <mutex>
#include <vector>
#include "store.h"
#include "music/resample.h"

namespace Music {
static const double HOLD = 7;             // seconds: a storm or an escape is heard at least this long
static const double RELIEF = 17;          // where the last chord of the relief begins
static const size_t DECKS = 5;
// seconds: how long the old piece takes to fade, how long the new one takes to come in
struct Fade { double out, in; };
static const std::map<std::string, Fade> FADE = {
  {"storm", {0.7, 0.02}}, {"escape", {0.35, 0.02}}, {"relief", {2.6, 1.2}}, {"park", {2.5, 0.8}},
  {"title", {1.2, 0.05}}, {"won", {0.8, 0.02}}, {"lost", {1.5, 1}},
};

struct Deck {
  std::string name;
  double in = 1;
  std::unique_ptr<Gen::Resampler> piece;                // made by the job, then used by the audio thread alone
  std::vector<std::pair<std::string, double>> marks;
  std::future<void> job;
  std::atomic<bool> ready{false}, over{false};          // over: ended or faded out
  std::atomic<double> place{0};
  std::atomic<float> out{0};                            // more than zero: fade out in so many seconds
  float vol = 0, step = 0;                              // audio thread
  bool leaving = false;
  int part = -1;                                        // game thread
  ~Deck() { if (job.valid()) job.wait(); }
};
using DeckP = std::shared_ptr<Deck>;

static std::string dir, want, now;
static int rate = 48000;
static double clock = 0, since = 0;
static std::vector<DeckP> decks, gone;                  // game thread; gone: until the audio thread has let go of them
static std::mutex mtx;
static std::vector<DeckP> heard;                        // what the audio thread plays (under mtx)
static std::future<std::unique_ptr<Gen::Generator>> loading;
static std::unique_ptr<Gen::Generator> keep;            // holds the samples while the game runs
static bool ready = false;

static void publish() { std::lock_guard<std::mutex> l(mtx); heard = decks; }
static void open(const std::string& name, double in, int part) {
  auto p = std::make_shared<Deck>();
  p->name = name; p->in = in;
  Deck* d = p.get();
  d->job = std::async(std::launch::async, [d, part] {
    std::string error;
    auto g = Gen::open(dir + "/music/" + d->name + ".orc", "", &error);
    if (!g) { std::fprintf(stderr, "music: %s\n", error.c_str()); d->over = true; return; }
    d->marks = g->marks();
    if (part >= 0 && !d->marks.empty()) g->from(d->marks[part % d->marks.size()].first);
    d->place = g->position();
    d->piece = std::make_unique<Gen::Resampler>(std::move(g), rate);
    d->ready = true;
  });
  decks.push_back(p);
  publish();
}
static void change(const std::string& name) {
  if (decks.size() >= DECKS) return;
  auto f = FADE.find(name);
  const Fade fade = f == FADE.end() ? Fade{1, 1} : f->second;
  for (auto& d : decks) if (d->out == 0) d->out = (float)fade.out;
  now = name; since = clock;
  open(name, fade.in, name == "park" ? (int)Store::getNum("musicPart", -1) + 1 : -1);
}
static bool drama(const std::string& n) { return n == "storm" || n == "escape"; }

void play(const std::string& name) { want = name; }
void tick(double t) {
  clock = t;
  if (!ready) {
    if (!loading.valid() || loading.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
    keep = loading.get();
    ready = true;
  }
  gone.erase(std::remove_if(gone.begin(), gone.end(), [](const DeckP& d) { return d.use_count() == 1; }), gone.end());
  for (size_t i = 0; i < decks.size();) {
    if (decks[i]->over) { gone.push_back(decks[i]); decks.erase(decks.begin() + i); publish(); } else i++;
  }
  for (auto& d : decks) {
    if (!d->ready || d->out > 0) continue;
    if (d->name == "relief" && d->place > RELIEF) { change("park"); break; }
    if (d->name == "park" && !d->marks.empty()) {       // remember the part, the next game begins with the one after it
      int k = (int)d->marks.size() - 1;
      while (k > 0 && d->marks[k].second > d->place + 0.05) k--;
      if (k != d->part) { d->part = k; Store::set("musicPart", (double)k); }
    }
  }
  if (want.empty() || want == now || (now == "relief" && want == "park")) return;
  if (drama(now) && (want == "park" || want == "storm")) { if (clock - since >= HOLD) change(want == "park" ? "relief" : want); return; }
  change(want);
}

void mix(float* left, float* right, int frames) {
  static std::vector<DeckP> list;
  { std::lock_guard<std::mutex> l(mtx); list = heard; }
  for (auto& d : list) {
    if (!d->ready || d->over) continue;
    const float out = d->out;
    if (out > 0) { if (!d->leaving) { d->leaving = true; d->step = -d->vol / (out * rate); if (d->vol <= 0) { d->over = true; continue; } } }
    else d->step = d->vol < 1 ? 1 / float(std::max(0.001, d->in) * rate) : 0;
    for (int at = 0; at < frames;) {
      int n = frames - at;
      // the end of the ramp may lie within this block
      if (d->step > 0) n = std::min(n, std::max(1, (int)((1 - d->vol) / d->step)));
      if (d->step < 0) n = std::min(n, std::max(1, (int)(d->vol / -d->step)));
      if (!d->piece->mix(left + at, right + at, 1, n, d->vol, d->step)) { d->over = true; break; }
      at += n;
      d->vol += d->step * n;
      if (d->step > 0 && d->vol >= 1 - d->step) { d->vol = 1; d->step = 0; }
      if (d->step < 0 && d->vol <= -d->step) { d->over = true; break; }
    }
    d->place = d->piece->piece().position();
  }
  list.clear();
}

void init(const std::string& dataDir, int sampleRate) {
  dir = dataDir; rate = sampleRate;
  // the samples are unpacked while the title appears
  loading = std::async(std::launch::async, [] {
    std::string error;
    auto g = Gen::open(dir + "/music/relief.orc", "", &error);
    if (!g) std::fprintf(stderr, "music: %s\n", error.c_str());
    return g;
  });
}
void sync() {
  if (!ready && loading.valid()) loading.wait();
  for (auto& d : decks) if (d->job.valid()) d->job.wait();
}
void shutdown() {
  if (loading.valid()) loading.wait();
  decks.clear(); publish(); gone.clear(); keep.reset();
}
std::string info() {
  std::string s = now + (want != now ? " (" + want + ")" : "") + ":";
  for (auto& d : decks) { char b[96]; std::snprintf(b, sizeof b, " %s %.1f%s%s", d->name.c_str(), (double)d->place, d->part >= 0 && d->part < (int)d->marks.size() ? (" " + d->marks[d->part].first).c_str() : "", d->out > 0 ? " fading" : ""); s += b; }
  return s;
}
}  // namespace Music
