// The effects are built from Web Audio nodes when they play, as in the browser (webaudio.cpp renders the graph); the
// music is played live by an orchestra of recorded notes and mixed on top.
#define MINIAUDIO_IMPLEMENTATION
#define MA_NO_GENERATION
#define MA_NO_ENCODING
#define MA_NO_RESOURCE_MANAGER
#define MA_NO_NODE_GRAPH
#define MA_NO_ENGINE
#define MA_NO_FLAC
#define MA_NO_WAV
#define MA_NO_MP3
#define MA_NO_DECODING
#include "miniaudio.h"
#include "audio.h"
#include <SDL3/SDL.h>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <functional>
#include <future>
#include <map>
#include <vector>
#include "core.h"
#include "store.h"
#include "webaudio.h"
#include "music/generator.h"

namespace A {
using namespace WA;
double musicVol = 0.7, sfxVol = 0.8;
bool muted = false;
static const double SFX_GAIN = 1.9, MUSIC_GAIN = 0.85;
static bool ok = false, device = false, hidden = false;
static std::string dir;
static ma_device dev;

/* ---------- music ----------
   An orchestra plays the scores in data/music (music/orchestra.cpp). A mood with several pieces plays them in random order,
   and none comes again before all others of its mood were heard. The station and the flight have one long piece of many
   parts: every visit begins with the next part. Both orders are remembered, so a new session goes on where the last one
   stopped. gain levels out the loudness; fade = seconds to blend in, rest = pause between two pieces. */
struct Mood { double fade, rest0, rest1; bool parts; std::string then; std::vector<std::pair<std::string, double>> list; };
static const std::map<std::string, Mood> TRACKS = {
  {"title", {1.2, 3, 5, false, "", {{"title", 0.79}}}},
  {"docked", {2, 4, 8, true, "", {{"station", 0.87}}}},
  {"calm", {3, 5, 12, true, "", {{"flight", 0.82}}}},
  {"tension", {0.8, 0, 0, false, "", {{"contact", 0.93}, {"shadows", 0.81}}}},
  {"combat", {0.3, 0, 0, false, "", {{"battle1", 0.86}, {"battle2", 0.85}, {"battle3", 0.88}}}},
  {"alien", {0.6, 0, 0, false, "", {{"alien", 1.4}}}},
  {"waltz", {1.5, 1, 2, false, "", {{"waltz", 1.08}}}},
  {"gameover", {0.8, 6, 8, false, "calm", {{"gameover", 1.1}}}},
};
// one piece: read by a thread of its own, played by the sound thread
struct Track {
  std::string mood, name;
  double gain = 1, k = 0, fade = 1;
  std::unique_ptr<Gen::Generator> gen;
  ma_data_converter conv;                   // the orchestra plays at 44.1 kHz
  bool open = false;
  std::vector<std::pair<std::string, double>> marks;
  std::future<bool> job;
  std::atomic<bool> ready{false}, failed{false}, ended{false}, playing{false};
  std::atomic<float> vol{0};
  std::atomic<double> pos{0}, heardFor{0};
  float now = 0;  // the volume that is heard, follows vol without clicks
  ~Track() { if (job.valid()) job.wait(); if (open) ma_data_converter_uninit(&conv, nullptr); }
};
using TrackP = std::shared_ptr<Track>;
static std::vector<TrackP> heard;  // what the sound thread mixes (under lock())
static std::future<bool> bankJob;
static struct { std::string mood; TrackP cur, ahead, kept; std::vector<TrackP> out; double wait = 0; int fails = 0; } M;

static std::vector<std::string> split(const std::string& s) { std::vector<std::string> v; size_t p = 0, q; while ((q = s.find(',', p)) != std::string::npos) { v.push_back(s.substr(p, q - p)); p = q + 1; } if (p < s.size()) v.push_back(s.substr(p)); return v; }
// the order of the pieces does not touch the random numbers of the game
static double chance() { static std::mt19937 m{std::random_device{}()}; return std::uniform_real_distribution<double>(0, 1)(m); }
static std::string nextTrack(const std::string& mood) {
  const Mood& T = TRACKS.at(mood);
  std::vector<std::string> q;
  for (auto& n : split(Store::getStr("music." + mood, ""))) for (auto& e : T.list) if (e.first == n) q.push_back(n);
  if (q.empty()) {
    for (auto& e : T.list) q.push_back(e.first);
    for (int i = (int)q.size() - 1; i > 0; i--) std::swap(q[i], q[(int)std::floor(chance() * (i + 1))]);
    if (q.size() > 1 && q[0] == Store::getStr("music." + mood + ".last", "")) { q.push_back(q[0]); q.erase(q.begin()); }
  }
  std::string name = q[0], rest;
  for (size_t i = 1; i < q.size(); i++) rest += (i > 1 ? "," : "") + q[i];
  Store::set("music." + mood, rest); Store::set("music." + mood + ".last", name);
  return name;
}
static TrackP open(const std::string& mood, const std::string& name) {
  auto d = std::make_shared<Track>();
  d->mood = mood; d->name = name;
  for (auto& e : TRACKS.at(mood).list) if (e.first == name) d->gain = e.second * MUSIC_GAIN;
  const int part = TRACKS.at(mood).parts ? (int)Store::getNum("music." + mood + ".part", 0) : 0;
  Track* t = d.get();
  d->job = std::async(std::launch::async, [t, part] {
    std::string error;
    t->gen = Gen::open(dir + "/music/" + t->name + ".orc", "", &error);
    if (!t->gen) { std::fprintf(stderr, "music: %s\n", error.c_str()); t->failed = true; return false; }
    t->marks = t->gen->marks();
    if (part > 0 && !t->marks.empty()) t->gen->from(t->marks[part % t->marks.size()].first);
    ma_data_converter_config c = ma_data_converter_config_init(ma_format_f32, ma_format_f32, 2, 2, (ma_uint32)t->gen->rate(), 48000);
    if (ma_data_converter_init(&c, nullptr, &t->conv) != MA_SUCCESS) { t->failed = true; return false; }
    t->open = true;
    t->pos = t->gen->position();
    t->ready = true;
    return true;
  });
  return d;
}
static void hear(const TrackP& t) { t->playing = true; std::lock_guard<std::recursive_mutex> lk(lock()); heard.push_back(t); }
static void close(const TrackP& t) { std::lock_guard<std::recursive_mutex> lk(lock()); heard.erase(std::remove(heard.begin(), heard.end(), t), heard.end()); }
static int partOf(const Track& t) { int n = 0; for (size_t i = 0; i < t.marks.size(); i++) if (t.pos >= t.marks[i].second - 0.5) n = (int)i; return n; }
// the next visit begins with the part after the one that was playing, unless that had only just begun
static void remember(const TrackP& t) {
  if (!t || !t->ready || t->marks.empty() || !TRACKS.at(t->mood).parts) return;
  int n = partOf(*t);
  if (t->heardFor > 20 && t->pos - t->marks[n].second > 20) n++;
  Store::set("music." + t->mood + ".part", (double)(n % (int)t->marks.size()));
}
static void start(const std::string& mood) {
  if (M.kept && M.kept->mood == mood) { M.cur = std::move(M.kept); M.kept = nullptr; M.cur->k = 0; }  // goes on where the fight interrupted it
  else if (M.ahead && M.ahead->mood == mood) { M.cur = std::move(M.ahead); M.ahead = nullptr; }
  else M.cur = open(mood, nextTrack(mood));
  M.wait = 0;
  hear(M.cur);
}
// blends over to the music of another mood; the same mood just goes on
void playSong(const std::string& mood) {
  if (!ok || M.mood == mood || !TRACKS.count(mood)) return;
  TrackP old = std::move(M.cur);
  M.mood = mood; M.cur = nullptr; M.wait = 0;
  remember(old);
  if (mood == "docked" || mood == "title" || mood == "gameover") M.kept = nullptr;
  if (old) { old->fade = std::min(1.5, TRACKS.at(mood).fade); M.out.push_back(old); }
  // a flight that comes back at once is still fading out
  for (size_t i = 0; i < M.out.size(); i++) if (M.out[i]->mood == mood && TRACKS.at(mood).parts) { M.cur = M.out[i]; M.out.erase(M.out.begin() + i); return; }
  start(mood);
}
// the next battle piece is opened in advance, so that it starts without delay
void prepareSong(const std::string& mood) { if (ok && !M.ahead && M.mood != mood && TRACKS.count(mood)) M.ahead = open(mood, nextTrack(mood)); }
std::string nowPlaying() { return M.mood + "/" + (M.cur ? M.cur->name + " " + std::to_string((double)M.cur->pos) : std::string("-")); }
void setHidden(bool h) {
  if (hidden == h) return;
  hidden = h;
  if (M.cur) M.cur->playing = !h;
  for (auto& t : M.out) t->playing = !h;
}
void tick(double dt) {
  if (!ok || hidden) return;
  dt = std::min(1.0, dt);
  const double vol = muted ? 0 : musicVol;
  for (size_t i = 0; i < M.out.size();) {
    auto& d = M.out[i];
    d->k -= dt / d->fade;
    if (d->k <= 0) {
      close(d);
      if (d->mood == "calm" && M.mood != "docked" && M.mood != "title" && M.mood != "gameover") M.kept = d;  // waits for the end of the fight
      M.out.erase(M.out.begin() + i); continue;
    }
    d->vol = (float)U::clamp(d->k * d->gain * vol, 0, 1); i++;
  }
  auto it = TRACKS.find(M.mood);
  if (it == TRACKS.end()) return;
  const Mood& T = it->second;
  if (!M.cur) { M.wait -= dt; if (M.wait <= 0) start(M.mood); return; }
  Track& c = *M.cur;
  if (c.k < 1 && c.ready) c.k = std::min(1.0, c.k + dt / T.fade);
  c.vol = (float)U::clamp(c.k * c.gain * vol, 0, 1);
  if (c.k >= 1) M.fails = 0;
  if (c.ended) {
    close(M.cur); M.cur = nullptr; M.wait = T.rest0 + chance() * (T.rest1 - T.rest0);
    if (!T.then.empty()) M.mood = T.then;
    if (M.wait <= 0) start(M.mood);
  } else if (c.failed) { close(M.cur); M.cur = nullptr; M.wait = std::min(30.0, 0.5 * std::pow(2, M.fails++)); }  // a piece that cannot be read is left out
}
static void mixMusic(float* out, int frames) {
  static float buf[2 * 1024], raw[2 * 1024];
  for (auto& t : heard) {
    if (!t->ready || !t->playing || t->ended) continue;
    for (int done = 0; done < frames;) {
      int n = std::min(1024, frames - done);
      ma_uint64 need = 0, got = (ma_uint64)n;
      ma_data_converter_get_required_input_frame_count(&t->conv, (ma_uint64)n, &need);
      need = std::min<ma_uint64>(need, 1024);
      ma_uint64 have = t->gen->render(raw, (size_t)need), used = have;
      ma_data_converter_process_pcm_frames(&t->conv, raw, &used, buf, &got);
      const float want = t->vol;
      for (int i = 0; i < (int)got; i++) { t->now += (want - t->now) * 0.002f; out[(done + i) * 2] += buf[i * 2] * t->now; out[(done + i) * 2 + 1] += buf[i * 2 + 1] * t->now; }
      t->pos = t->gen->position();
      t->heardFor = t->heardFor + got / 48000.0;
      if (have < need) { t->ended = true; break; }
      done += std::max(1, (int)got);
    }
  }
}

/* ---------- the graph of the effects ---------- */
static std::shared_ptr<Gain> master, sfxBus, revSfx;
static std::shared_ptr<Convolver> reverbS;
static std::map<std::string, double> last;
static struct { std::shared_ptr<Noise> n; std::shared_ptr<Biquad> f, of; std::shared_ptr<Osc> o; std::shared_ptr<Gain> g; double gain = 0, ff = 300, fo = 40; } eng;
static std::string wavPath; static std::vector<float> wavBuf; static double wavAcc = 0;

// setTargetAtTime: the values glide towards their goals
static void glide(double) {
  auto to = [](Param& p, double goal, double tc) { p.value += (goal - p.value) * (1 - std::exp(-BLOCK / (sampleRate * tc))); };
  to(master->gain, muted ? 0 : 1, 0.02);
  if (eng.g) { to(eng.g->gain, eng.gain, 0.15); to(eng.f->frequency, eng.ff, 0.2); to(eng.o->frequency, eng.fo, 0.2); }
}
static void output(float* out, int frames) {
  render(out, frames);
  std::lock_guard<std::recursive_mutex> lk(lock());
  mixMusic(out, frames);
  for (int i = 0; i < frames * 2; i++) out[i] = std::max(-1.f, std::min(1.f, out[i]));
}
static void callback(ma_device*, void* out, const void*, ma_uint32 frames) { output((float*)out, (int)frames); }

static double mtof(double m) { return 440 * std::pow(2, (m - 69) / 12); }
static void osc(double t, const char* type, double f0, double f1, double dur, double vol, bool lin = false) {
  auto o = make<Osc>(); auto g = make<Gain>();
  o->type = type; o->frequency.setValueAtTime(f0, t);
  if (f1 != f0) { if (lin) o->frequency.linearRampToValueAtTime(f1, t + dur); else o->frequency.exponentialRampToValueAtTime(std::max(1.0, f1), t + dur); }
  g->gain.setValueAtTime(vol, t); g->gain.exponentialRampToValueAtTime(0.0008, t + dur);
  o->connect(g); g->connect(sfxBus); o->start(t); o->stop(t + dur + 0.02);
}
static void noise(double t, double dur, const char* type, double f0, double f1, double q, double vol, double rev = 0) {
  auto n = make<Noise>(); auto f = make<Biquad>(); auto g = make<Gain>();
  n->start(t, WA::random() * 1.5); n->stop(t + dur + 0.05);
  f->type = type; f->Q.value = q;
  f->frequency.setValueAtTime(f0, t); f->frequency.exponentialRampToValueAtTime(std::max(20.0, f1), t + dur);
  g->gain.setValueAtTime(vol, t); g->gain.exponentialRampToValueAtTime(0.0008, t + dur);
  n->connect(f); f->connect(g); g->connect(sfxBus);
  if (rev) { auto r = make<Gain>(); r->gain.value = rev; g->connect(r); r->connect(reverbS); }
}
static void notes(double t, std::initializer_list<int> list, double step, double vol, double dur) { int i = 0; for (int m : list) osc(t + i++ * step, "sine", mtof(m), mtof(m), dur, vol); }
static const std::map<std::string, std::function<void(double)>> SFX = {
  {"pulse", [](double t) { osc(t, "square", 1400, 300, 0.12, 0.14); noise(t, 0.06, "highpass", 3000, 2000, 1, 0.08); }},
  {"beam", [](double t) { osc(t, "sawtooth", 900, 700, 0.09, 0.08); osc(t, "square", 1800, 1700, 0.09, 0.04); }},
  {"military", [](double t) { osc(t, "sawtooth", 2200, 500, 0.1, 0.11); osc(t, "square", 600, 200, 0.1, 0.08); }},
  {"mining", [](double t) { osc(t, "square", 300, 120, 0.2, 0.14); noise(t, 0.15, "bandpass", 500, 900, 2, 0.12); }},
  {"enemyLaser", [](double t) { osc(t, "square", 900, 200, 0.14, 0.08); }},
  {"hitShield", [](double t) { osc(t, "sine", 500, 1200, 0.15, 0.12); noise(t, 0.1, "bandpass", 2000, 4000, 3, 0.08); }},
  {"hitHull", [](double t) { noise(t, 0.3, "lowpass", 2000, 150, 1, 0.4, 0.2); osc(t, "sine", 120, 40, 0.25, 0.4); }},
  {"hitEnemy", [](double t) { noise(t, 0.12, "bandpass", 1500, 600, 2, 0.2); }},
  {"explodeS", [](double t) { noise(t, 1.0, "lowpass", 3000, 80, 1, 0.6, 0.5); osc(t, "sine", 90, 25, 0.8, 0.5); }},
  {"explodeL", [](double t) { noise(t, 2.6, "lowpass", 2500, 40, 1, 0.9, 0.9); osc(t, "sine", 70, 18, 2.2, 0.8); noise(t + 0.15, 1.6, "bandpass", 600, 100, 1, 0.4, 0.6); }},
  {"missile", [](double t) { noise(t, 0.8, "bandpass", 600, 2400, 1.5, 0.25, 0.3); osc(t, "sawtooth", 100, 500, 0.6, 0.05); }},
  {"lock", [](double t) { osc(t, "square", 1760, 1760, 0.06, 0.06); osc(t + 0.09, "square", 1760, 1760, 0.06, 0.06); }},
  {"ecm", [](double t) { for (int i = 0; i < 8; i++) osc(t + i * 0.06, "sawtooth", 200 + i * 300, 3000, 0.08, 0.05); noise(t, 0.6, "highpass", 2000, 6000, 1, 0.1); }},
  {"bomb", [](double t) { osc(t, "sine", 60, 1500, 0.4, 0.2, true); noise(t + 0.3, 2.5, "lowpass", 5000, 60, 1, 0.9, 0.9); }},
  {"alarm", [](double t) { osc(t, "square", 880, 660, 0.18, 0.06); osc(t + 0.2, "square", 880, 660, 0.18, 0.06); }},
  {"beep", [](double t) { osc(t, "sine", 1200, 1200, 0.07, 0.07); }},
  {"dock", [](double t) { noise(t, 0.4, "lowpass", 800, 100, 1, 0.5, 0.4); osc(t, "square", 120, 80, 0.3, 0.15); osc(t + 0.25, "sine", 880, 880, 0.3, 0.06); }},
  {"launch", [](double t) { noise(t, 1.6, "bandpass", 200, 1600, 1, 0.3, 0.5); osc(t, "sawtooth", 60, 300, 1.4, 0.08, true); }},
  {"hyperCharge", [](double t) { osc(t, "sawtooth", 80, 1600, 2.5, 0.06, true); osc(t, "sine", 40, 800, 2.5, 0.1, true); }},
  {"hyper", [](double t) { noise(t, 2.5, "bandpass", 100, 4000, 0.7, 0.5, 0.9); osc(t, "sawtooth", 2000, 50, 2.0, 0.1); }},
  {"jumpOn", [](double t) { osc(t, "sawtooth", 200, 900, 0.5, 0.06); noise(t, 0.5, "highpass", 1000, 4000, 1, 0.1); }},
  {"jumpOff", [](double t) { osc(t, "sawtooth", 900, 150, 0.5, 0.06); }},
  {"scoop", [](double t) { osc(t, "sine", 400, 1600, 0.25, 0.12); osc(t + 0.12, "sine", 800, 2400, 0.2, 0.08); }},
  {"fuel", [](double t) { osc(t, "sine", 300, 500, 0.15, 0.04); }},
  {"buy", [](double t) { osc(t, "square", 1320, 1320, 0.05, 0.05); osc(t + 0.05, "square", 1760, 1760, 0.09, 0.05); }},
  {"sell", [](double t) { osc(t, "square", 1760, 1760, 0.05, 0.05); osc(t + 0.05, "square", 2349, 2349, 0.09, 0.05); osc(t + 0.12, "sine", 3520, 3520, 0.12, 0.04); }},
  {"deny", [](double t) { osc(t, "square", 200, 150, 0.2, 0.08); }},
  {"pod", [](double t) { noise(t, 0.6, "bandpass", 400, 2000, 1, 0.3); osc(t, "square", 400, 1200, 0.5, 0.05); }},
  {"menuMove", [](double t) { osc(t, "square", 700, 700, 0.03, 0.035); }},
  {"menuOk", [](double t) { osc(t, "square", 880, 880, 0.05, 0.05); osc(t + 0.05, "square", 1320, 1320, 0.08, 0.05); }},
  {"menuBack", [](double t) { osc(t, "square", 600, 600, 0.05, 0.05); osc(t + 0.05, "square", 400, 400, 0.08, 0.05); }},
  {"rank", [](double t) { double x = t + 0.3; const double L[6][2] = {{72, 0.15}, {76, 0.15}, {79, 0.15}, {84, 0.45}, {79, 0.15}, {84, 0.9}}; for (auto& n : L) { osc(x, "square", mtof(n[0]), mtof(n[0]), n[1] * 1.4, 0.06); osc(x, "triangle", mtof(n[0] - 12), mtof(n[0] - 12), n[1] * 1.4, 0.12); x += n[1]; } }},
  {"secret", [](double t) { notes(t, {72, 79, 84, 88, 91, 96, 100}, 0.06, 0.07, 0.4); }},
  {"secretOff", [](double t) { notes(t, {84, 79, 72, 67}, 0.07, 0.07, 0.3); }},
};
void sfx(const std::string& name) {
  if (!ok || muted) return;
  auto f = SFX.find(name);
  if (f == SFX.end()) return;
  std::lock_guard<std::recursive_mutex> lk(lock());
  double t = currentTime(), gap = name == "beam" || name == "military" ? 0.06 : name == "hitEnemy" || name == "enemyLaser" ? 0.05 : name == "fuel" ? 0.2 : 0.025;
  auto it = last.find(name);
  if (it != last.end() && t - it->second < gap) return;
  last[name] = t;
  f->second(t + 0.005);
}
// a constant drone that follows the throttle
void setEngine(double level, bool jump) {
  if (!ok) return;
  std::lock_guard<std::recursive_mutex> lk(lock());
  if (!eng.g) {
    eng.n = make<Noise>(); eng.n->loop = true; eng.n->persistent = true;
    eng.f = make<Biquad>(); eng.f->persistent = true; eng.f->frequency.value = 300; eng.f->Q.value = 3;
    eng.o = make<Osc>(); eng.o->persistent = true; eng.o->type = "sawtooth"; eng.o->frequency.value = 40;
    eng.of = make<Biquad>(); eng.of->persistent = true; eng.of->frequency.value = 180;
    eng.g = make<Gain>(); eng.g->persistent = true; eng.g->gain.value = 0;
    eng.n->connect(eng.f); eng.f->connect(eng.g); eng.o->connect(eng.of); eng.of->connect(eng.g); eng.g->connect(sfxBus);
    eng.n->start(currentTime()); eng.o->start(currentTime());
  }
  double l = U::clamp(level, 0, 1);
  eng.gain = level < 0 ? 0 : 0.022 + l * 0.05 + (jump ? 0.04 : 0);
  eng.ff = 200 + l * 700 + (jump ? 1800 : 0);
  eng.fo = 35 + l * 30 + (jump ? 60 : 0);
}

bool init(const std::string& dataDir) {
  dir = dataDir;
  bankJob = std::async(std::launch::async, [] { return Gen::preload(dir + "/banks/orchestra.bank"); });  // a quarter of a second in the background
  {
    // the graph is built under the lock; the device is started after it is released: PulseAudio (also PipeWire) and
    // WASAPI fill the first buffers from miniaudio's audio thread while ma_device_start() waits for it, and that thread
    // must be able to take the lock in render()
    std::lock_guard<std::recursive_mutex> lk(lock());
    sfxVol = Store::getNum("sfxVol", 0.8); musicVol = Store::getNum("musicVol", 0.7);
    sampleRate = 48000;
    auto comp = make<Compressor>(); comp->persistent = true; comp->threshold = -10; comp->ratio = 6; comp->attack = 0.004; comp->release = 0.2;
    master = make<Gain>(); master->persistent = true; master->connect(comp);
    sfxBus = make<Gain>(); sfxBus->persistent = true; sfxBus->gain.value = sfxVol * SFX_GAIN; sfxBus->connect(master);
    // reverb (generated impulse response) for explosions
    std::vector<float> ir[2];
    size_t len = (size_t)std::floor(sampleRate * 1.8);
    for (auto& c : ir) { c.resize(len); for (size_t i = 0; i < len; i++) c[i] = (float)((WA::random() * 2 - 1) * std::pow(1 - (double)i / len, 2.4)); }
    revSfx = make<Gain>(); revSfx->persistent = true; revSfx->gain.value = 0.45; revSfx->connect(sfxBus);
    reverbS = make<Convolver>(); reverbS->persistent = true; reverbS->setBuffer(ir[0], ir[1]); reverbS->connect(revSfx);
    noiseBuffer();
    setDestination(comp);
    setHook(glide);
    ok = true;
  }
  if (const char* w = SDL_getenv("SH_AUDIO_WAV")) { wavPath = w; return true; }
  ma_device_config cfg = ma_device_config_init(ma_device_type_playback);
  cfg.playback.format = ma_format_f32; cfg.playback.channels = 2; cfg.sampleRate = 48000; cfg.dataCallback = callback;
  if (ma_device_init(nullptr, &cfg, &dev) != MA_SUCCESS) { std::fprintf(stderr, "no audio device\n"); ok = false; return false; }
  if (ma_device_start(&dev) != MA_SUCCESS) { ma_device_uninit(&dev); ok = false; return false; }
  device = true;
  return true;
}
void setMusicVol(double v) { musicVol = v; Store::set("musicVol", v); }
void setSfxVol(double v) { std::lock_guard<std::recursive_mutex> lk(lock()); sfxVol = v; Store::set("sfxVol", v); if (sfxBus) sfxBus->gain.value = v * SFX_GAIN; }
void toggleMute() { std::lock_guard<std::recursive_mutex> lk(lock()); muted = !muted; }
void pump(double dt) {
  if (wavPath.empty() || !ok) return;
  if (M.cur && !M.cur->ready && !M.cur->failed) M.cur->job.wait();
  wavAcc += dt * sampleRate;
  int n = (int)wavAcc;
  wavAcc -= n;
  size_t at = wavBuf.size();
  wavBuf.resize(at + 2 * (size_t)n);
  output(wavBuf.data() + at, n);
}
void shutdown() {
  if (device) { ma_device_uninit(&dev); device = false; }
  if (!wavPath.empty() && !wavBuf.empty()) {
    if (FILE* f = std::fopen(wavPath.c_str(), "wb")) {
      uint32_t bytes = (uint32_t)(wavBuf.size() * 2), rate = 48000;
      auto w32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); };
      auto w16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); };
      std::fwrite("RIFF", 1, 4, f); w32(36 + bytes); std::fwrite("WAVEfmt ", 1, 8, f); w32(16); w16(1); w16(2); w32(rate); w32(rate * 4); w16(4); w16(16);
      std::fwrite("data", 1, 4, f); w32(bytes);
      for (float v : wavBuf) w16((uint16_t)(int16_t)std::lround(v * 32767));
      std::fclose(f);
    }
  }
  remember(M.cur);
  heard.clear(); M.cur = M.ahead = M.kept = nullptr; M.out.clear();
  if (bankJob.valid()) bankJob.wait();
  ok = false;
}
}  // namespace A
