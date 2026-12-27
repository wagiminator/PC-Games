// TUDO BEM?: sound with miniaudio.
// Voices and effects are Ogg Vorbis files, the music is played live from scores (src/music). While somebody speaks, the band plays softly.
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

namespace A {
float musicVol = 0.6f, sfxVol = 0.7f, voiceVol = 1;
bool muted = false;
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
static float level = 1, duck = 1;
static void setBand() { if (ok) decks[deck].volume(muted ? 0 : musicVol * level * duck * 1.5f); }
void music(const std::string& name, float lv) {
  level = lv;
  if (name == piece) return;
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

/* ---------- voices ---------- */
// one file for every speaker with all lines one after the other; index.txt says where: speaker|text|start|length|slow start|slow length
struct Rec { double at = 0, len = 1, slowAt = 0, slowLen = 1; };
static std::map<std::string, Rec> recs;
struct Line { std::string who; double at, len; };
static std::deque<Line> queue;
static std::unique_ptr<Clip> voice;
struct Tape { std::string who; void* data; size_t size; };
static std::deque<Tape> tapes;                  // the speakers heard last stay in memory
static double voiceEnd = 0;
static std::string who_;
static const std::string nobody;
static void readIndex() {
  BLArray<uint8_t> a = loadBytes(dir + "/voice/index.txt");
  std::string s((const char*)a.data(), a.size()), l;
  for (size_t i = 0; i < s.size();) {
    size_t e = s.find('\n', i);
    if (e == std::string::npos) e = s.size();
    l = s.substr(i, e - i); i = e + 1;
    size_t p = l.find('|'), q = l.find('|', p + 1);
    if (p == std::string::npos || q == std::string::npos) continue;
    Rec r;
    if (std::sscanf(l.c_str() + q + 1, "%lf|%lf|%lf|%lf", &r.at, &r.len, &r.slowAt, &r.slowLen) == 4) recs[l.substr(0, q)] = r;
  }
}
static const Tape* tape(const std::string& who) {
  for (size_t i = 0; i < tapes.size(); i++) if (tapes[i].who == who) { std::swap(tapes[i], tapes.back()); return &tapes.back(); }
  Tape t{who, nullptr, 0};
  t.data = SDL_LoadFile((dir + "/voice/" + who + ".ogg").c_str(), &t.size);
  if (!t.data) { std::fprintf(stderr, "missing voice %s\n", who.c_str()); return nullptr; }
  if (tapes.size() >= 4) { SDL_free(tapes.front().data); tapes.pop_front(); }
  tapes.push_back(t);
  return &tapes.back();
}
static void next() {
  voice.reset();
  who_.clear();
  if (queue.empty()) return;
  Line l = queue.front();
  queue.pop_front();
  who_ = l.who;
  voiceEnd = clock + l.len + 0.12;
  if (!ok || muted) return;
  const Tape* t = tape(l.who);
  voice = std::make_unique<Clip>();
  if (!t || !voice->read(t->data, t->size)) { voice.reset(); return; }
  ma_uint32 rate = 24000;
  ma_data_source_get_data_format(&voice->dec, nullptr, nullptr, &rate, nullptr, 0);
  ma_sound_seek_to_pcm_frame(&voice->snd, (ma_uint64)(l.at * rate));
  ma_sound_set_volume(&voice->snd, voiceVol);
  ma_sound_set_stop_time_in_pcm_frames(&voice->snd, ma_engine_get_time_in_pcm_frames(&engine) + (ma_uint64)((l.len + 0.05) * RATE));
  ma_sound_start(&voice->snd);
}
// single words: speaker "vok"; the forms of the verb tables that are only needed there: speaker "verb", without the slow version
static std::map<std::string, Rec>::iterator find(const std::string& who, const std::string& text) {
  auto it = recs.find(who + "|" + text);
  return it == recs.end() && who == "vok" ? recs.find("verb|" + text) : it;
}
void sayNext(const std::string& who, const std::string& text, bool slow) {
  auto it = find(who, text);
  if (it == recs.end()) { std::fprintf(stderr, "no recording: %s|%s\n", who.c_str(), text.c_str()); return; }
  const Rec& r = it->second;
  slow &= r.slowLen > 0;
  queue.push_back({it->first.substr(0, it->first.find('|')), slow ? r.slowAt : r.at, slow ? r.slowLen : r.len});
  if (who_.empty()) next();
}
bool has(const std::string& who, const std::string& text) { return find(who, text) != recs.end(); }
bool hasSlow(const std::string& who, const std::string& text) { auto it = find(who, text); return it != recs.end() && it->second.slowLen > 0; }
void hush() { queue.clear(); voice.reset(); who_.clear(); }
void say(const std::string& who, const std::string& text, bool slow) { hush(); sayNext(who, text, slow); }
bool speaking() { return !who_.empty(); }
const std::string& speaker() { static const std::string word = "vok"; return who_.empty() ? nobody : who_ == "verb" ? word : who_; }

/* ---------- effects ---------- */
struct Pool { std::vector<std::unique_ptr<Clip>> v; size_t next = 0; bool bad = false; };
static std::map<std::string, Pool> pools;
void sfx(const std::string& name, float vol, float pan, float pitch) {
  if (!ok || muted || sfxVol <= 0) return;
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
  ma_sound_set_volume(&c->snd, U::clamp(vol, 0, 2) * sfxVol);
  ma_sound_set_pan(&c->snd, U::clamp(pan, -1, 1));
  ma_sound_set_pitch(&c->snd, pitch);
  ma_sound_start(&c->snd);
}

void setMusicVol(float v) { musicVol = v; Store::set("musicVol", (double)v); setBand(); }
void setSfxVol(float v) { sfxVol = v; Store::set("sfxVol", (double)v); }
void setVoiceVol(float v) { voiceVol = v; Store::set("voiceVol", (double)v); }
bool toggleMute() { muted = !muted; if (muted) voice.reset(); setBand(); return muted; }

void tick(float dt) {
  clock += dt;
  float want = who_.empty() ? 1 : 0.32f;
  duck += (want - duck) * std::min(1.f, dt * (want < duck ? 7 : 1.6f));
  setBand();
  if (!who_.empty()) {
    bool over = voice && ok && wavPath.empty() ? !ma_sound_is_playing(&voice->snd) || clock > voiceEnd + 1 : clock > voiceEnd;
    if (over) next();
  }
}

/* ---------- test hook: TB_AUDIO_WAV=file.wav renders the sound of a test run into a file ---------- */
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
  voiceVol = (float)Store::getNum("voiceVol", 1);
  readIndex();
  ma_engine_config ec = ma_engine_config_init();
  ec.channels = 2;
  ec.sampleRate = RATE;
  if (const char* w = SDL_getenv("TB_AUDIO_WAV")) { ec.noDevice = MA_TRUE; wavPath = w; }
  else if (SDL_getenv("TB_SILENT")) return false;
  if (ma_engine_init(&ec, &engine) != MA_SUCCESS) { std::fprintf(stderr, "no audio device\n"); return false; }
  ok = true;
  Gen::preload(dir + "/banks/brasil.bank");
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
  hush();
  for (auto& t : tapes) SDL_free(t.data);
  tapes.clear();
  pools.clear();
  decks[0].stop(); decks[1].stop();
  ma_engine_uninit(&engine);
  ok = false;
}
}  // namespace A
