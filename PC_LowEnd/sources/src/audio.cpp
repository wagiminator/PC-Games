// LOW END: sound with miniaudio.
// All sounds are Ogg Vorbis files. Songs and ambience are held in memory and decoded while they play. Effects are decoded once and played from small pools, so that the same sound can overlap itself.
#define STB_VORBIS_HEADER_ONLY
#include "stb_vorbis.c"   // miniaudio finds it and can then read Ogg Vorbis
#define MINIAUDIO_IMPLEMENTATION
#define MA_NO_GENERATION
#include "miniaudio.h"
#include "audio.h"
#include <SDL3/SDL.h>
#include <cmath>
#include <cstdio>
#include <map>
#include <memory>
#include <vector>
#include "core.h"
#include "store.h"
#include "band.h"
#include "bassin.h"
#include "audiofiles.h"
#include <atomic>

namespace A {
float musicVol = 0.75f, sfxVol = 0.8f;
bool muted = false;
static bool ok = false;
static std::string dir, wavPath;
static ma_engine engine;
static ma_resource_manager resMgr;
static std::vector<float> wavBuf;
static double wavAcc = 0;
static double clock = 0;
static std::map<std::string, double> lastSfx;
static const int RATE = 48000;
// what the listener hears lags behind the decoder: the device buffer (miniaudio's default period is 10 ms, 3 periods)
static const double LATENCY = 0.03;
// our own playback device: the engine (songs, sounds) and the band are mixed in its callback
static ma_device device;
static bool hasDevice = false;
static std::atomic<int64_t> frames{0};      // frames rendered so far
static std::atomic<int64_t> cbFrames{0};    // frames at the start of the last callback
static std::atomic<uint64_t> cbTicks{0};    // and its time (SDL ticks, ns)
static int latency = 0;                      // frames between rendering and hearing
static void renderAll(float* out, int n) {
  int64_t first = frames.load();
  cbFrames.store(first); cbTicks.store(SDL_GetTicksNS());
  ma_engine_read_pcm_frames(&engine, out, (ma_uint64)n, nullptr);
  BassIn::produce(n, first);
  Band::render(out, n, first);
  frames.store(first + n);
}
static void callback(ma_device*, void* out, const void*, ma_uint32 n) { renderAll((float*)out, (int)n); }
long long renderedFrames() { return frames.load(); }
int latencyFrames() { return latency; }
double nowFrame() {
  if (!hasDevice) return (double)frames.load();
  double dt = (SDL_GetTicksNS() - cbTicks.load()) / 1e9;
  return (double)cbFrames.load() + std::min(dt, 0.05) * RATE;
}
double heardFrame() { return nowFrame() - latency; }
bool realDevice() { return hasDevice; }

/* ---------- songs ---------- */
struct Song {
  std::unique_ptr<ma_sound> snd;
  std::string name;
  bool loop = false, paused = false, ended = false;
  double length = 0, est = 0, lastRaw = 0;
  int loops = 0;
};
static Song cur;
static std::vector<std::unique_ptr<ma_sound>> fading;  // songs and ambience fading out, freed when silent
static std::unique_ptr<ma_sound> ambs[3];
static std::string ambName[3];
static float ambVol[3] = {0, 0, 0};
static const std::string none;

// the file and the decoder of every song and ambience that exists; an effect has no entry here
struct Source { ma_decoder dec; void* data = nullptr; };
static std::map<ma_sound*, std::unique_ptr<Source>> sources;
static bool openMusic(const std::string& path, ma_sound* s) {
  auto src = std::make_unique<Source>();
  size_t size = 0;
  src->data = SDL_LoadFile(path.c_str(), &size);
  if (!src->data) return false;
  ma_decoder_config dc = ma_decoder_config_init_default();
  dc.encodingFormat = ma_encoding_format_vorbis;
  if (ma_decoder_init_memory(src->data, size, &dc, &src->dec) != MA_SUCCESS) { SDL_free(src->data); return false; }
  if (ma_sound_init_from_data_source(&engine, &src->dec, MA_SOUND_FLAG_NO_SPATIALIZATION | MA_SOUND_FLAG_NO_PITCH, nullptr, s) != MA_SUCCESS) {
    ma_decoder_uninit(&src->dec); SDL_free(src->data); return false;
  }
  sources[s] = std::move(src);
  return true;
}
static void freeSound(ma_sound* s) {
  ma_sound_uninit(s);
  auto it = sources.find(s);
  if (it == sources.end()) return;
  ma_decoder_uninit(&it->second->dec);
  SDL_free(it->second->data);
  sources.erase(it);
}

static double rawPos() {
  if (!cur.snd) return 0;
  ma_uint64 c = 0;
  ma_sound_get_cursor_in_pcm_frames(cur.snd.get(), &c);
  ma_uint32 sr = 0;
  ma_sound_get_data_format(cur.snd.get(), nullptr, nullptr, &sr, nullptr, 0);
  return sr ? (double)c / sr : 0;
}
static void retire(std::unique_ptr<ma_sound>& s, float fade) {
  if (!s) return;
  if (fade > 0 && ma_sound_is_playing(s.get())) {
    ma_sound_stop_with_fade_in_milliseconds(s.get(), (ma_uint64)(fade * 1000));
    fading.push_back(std::move(s));
  } else {
    freeSound(s.get());
    s.reset();
  }
}
void playSong(const std::string& name, float fade, bool loop, double from) {
  if (ok) retire(cur.snd, 0.5f);
  cur = Song();
  cur.name = name;
  cur.loop = loop;
  cur.est = from;
  cur.length = 1e9;
  if (!ok) return;
  auto s = std::make_unique<ma_sound>();
  std::string path = dir + "/music/" + name + ".ogg";
  if (!openMusic(path, s.get())) {
    std::fprintf(stderr, "missing song %s\n", path.c_str());
    return;
  }
  float len = 0;
  if (ma_sound_get_length_in_seconds(s.get(), &len) == MA_SUCCESS && len > 0) cur.length = len;
  ma_sound_set_looping(s.get(), loop);
  ma_sound_set_volume(s.get(), muted ? 0 : musicVol);
  if (from > 0) {
    ma_uint32 sr = 0;
    ma_sound_get_data_format(s.get(), nullptr, nullptr, &sr, nullptr, 0);
    ma_sound_seek_to_pcm_frame(s.get(), (ma_uint64)(from * sr));
  }
  if (fade > 0) ma_sound_set_fade_in_milliseconds(s.get(), 0, 1, (ma_uint64)(fade * 1000));
  ma_sound_start(s.get());
  cur.snd = std::move(s);
  cur.lastRaw = from;
}
void stopMusic(float fade) {
  if (ok) retire(cur.snd, fade);
  cur = Song();
}
void pauseSong(bool pause) {
  if (cur.paused == pause) return;
  cur.paused = pause;
  if (!ok || !cur.snd) return;
  if (pause) ma_sound_stop(cur.snd.get()); else ma_sound_start(cur.snd.get());
}
const std::string& song() { return cur.name.empty() ? none : cur.name; }
double songTime() { return cur.est; }
bool songEnded() { return cur.ended; }
double songLength() { return cur.length; }

/* ---------- effects ---------- */
struct Pool { std::vector<std::unique_ptr<ma_sound>> v; size_t next = 0; bool bad = false; };
static std::map<std::string, Pool> pools;
static ma_sound* voice(const std::string& name) {
  Pool& p = pools[name];
  if (p.bad) return nullptr;
  if (p.v.empty()) {
    auto s = std::make_unique<ma_sound>();
    std::string path = dir + "/sfx/" + name + ".ogg";
    if (ma_sound_init_from_file(&engine, path.c_str(), MA_SOUND_FLAG_DECODE | MA_SOUND_FLAG_NO_SPATIALIZATION, nullptr, nullptr, s.get()) != MA_SUCCESS) {
      std::fprintf(stderr, "missing sound %s\n", path.c_str());
      p.bad = true;
      return nullptr;
    }
    p.v.push_back(std::move(s));
  }
  // a free copy, or a new one (up to 4), or the oldest
  for (auto& s : p.v) if (!ma_sound_is_playing(s.get())) return s.get();
  if (p.v.size() < 4) {
    auto s = std::make_unique<ma_sound>();
    if (ma_sound_init_copy(&engine, p.v[0].get(), MA_SOUND_FLAG_NO_SPATIALIZATION, nullptr, s.get()) == MA_SUCCESS) {
      p.v.push_back(std::move(s));
      return p.v.back().get();
    }
  }
  p.next = (p.next + 1) % p.v.size();
  return p.v[p.next].get();
}
void sfx(const std::string& name, float vol, float pan, float pitch) {
  if (!ok || muted || sfxVol <= 0) return;
  auto it = lastSfx.find(name);
  if (it != lastSfx.end() && clock - it->second < 0.03) return;
  lastSfx[name] = clock;
  ma_sound* s = voice(name);
  if (!s) return;
  ma_sound_stop(s);
  ma_sound_seek_to_pcm_frame(s, 0);
  ma_sound_set_volume(s, U::clamp(vol, 0, 2) * sfxVol);
  ma_sound_set_pan(s, U::clamp(pan, -1, 1));
  ma_sound_set_pitch(s, pitch);
  ma_sound_start(s);
}
void ambience(const std::string& name, float vol) { ambience(0, name, vol); }
void ambience(int slot, const std::string& name, float vol) {
  if (slot < 0 || slot > 2) return;
  ambVol[slot] = vol;
  if (!ok) return;
  auto& a = ambs[slot];
  if (name == ambName[slot] && a) { ma_sound_set_volume(a.get(), muted ? 0 : vol * sfxVol); return; }
  retire(a, 1.5f);
  ambName[slot] = name;
  if (name.empty()) return;
  a = std::make_unique<ma_sound>();
  std::string path = dir + "/sfx/" + name + ".ogg";
  if (!openMusic(path, a.get())) { a.reset(); return; }
  ma_sound_set_looping(a.get(), MA_TRUE);
  ma_sound_set_volume(a.get(), muted ? 0 : vol * sfxVol);
  ma_sound_set_fade_in_milliseconds(a.get(), 0, 1, 1500);
  ma_sound_start(a.get());
}

void setMusicVol(float v) {
  musicVol = v;
  Store::set("musicVol", (double)v);
  if (ok && cur.snd && !muted) ma_sound_set_volume(cur.snd.get(), v);
}
void setSfxVol(float v) { sfxVol = v; Store::set("sfxVol", (double)v); }
bool toggleMute() {
  muted = !muted;
  if (ok && cur.snd) ma_sound_set_volume(cur.snd.get(), muted ? 0 : musicVol);
  for (int i = 0; i < 3; i++) if (ok && ambs[i]) ma_sound_set_volume(ambs[i].get(), muted ? 0 : ambVol[i] * sfxVol);
  return muted;
}

void tick(float dt) {
  clock += dt;
  // free what has faded out
  for (size_t i = 0; i < fading.size();) {
    if (!ma_sound_is_playing(fading[i].get())) { freeSound(fading[i].get()); fading.erase(fading.begin() + i); }
    else i++;
  }
  if (cur.name.empty() || cur.paused) return;
  if (!ok || !cur.snd) { cur.est += dt; return; }
  // the decoder position moves in steps of the device period; follow it smoothly with the game clock
  double raw = rawPos();
  if (cur.loop && raw < cur.lastRaw - 1) cur.loops++;
  cur.lastRaw = raw;
  double target = cur.loops * cur.length + raw - (hasDevice ? LATENCY : 0);
  cur.est += dt;
  double d = target - cur.est;
  if (std::fabs(d) > 0.06) cur.est = target;
  else cur.est += d * 0.08;
  if (!cur.loop && ma_sound_at_end(cur.snd.get())) cur.ended = true;
}

/* ---------- test hook: LE_AUDIO_WAV=file.wav renders the sound of a test run into a file ---------- */
void pump(float dt) {
  if (!ok || hasDevice) return;
  wavAcc += dt * RATE;
  ma_uint64 n = (ma_uint64)wavAcc;
  wavAcc -= n;
  static std::vector<float> scratch;
  scratch.assign(n * 2, 0.f);
  renderAll(scratch.data(), (int)n);
  if (!wavPath.empty()) wavBuf.insert(wavBuf.end(), scratch.begin(), scratch.end());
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

bool init(const std::string& dataDir, bool test) {
  dir = dataDir;
  musicVol = (float)Store::getNum("musicVol", 0.75);
  sfxVol = (float)Store::getNum("sfxVol", 0.8);
  ma_resource_manager_config rc = ma_resource_manager_config_init();
  rc.pVFS = audioFiles();
  rc.decodedFormat = ma_format_s16;
  rc.decodedChannels = 0;
  rc.decodedSampleRate = 0;
  rc.jobThreadCount = 1;
  if (ma_resource_manager_init(&rc, &resMgr) != MA_SUCCESS) { std::fprintf(stderr, "no audio resource manager\n"); return false; }
  ma_engine_config ec = ma_engine_config_init();
  ec.channels = 2;
  ec.sampleRate = RATE;
  ec.pResourceManager = &resMgr;
  if (const char* w = SDL_getenv("LE_AUDIO_WAV")) wavPath = w;
  ec.noDevice = MA_TRUE;   // we read the engine ourselves
  if (ma_engine_init(&ec, &engine) != MA_SUCCESS) { std::fprintf(stderr, "no audio engine\n"); ma_resource_manager_uninit(&resMgr); return false; }
  ok = true;
  if (!test) {
    ma_device_config dc = ma_device_config_init(ma_device_type_playback);
    dc.playback.format = ma_format_f32; dc.playback.channels = 2; dc.sampleRate = RATE;
    dc.periodSizeInFrames = 256; dc.periods = 3;
    dc.dataCallback = callback;
    if (ma_device_init(nullptr, &dc, &device) == MA_SUCCESS && ma_device_start(&device) == MA_SUCCESS) {
      hasDevice = true;
      latency = (int)(device.playback.internalPeriodSizeInFrames * device.playback.internalPeriods);
      if (latency <= 0) latency = 768;
    } else std::fprintf(stderr, "no audio device – running silent\n");
  }
  return true;
}
void shutdown() {
  if (!ok) return;
  if (!wavPath.empty()) writeWav();
  if (hasDevice) { ma_device_uninit(&device); hasDevice = false; }
  if (cur.snd) freeSound(cur.snd.get());
  cur = Song();
  for (auto& a : ambs) if (a) { freeSound(a.get()); a.reset(); }
  for (auto& s : fading) freeSound(s.get());
  fading.clear();
  for (auto& [k, p] : pools) for (auto& s : p.v) ma_sound_uninit(s.get());
  pools.clear();
  ma_engine_uninit(&engine);
  ma_resource_manager_uninit(&resMgr);
  ok = false;
}
}  // namespace A
