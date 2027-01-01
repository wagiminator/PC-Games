// NOTHING ON TONIGHT: a programme – the panorama, the remote control, and everything that can be shot out of it
#pragma once
#include <cmath>
#include <deque>
#include <map>
#include <string>
#include <vector>
#include "game.h"
#include "input.h"

namespace NT {
constexpr float WORLD = 2880, LENGTH = 90;
struct Act {                                                  // one thing in the picture; plain values, so that a tape of them can run backwards
  int kind = 0, type = 0, st = 0, hp = 1, dir = -1, id = 0, mult = 0;
  float x = 0, y = 0, vx = 0, vy = 0, s = 1, t = 0, wait = 0, rot = 0, spin = 0, age = 0, a = 0, depth = 0;
  bool dead = false;
};
struct Pose { std::string img; float k = 1; bool flip = false, stand = true; float rot = 0, sx = 1, sy = 1, dy = 0, alpha = 1; };   // k: logical pixels per pixel of the picture
struct Bit { float x, y, vx, vy, life, max, size, g; BLRgba32 c; int shape; float rot, spin; };   // shape 0 dot, 1 piano key, 2 thread, 3 paper, 4 drop, 5 puff
struct Pop { float x, y, t; std::string s; const char* col; float size; };
enum Power { MUTE = 0, REWIND, WORDS, FORWARD, INSET, POWERS, NONE = -1 };
constexpr float INX = 846, INY = 104, INW = 390;              // where the picture in the picture sits

struct Show : State {
  int ch; const char *loud, *calm, *silent, *tune;
  std::vector<Act> acts; std::vector<Bit> bits; std::vector<Pop> pops; std::vector<std::string> words;
  std::deque<std::vector<Act>> tape;
  float cam = 800, left = LENGTH, now = 0, over = 0, slap = 0, kick = 0, shake = 0, wet = 0, opening = 0, card = 0, powerT = 0, wordT = 0, talk = 0, second = 0, botT = 0, beamT = 0, beamX = 0, beamY = 0, back = 0;
  float drift = 0, henT = 0, henY = 0; Show* host = nullptr;    // drift: the camera floats; host: this programme is only a picture inside another one
  Show* guest = nullptr; int henSide = 1, henAt = 0, other = 0;   // other: what the picture in the picture will show
  int shells = 6, power = NONE, nextId = 1, prio = 0, powers = 0; bool paused = false, beam = false; std::string line; std::map<std::string, float> spoken; float worth = 1;
  Show(int c, const char* t) : ch(c), tune(t) {}

  /* what a programme has to say for itself */
  virtual void begin() = 0;                                   // the first picture
  virtual void plan(float dt) = 0;                            // who comes when
  virtual void move(Act& a, float dt) = 0;
  virtual bool pose(const Act& a, Pose& p) = 0;
  virtual bool target(const Act& a) = 0;
  virtual void struck(Act& a, float x, float y) = 0;          // by the remote control or by a falling word
  virtual void bang(float x, float y, bool hit) {}            // a shot was heard here
  virtual bool scenery(float x, float y) { return false; }    // something of the picture itself was hit
  virtual bool dark() const { return false; }                 // the light is off
  virtual float gun() { return 1; }                           // worth of everything
  virtual int style() const { return 0; }                     // in which manner the picture is painted
  virtual void hud(Canvas& c) {}
  virtual bool steers() const { return true; }                // the player may look around
  virtual void visited() {}                                   // called after begin() when it is shown inside another programme
  virtual bool veil(float x, float y) { return false; }       // something hangs in front of everything there
  virtual void behind(Canvas& c) = 0;
  virtual void before(Canvas& c) {}
  virtual void front(Canvas& c) {}                            // over everything, still part of the scene
  virtual void finish() = 0;
  virtual const char* silentCard() = 0;
  virtual std::vector<std::string> script() = 0;              // what falls down as letters
  virtual float loudness() = 0;                               // 0 calm, 1 the big version of the music

  Act& add(int kind, float x, float y, float s);
  Act* find(int id);
  void stow(int type) { if (!host) carry.push_back(type); }
  void points(float x, float y, double v, const char* col = "#ffe27a");
  void note(const char* en, const char* de, bool secret = true);
  void smash(float x, float y);                               // something hit the glass, x and y on the screen
  void visit(Show* h, float at); void leave(); void world(Canvas& c); bool fire(float x, float y); void visitStep(float dt);
  void say(const std::string& who, int prio = 1);
  void fx(const char* name, float vol = 1, float x = -1e9f, float pitch = 1);
  void burst(float x, float y, int n, int shape, BLRgba32 c, float speed, float up = 200);
  void start(int p);
  bool seen(float x, float m = 0) const { return x > cam - m && x < cam + W + m; }
  bool rush() const { return std::fmod(LENGTH - left, 24.f) > 17; }   // mostly quiet, now and then a few crowded seconds
  float offscreen(float m) const;                             // a place nobody is looking at

  void enter(const Arg&) override; void input(double) override; void update(double) override; void scene(Canvas&) override; void draw(Canvas&) override;
  bool layered() const override { return true; }
 private:
  void shoot(float x, float y); void award(float x, float y, double v, const char* col); void reload(); bool hittable(const Act& a) { return a.kind == 98 || target(a); } bool look(const Act& a, Pose& p); void hen(float dt); void bot(float dt); void step(float dt); void act(Canvas& c, const Act& a); bool covers(const Act& a, float x, float y, float r); void hands(Canvas& c);
};
Show* makeSteppe(); Show* makeWeather(); Show* makeOpera(); Show* makeShop(); Show* makeArt(); Show* makeMoon(); Show* makeTrain(); Show* makeFinale();
extern Show* shows[CHANNELS];
enum { HEN = 98, WORD = 99 };
extern Show* onAir;
}  // namespace NT
