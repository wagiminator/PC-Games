// NOT TIRED: sound with miniaudio.
#define STB_VORBIS_HEADER_ONLY
#include "stb_vorbis.c"   // miniaudio finds it and can then read Ogg Vorbis
#define MINIAUDIO_IMPLEMENTATION
#define MA_NO_GENERATION
#include "miniaudio.h"
#include "audio.h"
#include <SDL3/SDL.h>
#include <atomic>
#include <cmath>
#include <cstring>
#include <sstream>
#include <cstdio>
#include <deque>
#include <map>
#include <memory>
#include <vector>
#include "canvas.h"
#include "core.h"
#include "music/miniaudio_source.h"
#include "store.h"
namespace GM { extern bool english; }

namespace A {
float musicVol = 0.6f, sfxVol = 0.7f;
bool quiet = false; bool muted = false;
static bool ok = false;
static std::string dir, wavPath;
static ma_engine engine;
static std::vector<float> wavBuf;
static double wavAcc = 0, clock = 0;
static std::map<std::string, double> lastSfx;
static const int RATE = 48000;

// a sound from a file in memory (inside the app package only SDL can read files)
struct Clip {
  ma_decoder dec; ma_sound snd; void* data = nullptr; bool live = false;
  bool open(const std::string& path) {
    size_t size = 0;
    data = SDL_LoadFile(path.c_str(), &size);
    return data && read(data, size);
  }
  bool read(const void* data, size_t size) {
    ma_decoder_config dc = ma_decoder_config_init_default();
    dc.encodingFormat = ma_encoding_format_vorbis;
    if (ma_decoder_init_memory(data, size, &dc, &dec) != MA_SUCCESS) return false;
    if (ma_sound_init_from_data_source(&engine, &dec, MA_SOUND_FLAG_NO_SPATIALIZATION, nullptr, &snd) != MA_SUCCESS) { ma_decoder_uninit(&dec); return false; }
    return live = true;
  }
  ~Clip() { if (live) { ma_sound_uninit(&snd); ma_decoder_uninit(&dec); } SDL_free(data); }
};

/* ---------- the band ---------- */
static Gen::Music decks[2];
static int deck = 0;
static std::string piece;
static float level = 1;
static void setBand() { if (ok) decks[deck].volume(muted ? 0 : musicVol * level * 1.5f); }
void music(const std::string& name, float lv) {
  level = lv;
  if (name == piece) { setBand(); return; }   // the same piece goes on, only louder or softer
  piece = name;
  if (!ok) return;
  decks[deck].fadeOut(0.8f);
  deck = 1 - deck;
  if (name.empty()) { decks[deck].stop(); return; }
  std::string err;
  auto g = Gen::open(dir + "/music/" + name + ".orc", "", &err);
  if (!g) { std::fprintf(stderr, "music: %s\n", err.c_str()); return; }
  decks[deck].start(&engine, nullptr, std::move(g), 0, 0.6f);
  setBand();
}

/* a short tune over whatever is playing */
static Gen::Music extra;
void jingle(const std::string& name, float lv) { if (!ok || muted) return; std::string err; auto g = Gen::open(dir + "/music/" + name + ".orc", "", &err); if (!g) { std::fprintf(stderr, "music: %s\n", err.c_str()); return; } extra.start(&engine, nullptr, std::move(g), musicVol * lv * 1.5f, 0.01f); }

/* ---------- a tune in five layers: one sound that mixes them itself, so that they can never drift apart ---------- */
static const char* const LAYER[5] = {"_lead", "_deco", "_drum", "_bass", "_box"};
struct Five {
  ma_data_source_base base; std::unique_ptr<Gen::Generator> g[5]; std::atomic<float> want[5]; float now[5] = {0, 0, 0, 0, 0}; std::atomic<uint64_t> frames{0}; std::vector<float> buf; ma_sound snd; bool live = false;
  static ma_result read(ma_data_source* d, void* out, ma_uint64 n, ma_uint64* got) {
    Five& f = *(Five*)d; float* o = (float*)out; std::memset(o, 0, (size_t)n * 8); const float step = 1.f / (0.9f * f.g[0]->rate());
    for (ma_uint64 at = 0; at < n;) {
      const size_t k = (size_t)std::min<ma_uint64>(n - at, f.buf.size() / 2);
      for (int i = 0; i < 5; i++) {                            // a layer nobody hears goes on all the same, it has to be in the right bar when it comes back
        std::fill(f.buf.begin(), f.buf.end(), 0.f); f.g[i]->render(f.buf.data(), k); float v = f.now[i]; const float w = f.want[i]; if (v <= 0 && w <= 0) continue;
        for (size_t j = 0; j < k; j++) { v += U::clamp(w - v, -step, step); o[(at + j) * 2] += f.buf[j * 2] * v; o[(at + j) * 2 + 1] += f.buf[j * 2 + 1] * v; } f.now[i] = v;
      }
      at += k;
    }
    f.frames += n; if (got) *got = n; return MA_SUCCESS;
  }
  static ma_result seek(ma_data_source*, ma_uint64) { return MA_NOT_IMPLEMENTED; }
  static ma_result format(ma_data_source* d, ma_format* f, ma_uint32* c, ma_uint32* r, ma_channel* m, size_t cap) { *f = ma_format_f32; *c = 2; *r = (ma_uint32)((Five*)d)->g[0]->rate(); if (m && cap) ma_channel_map_init_standard(ma_standard_channel_map_default, m, cap, 2); return MA_SUCCESS; }
  static ma_result cursor(ma_data_source*, ma_uint64* c) { *c = 0; return MA_NOT_IMPLEMENTED; }
  static ma_result length(ma_data_source*, ma_uint64* l) { *l = 0; return MA_NOT_IMPLEMENTED; }
  bool start(const std::string& path) {
    for (int i = 0; i < 5; i++) { std::string err; g[i] = Gen::open(path + LAYER[i] + ".orc", "", &err); want[i] = 0; if (!g[i]) { std::fprintf(stderr, "music: %s\n", err.c_str()); return false; } }
    buf.resize(2048); static ma_data_source_vtable vt = {read, seek, format, cursor, length, nullptr, 0}; ma_data_source_config c = ma_data_source_config_init(); c.vtable = &vt; if (ma_data_source_init(&c, &base) != MA_SUCCESS) return false;
    if (ma_sound_init_from_data_source(&engine, this, MA_SOUND_FLAG_NO_SPATIALIZATION | MA_SOUND_FLAG_NO_PITCH, nullptr, &snd) != MA_SUCCESS) { ma_data_source_uninit(&base); return false; }
    return live = true;
  }
  ~Five() { if (live) { ma_sound_uninit(&snd); ma_data_source_uninit(&base); } }
};
static std::unique_ptr<Five> five, leaving; static std::string tune; static double bpm = 120, beats = 1, silent = 0; static int perBar = 4;
struct Chord { float at, len; int tone[3]; }; static std::vector<Chord> chords; static float fiveVol = 1;
static void setFive() { if (five && five->live) ma_sound_set_volume(&five->snd, muted ? 0 : musicVol * fiveVol * 1.35f); }
void layers(const std::string& name) {
  if (name == tune) return; tune = name; silent = 0; chords.clear(); bpm = 120; beats = 1; perBar = 4;
  if (!name.empty()) { auto d = loadBytes(dir + "/music/" + name + ".cho"); std::istringstream in(std::string((const char*)d.data(), d.size())); in >> bpm >> perBar >> beats; Chord c; while (in >> c.at >> c.len >> c.tone[0] >> c.tone[1] >> c.tone[2]) chords.push_back(c); }
  if (!ok) return; if (five && five->live) { ma_sound_stop_with_fade_in_milliseconds(&five->snd, 500); leaving = std::move(five); } five.reset(); if (name.empty()) return;
  auto f = std::make_unique<Five>(); if (!f->start(dir + "/music/" + name)) return; five = std::move(f); fiveVol = 1; setFive(); ma_sound_start(&five->snd);
}
void mix(float lead, float deco, float drum, float bass, float box) { if (!five) return; const float v[5] = {lead, deco, drum, bass, box}; for (int i = 0; i < 5; i++) five->want[i] = v[i]; }
void duck(float v) { if (v == fiveVol) return; fiveVol = v; setFive(); }
double beat() { return (five ? (double)five->frames / five->g[0]->rate() : silent) * bpm / 60; }
int bar() { return perBar; }
bool chord(double b, int tone[3]) { b = std::fmod(b, beats); for (auto& c : chords) if (b >= c.at - 1e-4 && b < c.at + c.len - 1e-4) { for (int i = 0; i < 3; i++) tone[i] = c.tone[i]; return true; } return false; }

/* ---------- effects ---------- */
struct Pool { std::vector<std::unique_ptr<Clip>> v; size_t next = 0; bool bad = false; };
static std::map<std::string, Pool> pools;
void sfx(const std::string& name, float vol, float pan, float pitch) {
  if (!ok || muted || quiet || sfxVol <= 0) return;
  const std::string key = name + std::to_string((int)(pitch * 64)); auto it = lastSfx.find(key);
  if (it != lastSfx.end() && clock - it->second < 0.03) return;
  lastSfx[key] = clock;
  Pool& p = pools[name];
  if (p.bad) return;
  Clip* c = nullptr;
  for (auto& s : p.v) if (!ma_sound_is_playing(&s->snd)) { c = s.get(); break; }
  if (!c && p.v.size() < 3) {
    auto n = std::make_unique<Clip>();
    if (!n->open(dir + "/sfx/" + name + ".ogg")) { std::fprintf(stderr, "missing sound %s\n", name.c_str()); p.bad = true; return; }
    p.v.push_back(std::move(n));
    c = p.v.back().get();
  }
  if (!c) c = p.v[p.next = (p.next + 1) % p.v.size()].get();
  ma_sound_stop(&c->snd);
  ma_sound_seek_to_pcm_frame(&c->snd, 0);
  ma_sound_set_volume(&c->snd, U::clamp(vol, 0, 3) * sfxVol * 0.52f);
  ma_sound_set_pan(&c->snd, U::clamp(pan, -1, 1));
  ma_sound_set_pitch(&c->snd, pitch);
  ma_sound_start(&c->snd);
}

static std::string speaking;
void voice(const std::string& name) { if (!speaking.empty()) { auto it = pools.find(speaking); if (it != pools.end()) for (auto& c : it->second.v) ma_sound_stop(&c->snd); } speaking = std::string("../voice/") + (GM::english ? "en/" : "de/") + name; sfx(speaking, 2.8f); }

/* ---------- wind and rumble: sounds without end ---------- */
struct Loop { std::unique_ptr<Clip> clip; float want = 0, now = 0; bool bad = false; };
static std::map<std::string, Loop> loops;
void loop(const std::string& name, float vol) {
  Loop& l = loops[name]; l.want = vol; if (!ok || l.bad || l.clip || vol <= 0) return;
  l.clip = std::make_unique<Clip>(); if (!l.clip->open(dir + "/sfx/" + name + ".ogg")) { std::fprintf(stderr, "missing sound %s\n", name.c_str()); l.clip.reset(); l.bad = true; return; }
  ma_sound_set_looping(&l.clip->snd, MA_TRUE); ma_sound_set_volume(&l.clip->snd, 0); ma_sound_start(&l.clip->snd);
}
static void windAndSo(float dt) { for (auto& [n, l] : loops) { if (!l.clip) continue; l.now += U::clamp(l.want - l.now, -dt * 1.6f, dt * 1.6f); ma_sound_set_volume(&l.clip->snd, muted ? 0 : l.now * sfxVol); if (l.now <= 0 && l.want <= 0) l.clip.reset(); l.want = std::max(0.f, l.want - dt * 4); } }

void setMusicVol(float v) { musicVol = v; Store::set("musicVol", (double)v); setBand(); setFive(); }
void setSfxVol(float v) { sfxVol = v; Store::set("sfxVol", (double)v); }
bool toggleMute() { muted = !muted; setBand(); setFive(); return muted; }

void tick(float dt) {
  clock += dt;
  windAndSo(dt); silent += dt; if (leaving && !ma_sound_is_playing(&leaving->snd)) leaving.reset();
}

/* ---------- test hook: GM_AUDIO_WAV=file.wav renders the sound of a test run into a file ---------- */
void pump(float dt) {
  if (!ok || wavPath.empty()) return;
  wavAcc += dt * RATE;
  ma_uint64 n = (ma_uint64)wavAcc;
  wavAcc -= n;
  size_t at = wavBuf.size();
  wavBuf.resize(at + n * 2);
  ma_engine_read_pcm_frames(&engine, wavBuf.data() + at, n, nullptr);
}
static void writeWav() {
  FILE* f = std::fopen(wavPath.c_str(), "wb");
  if (!f) return;
  uint32_t frames = (uint32_t)(wavBuf.size() / 2), bytes = frames * 4;
  auto u32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); };
  auto u16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); };
  std::fwrite("RIFF", 1, 4, f); u32(36 + bytes); std::fwrite("WAVEfmt ", 1, 8, f); u32(16); u16(1); u16(2); u32(RATE); u32(RATE * 4); u16(4); u16(16);
  std::fwrite("data", 1, 4, f); u32(bytes);
  for (float v : wavBuf) { int16_t x = (int16_t)std::lround(U::clamp(v, -1, 1) * 32767); std::fwrite(&x, 2, 1, f); }
  std::fclose(f);
}

bool init(const std::string& dataDir) {
  dir = dataDir;
  musicVol = (float)Store::getNum("musicVol", 0.6);
  sfxVol = (float)Store::getNum("sfxVol", 0.7);
  ma_engine_config ec = ma_engine_config_init();
  ec.channels = 2;
  ec.sampleRate = RATE;
  if (const char* w = SDL_getenv("GM_AUDIO_WAV")) { ec.noDevice = MA_TRUE; wavPath = w; }
  else if (SDL_getenv("GM_SILENT")) return false;
  if (ma_engine_init(&ec, &engine) != MA_SUCCESS) { std::fprintf(stderr, "no audio device\n"); return false; }
  ok = true;
  for (const char* b : {"orchestra", "film", "chamber", "scherz", "acoustic", "brasil", "choir"}) Gen::preload(dir + "/banks/" + b + ".bank");
  return true;
}
void suspend(bool away) {
  if (!ok || !wavPath.empty()) return;
  if (away) ma_engine_stop(&engine); else ma_engine_start(&engine);
}
void shutdown() {
  if (!ok) return;
  if (!wavPath.empty()) writeWav();
  ma_engine_stop(&engine);
  loops.clear();
  pools.clear();
  decks[0].stop(); decks[1].stop(); extra.stop(); five.reset(); leaving.reset();
  ma_engine_uninit(&engine);
  ok = false;
}
}  // namespace A
