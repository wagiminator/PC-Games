// KUMITE CROWN (native): sound with miniaudio, played as the browser version plays its <audio> elements:
// one looping stream per music track, a small pool per effect (the oldest one restarts when all are busy),
// one channel for the announcer and one per fighter. The browser applies no compressor, so neither does this.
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
#include "game.h"
#include "store.h"
#include "audiofiles.h"

namespace Audio {
bool muted = false;
static bool ok = false;
static std::string dir, wavPath;
static ma_engine engine;
static ma_resource_manager resMgr;
static std::vector<float> wavBuf;
static double wavAcc = 0;

static float vol(int level) { return muted ? 0 : level / 10.f; }

/* ---------- effects: a pool of copies per effect, as the browser's pools of <audio> elements ---------- */
static const std::map<std::string, int> SFX = {{"lp", 4}, {"hp", 3}, {"lk", 4}, {"hk", 3}, {"swL", 4}, {"swH", 3}, {"block", 4}, {"fall", 2}, {"land", 2},
  {"jump", 2}, {"fire", 2}, {"phit", 2}, {"smash", 2}, {"spin", 2}, {"charge", 1}, {"grab", 2}, {"slam", 1}, {"ko", 1}, {"dizzy", 1}, {"tick", 1},
  {"cursor", 3}, {"select", 2}, {"cheer", 1}};
struct Snd { ma_sound s; bool live = false; ~Snd() { if (live) ma_sound_uninit(&s); } };
static std::map<std::string, std::unique_ptr<ma_sound>> proto;      // decoded once
static std::map<std::string, std::vector<std::unique_ptr<Snd>>> pools;
static std::map<std::string, std::unique_ptr<Snd>> voices;          // announcer and fighter lines
static Snd* annEl = nullptr;
static Snd* sideEl[2] = {nullptr, nullptr};

static bool loadProto(const std::string& key, const std::string& file) {
  auto s = std::make_unique<ma_sound>();
  std::string path = dir + "/snd/" + file + ".mp3";
  if (ma_sound_init_from_file(&engine, path.c_str(), MA_SOUND_FLAG_DECODE | MA_SOUND_FLAG_NO_SPATIALIZATION | MA_SOUND_FLAG_NO_PITCH, nullptr, nullptr, s.get()) != MA_SUCCESS) {
    std::fprintf(stderr, "missing sound %s\n", path.c_str());
    return false;
  }
  proto[key] = std::move(s);
  return true;
}
static std::unique_ptr<Snd> copyOf(const std::string& key) {
  auto it = proto.find(key);
  if (it == proto.end()) return nullptr;
  auto s = std::make_unique<Snd>();
  if (ma_sound_init_copy(&engine, it->second.get(), MA_SOUND_FLAG_NO_SPATIALIZATION | MA_SOUND_FLAG_NO_PITCH, nullptr, &s->s) != MA_SUCCESS) return nullptr;
  s->live = true;
  return s;
}
static void play(Snd* a, float v) {
  if (!a) return;
  ma_sound_seek_to_pcm_frame(&a->s, 0);
  ma_sound_set_volume(&a->s, U::clamp(v, 0, 1));
  ma_sound_start(&a->s);
}

void sfx(const std::string& name, float v) {
  if (!ok) return;
  auto it = pools.find(name);
  if (it == pools.end() || it->second.empty()) return;
  auto& p = it->second;
  Snd* a = nullptr;
  for (auto& x : p) if (!ma_sound_is_playing(&x->s)) { a = x.get(); break; }
  if (!a) { a = p[0].get(); std::rotate(p.begin(), p.begin() + 1, p.end()); }
  play(a, vol(KC::Settings.sfx) * v * 0.8f);
}

void voice(const std::string& name, int side) {
  if (!ok) return;
  auto it = voices.find(name);
  if (it == voices.end()) return;
  Snd* a = it->second.get();
  if (side < 0) {
    if (annEl && annEl != a) ma_sound_stop(&annEl->s);
    annEl = a;
    play(a, vol(KC::Settings.voice));
    return;
  }
  if (sideEl[side] && sideEl[side] != a) ma_sound_stop(&sideEl[side]->s);
  sideEl[side] = a;
  play(a, vol(KC::Settings.voice) * 0.9f);
}

/* ---------- music: one stream per track ---------- */
static std::unique_ptr<Snd> cur;
static std::string curName;
static float curK = 0.55f;
static void stopCur() { if (cur) { ma_sound_stop(&cur->s); cur.reset(); } curName.clear(); }
static void startTrack(const std::string& name, float k) {
  stopCur();
  auto s = std::make_unique<Snd>();
  std::string path = dir + "/snd/" + name + ".mp3";
  if (ma_sound_init_from_file(&engine, path.c_str(), MA_SOUND_FLAG_STREAM | MA_SOUND_FLAG_NO_SPATIALIZATION | MA_SOUND_FLAG_NO_PITCH, nullptr, nullptr, &s->s) != MA_SUCCESS) return;
  s->live = true;
  ma_sound_set_looping(&s->s, name != "mus_win");
  curK = k;
  ma_sound_set_volume(&s->s, vol(KC::Settings.music) * k);
  ma_sound_start(&s->s);
  cur = std::move(s);
  curName = name;
}
void music(const std::string& name) {
  if (!ok) return;
  if (curName == name && cur && ma_sound_is_playing(&cur->s)) return;
  startTrack(name, 0.55f);
}
void musicStop() { if (ok) stopCur(); }
void sfxMusic(const std::string& name) { if (ok) startTrack(name, 0.6f); }
void updateVolumes() { if (ok && cur) ma_sound_set_volume(&cur->s, vol(KC::Settings.music) * curK); }
void toggleMute() {
  muted = !muted;
  Store::setBool("muted", muted);
  updateVolumes();
  if (ok) ma_engine_set_volume(&engine, muted ? 0 : 1);
}

/* ---------- test hook: KC_AUDIO_WAV=file.wav renders the sound of a test run into a file ---------- */
void pump(float dt) {
  if (!ok || wavPath.empty()) return;
  wavAcc += dt * 48000;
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
  std::fwrite("RIFF", 1, 4, f); u32(36 + bytes); std::fwrite("WAVEfmt ", 1, 8, f); u32(16); u16(1); u16(2); u32(48000); u32(48000 * 4); u16(4); u16(16);
  std::fwrite("data", 1, 4, f); u32(bytes);
  for (float v : wavBuf) { int16_t x = (int16_t)std::lround(U::clamp(v, -1, 1) * 32767); std::fwrite(&x, 2, 1, f); }
  std::fclose(f);
}

bool init(const std::string& dataDir) {
  dir = dataDir;
  muted = Store::getBool("muted", false);
  // effects and voices stay decoded in their own format (16 bit, mono, 22-44 kHz)
  ma_resource_manager_config rc = ma_resource_manager_config_init();
  rc.pVFS = audioFiles();
  rc.decodedFormat = ma_format_s16;
  rc.decodedChannels = 0;
  rc.decodedSampleRate = 0;
  rc.jobThreadCount = 1;
  if (ma_resource_manager_init(&rc, &resMgr) != MA_SUCCESS) { std::fprintf(stderr, "no audio resource manager\n"); return false; }
  ma_engine_config ec = ma_engine_config_init();
  ec.channels = 2;
  ec.sampleRate = 48000;
  ec.pResourceManager = &resMgr;
  if (const char* w = SDL_getenv("KC_AUDIO_WAV")) { ec.noDevice = MA_TRUE; wavPath = w; }
  if (ma_engine_init(&ec, &engine) != MA_SUCCESS) { std::fprintf(stderr, "no audio device\n"); return false; }
  ok = true;
  if (muted) ma_engine_set_volume(&engine, 0);
  for (auto& [name, n] : SFX) {
    if (!loadProto("sfx_" + name, "sfx_" + name)) continue;
    for (int i = 0; i < n; i++) if (auto s = copyOf("sfx_" + name)) pools[name].push_back(std::move(s));
  }
  std::vector<std::string> ann = {"round1", "round2", "round3", "final", "fight", "ko", "perfect", "youwin", "youlose", "timeover", "draw", "title",
                                  "choose", "gameover", "continue", "shadow", "champion", "doubleko"};
  for (auto& r : KC::ROSTER) ann.push_back(r.id);
  for (auto& a : ann) if (loadProto("ann_" + a, "ann_" + a)) voices["ann_" + a] = copyOf("ann_" + a);
  for (auto& r : KC::ROSTER)
    for (const char* v : {"atk", "heavy", "hurt", "ko", "s1", "s2", "win"}) {
      std::string k = r.id + "_" + v;
      if (loadProto(k, k)) voices[k] = copyOf(k);
    }
  return true;
}

void shutdown() {
  if (!ok) return;
  if (!wavPath.empty()) writeWav();
  cur.reset();
  pools.clear();
  voices.clear();
  for (auto& [k, p] : proto) ma_sound_uninit(p.get());
  proto.clear();
  ma_engine_uninit(&engine);
  ma_resource_manager_uninit(&resMgr);
  ok = false;
}
}  // namespace Audio
