// NOTHING ON TONIGHT: sound with miniaudio.
#define STB_VORBIS_HEADER_ONLY
#include "stb_vorbis.c"   // miniaudio finds it and can then read Ogg Vorbis
#define MINIAUDIO_IMPLEMENTATION
#define MA_NO_GENERATION
#include "miniaudio.h"
#include "audio.h"
#include <SDL3/SDL.h>
#include <cmath>
#include <cstdio>
#include <deque>
#include <map>
#include <memory>
#include <vector>
#include "canvas.h"
#include "core.h"
#include "music/miniaudio_source.h"
#include "store.h"
namespace NT { extern bool english; }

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

/* ---------- one tune in three versions that run side by side: only their volumes change ---------- */
static Gen::Music trio[3]; static float want[3] = {0, 0, 0}, now3[3] = {0, 0, 0}; static bool trioOn = false;
void band(const std::string& tune) {
  static std::string now; const bool on = !tune.empty(); if (!ok || tune == now) return; now = tune; trioOn = on;
  for (int i = 0; i < 3; i++) { now3[i] = want[i] = 0; if (!on) { trio[i].fadeOut(0.5f); continue; } std::string err; auto g = Gen::open(dir + "/music/" + tune + (i == 0 ? "_band" : i == 1 ? "_mouth" : "_hush") + ".orc", "", &err); if (!g) { std::fprintf(stderr, "music: %s\n", err.c_str()); continue; } trio[i].start(&engine, nullptr, std::move(g), 0, 0.01f); trio[i].volume(0); }
}
void mix(float band, float mouth, float hush) { want[0] = band; want[1] = mouth; want[2] = hush; }
static void mixing(float dt) { if (trioOn) for (int i = 0; i < 3; i++) { now3[i] += U::clamp(want[i] - now3[i], -dt * 9, dt * 9); trio[i].volume(muted ? 0 : musicVol * now3[i] * 1.5f); } }

/* ---------- effects ---------- */
struct Pool { std::vector<std::unique_ptr<Clip>> v; size_t next = 0; bool bad = false; };
static std::map<std::string, Pool> pools;
void sfx(const std::string& name, float vol, float pan, float pitch) {
  if (!ok || muted || quiet || sfxVol <= 0) return;
  auto it = lastSfx.find(name);
  if (it != lastSfx.end() && clock - it->second < 0.03) return;
  lastSfx[name] = clock;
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
void voice(const std::string& name) { if (!speaking.empty()) { auto it = pools.find(speaking); if (it != pools.end()) for (auto& c : it->second.v) ma_sound_stop(&c->snd); } speaking = std::string("../voice/") + (NT::english ? "en/" : "de/") + name; sfx(speaking, 2.8f); }

/* ---------- wind and rumble: sounds without end ---------- */
struct Loop { std::unique_ptr<Clip> clip; float want = 0, now = 0; bool bad = false; };
static std::map<std::string, Loop> loops;
void loop(const std::string& name, float vol) {
  Loop& l = loops[name]; l.want = vol; if (!ok || l.bad || l.clip || vol <= 0) return;
  l.clip = std::make_unique<Clip>(); if (!l.clip->open(dir + "/sfx/" + name + ".ogg")) { std::fprintf(stderr, "missing sound %s\n", name.c_str()); l.clip.reset(); l.bad = true; return; }
  ma_sound_set_looping(&l.clip->snd, MA_TRUE); ma_sound_set_volume(&l.clip->snd, 0); ma_sound_start(&l.clip->snd);
}
static void windAndSo(float dt) { for (auto& [n, l] : loops) { if (!l.clip) continue; l.now += U::clamp(l.want - l.now, -dt * 1.6f, dt * 1.6f); ma_sound_set_volume(&l.clip->snd, muted ? 0 : l.now * sfxVol); if (l.now <= 0 && l.want <= 0) l.clip.reset(); l.want = std::max(0.f, l.want - dt * 4); } }

void setMusicVol(float v) { musicVol = v; Store::set("musicVol", (double)v); setBand(); }
void setSfxVol(float v) { sfxVol = v; Store::set("sfxVol", (double)v); }
bool toggleMute() { muted = !muted; setBand(); return muted; }

void tick(float dt) {
  clock += dt;
  windAndSo(dt); mixing(dt);
}

/* ---------- test hook: NT_AUDIO_WAV=file.wav renders the sound of a test run into a file ---------- */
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
  if (const char* w = SDL_getenv("NT_AUDIO_WAV")) { ec.noDevice = MA_TRUE; wavPath = w; }
  else if (SDL_getenv("NT_SILENT")) return false;
  if (ma_engine_init(&ec, &engine) != MA_SUCCESS) { std::fprintf(stderr, "no audio device\n"); return false; }
  ok = true;
  for (const char* b : {"orchestra", "film", "chamber", "scherz"}) Gen::preload(dir + "/banks/" + b + ".bank");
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
  decks[0].stop(); decks[1].stop(); for (auto& d : trio) d.stop();
  ma_engine_uninit(&engine);
  ok = false;
}
}  // namespace A
