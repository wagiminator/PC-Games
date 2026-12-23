// KUMITE CROWN (native): one fighter – input reading, motion commands, state machine, moves, boxes and drawing
// (counterpart of fighter.js)
#include <regex>
#include "audio.h"
#include "game.h"

namespace KC {
namespace A = Audio;
static const float GRAV = 0.46f;
static const unsigned FIRE = Input::LP | Input::HP | Input::LK | Input::HK;

Fighter::Fighter(const Def* d, int side_, const std::string& pal) : def(d), id(d->id), palette(pal), side(side_) {
  fr = &Assets::frames[d->id];
  img = &Assets::img(d->id + pal);
  maxHp = d->hp;
  reset(side == 0 ? 380 : 620);
}

void Fighter::reset(float x0) {
  x = x0; y = GROUND; vx = 0; vy = 0;
  face = side == 0 ? 1 : -1;
  hp = (float)maxHp; shownHp = (float)maxHp; redHp = (float)maxHp;
  state = "intro"; t = 0; frame = "idle0"; spinFlip = false;
  move.reset(); sp.reset(); hitDone = 0; hits = 0;
  hitstop = 0; stunT = 0; invuln = 0; armor = 0;
  stun = 0; dizzyT = 0; flash = 0; combo = 0; comboShow = 0;
  crouchBlock = false; grabbed = nullptr; holder = nullptr;
  koed = false; airAtk.reset();
  rot = 0; alpha = 1;
  hist.clear();
}

Fighter& Fighter::opp() { return *fight->f[1 - side]; }

/* ---------- input ---------- */
void Fighter::readInput() {
  Ctrl raw = ctrl ? ctrl(*this) : Ctrl();
  const auto& h = raw.h;
  bool fwd = face > 0 ? h.right : h.left;
  bool bk = face > 0 ? h.left : h.right;
  int dx = fwd && !bk ? 1 : bk && !fwd ? -1 : 0;
  int dy = h.up ? 1 : h.down ? -1 : 0;
  int num = 5 + dx + dy * 3;
  hist.push_back(num);
  if (hist.size() > 32) hist.erase(hist.begin());
  in.dx = dx; in.dy = dy; in.num = num; in.held = raw.held; in.pressed = raw.pressed; in.cmd = raw.cmd;
}
// quarter circle forward: 2 -> 3 -> 6 within the last 20 ticks
bool Fighter::qcf() const {
  int n = (int)hist.size(), k = 0;
  for (int i = n - 1; i >= std::max(0, n - 20) && k < 3; i--) {
    int v = hist[i];
    if (k == 0 && (v == 6 || v == 9)) k = 1;
    else if (k == 1 && v == 3) k = 2;
    else if (k == 2 && (v == 2 || v == 1)) k = 3;
  }
  return k == 3;
}
const char* Fighter::pressedAny(unsigned mask) const {
  static const std::pair<unsigned, const char*> B[] = {{Input::LP, "lp"}, {Input::HP, "hp"}, {Input::LK, "lk"}, {Input::HK, "hk"}};
  for (auto& [b, name] : B) if ((mask & b) && (in.pressed & b)) return name;
  return nullptr;
}

/* ---------- state helpers ---------- */
void Fighter::set(const std::string& st, const std::string& f) {
  state = st; t = 0; alpha = 1;
  if (!f.empty()) frame = f;
  spinFlip = false;
}
void Fighter::faceOpp() {
  Fighter& o = opp();
  if (std::fabs(o.x - x) > 4) face = o.x > x ? 1 : -1;
}
void Fighter::voice(const std::string& kind, float chance) {
  if (U::random() < chance) A::voice(id + "_" + kind, side);
}

/* ---------- one tick ---------- */
void Fighter::update() {
  if (flash > 0) flash--;
  if (comboShow > 0) comboShow--;
  if (hitstop > 0) { hitstop--; return; }
  t++;
  if (invuln > 0) invuln--;
  if (stun > 0 && state != "dizzy") stun = std::max(0.f, stun - 0.12f);
  readInput();
  Fight* F = fight;
  bool live = F->phase == "fight";
  const std::string S = state;

  if (S == "intro" || S == "wait") { idleAnim(); return; }
  if (S == "win") { frame = t < 20 ? "idle1" : "win"; return; }
  if (S == "lose") { frame = "hit"; return; }

  if (S == "stand" || S == "walk" || S == "crouch" || S == "land") {
    if (grounded() && S != "land") faceOpp();
    if (S == "land") { frame = "crouch"; if (t >= 4) set("stand"); else return; }
    if (live && tryActions()) return;
    int dx = in.dx, dy = in.dy;
    if (!live) { vx = 0; idleAnim(); return; }
    if (dy > 0) { set("prejump", "crouch"); jdir = dx; return; }
    if (dy < 0) { state = "crouch"; frame = "crouch"; vx = 0; return; }
    if (dx != 0) {
      state = "walk";
      float spd = dx > 0 ? def->walk : -def->back;
      vx = spd * face;
      static const char* FWD[4] = {"walk0", "idle0", "walk1", "idle1"};
      static const char* BWD[4] = {"walk1", "idle0", "walk0", "idle1"};
      frame = (dx > 0 ? FWD : BWD)[(F->tick / 9) % 4];
      return;
    }
    state = "stand"; vx = 0; idleAnim();
    return;
  }
  if (S == "prejump") {
    frame = "crouch";
    if (t >= 4) {
      vy = def->jumpV; vx = jdir * def->jumpX * face;
      set("air", "jump"); airAtk.reset(); jflip = jdir != 0;
      A::sfx("jump", 0.5f);
    }
    return;
  }
  if (S == "air") { airTick(live); return; }
  if (S == "attack") { attackTick(); return; }
  if (S == "special") { specialTick(); return; }
  if (S == "throw") { throwTick(); return; }
  if (S == "hitstun" || S == "blockstun") {
    frame = S == "hitstun" ? "hit" : (crouchBlock ? "cblock" : "block");
    if (S == "hitstun" && crouchHit) frame = "crouch";
    vx *= 0.86f;
    if (t >= stunT) {
      if (S == "hitstun" && stun >= 100) { startDizzy(); return; }
      set(in.dy < 0 ? "crouch" : "stand");
    }
    return;
  }
  if (S == "fall") { fallTick(); return; }
  if (S == "down") {
    frame = "ko"; vx *= 0.8f;
    if (koed) return;
    if (t >= 38) { set("getup", "crouch"); invuln = 18; }
    return;
  }
  if (S == "getup") { frame = t < 8 ? "crouch" : "idle1"; if (t >= 14) { set("stand"); faceOpp(); } return; }
  if (S == "dizzy") {
    frame = (t / 16) % 2 ? "hit" : "idle1";
    if (in.pressed) dizzyT -= 6;
    if (in.dx != lastDx) { dizzyT -= 3; lastDx = in.dx; }
    if (--dizzyT <= 0) { stun = 0; set("stand"); }
    return;
  }
  if (S == "thrown") { frame = thrownFrame.empty() ? "hit" : thrownFrame; return; }
}

void Fighter::idleAnim() { frame = ((fight ? fight->tick : 0) / 16 + side) % 2 ? "idle1" : "idle0"; }

static bool isNormalCmd(const std::string& c) {
  static const std::regex re("^(c?)(lp|hp|lk|hk)$");
  return !c.empty() && std::regex_match(c, re);
}

bool Fighter::tryActions() {
  unsigned p = in.pressed;
  const std::string& cmd = in.cmd;
  const char* punch = pressedAny(Input::LP | Input::HP);
  const char* kick = pressedAny(Input::LK | Input::HK);
  // special moves
  if (cmd == "s1" || (p & Input::S1) || (punch && qcf())) { if (startSpecial("s1")) return true; }
  if (cmd == "s2" || (p & Input::S2) || (kick && qcf())) { if (startSpecial("s2")) return true; }
  // throw: towards or away + heavy punch, close to a grounded opponent
  Fighter& o = opp();
  if (((p & Input::HP) || cmd == "throw") && (in.dx != 0 || cmd == "throw") && in.dy >= 0 && std::fabs(o.x - x) < 62 + (def->push - 38) / 2 &&
      o.grounded() && o.throwable()) { startThrow(in.dx < 0 && cmd != "throw"); return true; }
  std::string stripped = cmd.size() && cmd[0] == 'c' ? cmd.substr(1) : cmd;
  bool cmdFire = stripped == "lp" || stripped == "hp" || stripped == "lk" || stripped == "hk";
  const char* b = !cmd.empty() && cmdFire ? nullptr : pressedAny(FIRE);
  std::string mvn = b ? b : "";
  if (isNormalCmd(cmd)) mvn = cmd;
  else if (b && in.dy < 0) mvn = std::string("c") + b;
  if (!mvn.empty()) { startAttack(mvn); return true; }
  return false;
}
bool Fighter::throwable() const {
  return (state == "stand" || state == "walk" || state == "crouch" || (state == "attack" && move && !move->air)) && invuln <= 0 && !koed;
}

/* ---------- normal attacks ---------- */
void Fighter::startAttack(const std::string& name) {
  const Move& m = NORMALS.at(name);
  move = m; move->name = name;
  hitDone = 0; hits = 0;
  set("attack", m.pre);
  vx = 0;
  A::sfx(m.whiff, 0.8f);
  if (name == "hp" || name == "hk" || name == "chk") voice("heavy", m.voice); else voice("atk", m.voice);
}
void Fighter::attackTick() {
  const Move& m = *move;
  int a0 = m.start, a1 = m.start + m.active, end = a1 + m.rec;
  if (t <= a0) frame = m.pre;
  else if (t <= a1 + m.rec / 3) frame = m.frame;
  else frame = m.pre;
  vx *= 0.8f;
  // cancel a normal into a special when it connected
  if (m.cancel && hits > 0 && t > a0) {
    const char* punch = pressedAny(Input::LP | Input::HP);
    const char* kick = pressedAny(Input::LK | Input::HK);
    if (((in.pressed & Input::S1) || in.cmd == "s1" || (punch && qcf())) && startSpecial("s1")) return;
    if (((in.pressed & Input::S2) || in.cmd == "s2" || (kick && qcf())) && startSpecial("s2")) return;
  }
  if (t >= end) set(m.crouch ? "crouch" : "stand", m.crouch ? "crouch" : "idle0");
}
// the world hit box of the current attack (valid = false when there is none)
Box Fighter::activeBox() {
  if (state == "attack" || (state == "air" && airAtk)) {
    const Move& m = state == "air" ? *airAtk : *move;
    int tt = state == "air" ? t - airAtkT : t;
    if (tt <= m.start || tt > m.start + m.active || hitDone) return Box();
    Box b = boxAtFront(m.frame, m.reach, m.shortv);
    b.m = m;
    return b;
  }
  if (state == "special" && sp && sp->box.valid && !hitstop) return sp->box;
  return Box();
}
Box Fighter::boxAtFront(const std::string& frameName, float reach, float shortv) {
  const Frame& f = fr->at(frameName);
  float fx = f.front[0] - shortv, fy = (float)f.front[1];
  float w = 34 + reach, h = 26;
  float x0 = x + face * (fx + reach) - (face > 0 ? w - 6 : 6);
  Box b{x0, y + fy - h / 2, w, h, Move(), true};
  return b;
}
Box Fighter::hurtBox() {
  // knocked-down fighters cannot be juggled
  if (state == "down" || state == "fall" || koed || state == "thrown" || state == "intro") return Box();
  auto it = fr->find(frame);
  if (it == fr->end()) return Box();
  const Frame& f = it->second;
  float x0 = (float)f.box[0], y0 = (float)f.box[1], x1 = (float)f.box[2], y1 = (float)f.box[3];
  // keep extended limbs hittable but trim the outer silhouette
  x0 += 10; x1 -= 10; y0 += 8;
  if (x1 - x0 < 30) { float c = (x0 + x1) / 2; x0 = c - 15; x1 = c + 15; }
  float ax = face > 0 ? x + x0 : x - x1;
  Box b{ax, y + y0, x1 - x0, y1 - y0, Move(), true};
  return b;
}

/* ---------- jumping ---------- */
void Fighter::airTick(bool live) {
  vy += GRAV;
  y += vy;
  if (live && !airAtk) {
    std::string b = pressedAny(FIRE) ? pressedAny(FIRE) : "";
    if (b.empty() && !in.cmd.empty() && in.cmd[0] == 'j') b = in.cmd.substr(1);
    if (!b.empty()) {
      auto it = NORMALS.find("j" + b);
      if (it != NORMALS.end()) {
        airAtk = it->second; airAtk->name = "j" + b; airAtkT = t; hitDone = 0; hits = 0;
        A::sfx(airAtk->whiff, 0.7f); voice(b[0] == 'h' ? "heavy" : "atk", airAtk->voice);
      }
    }
  }
  if (airAtk) {
    int dt = t - airAtkT;
    frame = dt <= airAtk->start ? "jump" : airAtk->frame;
    rot = 0;
  } else {
    frame = "jump";
    // forward and backward jumps roll once in the middle of the arc
    if (jflip && std::fabs(vy) < 6.5f) { float sgn = vx * face; rot += 0.32f * (sgn > 0 ? 1 : sgn < 0 ? -1 : 1); }
    else if (vy > 6.5f) rot = 0;
  }
  if (y >= GROUND) {
    y = GROUND; vy = 0; vx = 0; rot = 0;
    airAtk.reset();
    set("land", "crouch");
    fight->dust(x, 0.6f);
    A::sfx("land", 0.5f);
  }
}

/* ---------- throws ---------- */
void Fighter::startThrow(bool backwards) {
  Fighter& o = opp();
  set("throw", "grab");
  grabbed = &o; o.holder = this;
  o.set("thrown"); o.thrownFrame = "hit"; o.vx = 0; o.vy = 0;
  throwBack = backwards;
  voice("heavy", 1);
  A::sfx("grab");
}
void Fighter::throwTick() {
  Fighter* o = grabbed;
  vx = 0;
  if (t < 12) { frame = "grab"; if (o) { o->x = x + face * 44; o->y = GROUND; o->thrownFrame = "hit"; } return; }
  if (t < 20) {
    frame = "hp";
    float k = (t - 12) / 8.f;
    float dir = throwBack ? -1 : 1;
    if (o) { o->x = x + face * U::lerp(44, 30 * dir, k); o->y = GROUND - 70 * std::sin(k * U::PI * 0.8f); o->thrownFrame = "fall"; }
    return;
  }
  if (t == 20 && o) {
    float dir = throwBack ? -1 : 1;
    o->holder = nullptr; grabbed = nullptr;
    fight->applyDamage(this, o, std::round(120 * def->power), 14);
    o->face = (int)(-face * dir);
    o->set("fall", "fall"); o->vx = face * dir * 4.2f; o->vy = -5; o->y = std::min(o->y, GROUND - 30);
    fight->shake(4);
    A::sfx("hk");
    if (o->hp <= 0) fight->onKO(this, o);
  }
  frame = "hp";
  if (t >= 34) { set("stand"); faceOpp(); }
}

/* ---------- specials ---------- */
bool Fighter::startSpecial(const std::string& which) {
  const Special& s = which == "s1" ? def->s1 : def->s2;
  if (!grounded() && s.type != "flip") return false;
  if (s.type == "projectile" || s.type == "ground")
    for (auto& p : fight->projectiles) if (p.owner == this) return false;
  sp = Sp{s, which, Box(), false};
  hitDone = 0; hits = 0;
  set("special", "crouch");
  voice(which, 1);
  vx = 0;
  return true;
}
static Move boxMove(float dmg, float stun, int hs, int bs, float push, const char* level, bool kd, const char* sfx, float chip, float shake, float launch = 0, int multi = 0) {
  Move m;
  m.dmg = dmg; m.stun = stun; m.hs = hs; m.bs = bs; m.push = push; m.level = level; m.kd = kd; m.sfx = sfx; m.special = true; m.chip = chip; m.shake = shake;
  m.launch = launch; m.multi = multi;
  return m;
}
void Fighter::specialTick() {
  Sp& S = *sp;
  const Special& s = S.d;
  Fight* F = fight;
  int f = face;
  S.box = Box();
  const std::string& type = s.type;
  if (type == "projectile") {
    frame = t < s.charge ? "sp1a" : "sp1b";
    if (t == (int)s.charge) {
      const Frame& fr2 = fr->at("sp1b");
      Projectile p;
      p.type = s.fx; p.x = x + f * (fr2.front[0] + 6); p.y = y + fr2.front[1]; p.vx = f * s.speed; p.dmg = s.dmg; p.chip = s.chip; p.stun = s.stun; p.level = "mid";
      F->spawnProjectile(this, p);
      A::sfx("fire");
    }
    if (t >= s.charge + s.after) set("stand");
  } else if (type == "ground") {
    frame = t < s.charge ? "sp1a" : "sp1b";
    if (t == (int)s.charge) {
      Projectile p;
      p.type = s.fx; p.x = x + f * 56; p.y = GROUND - 2; p.vx = f * s.speed; p.dmg = s.dmg; p.chip = s.chip; p.stun = s.stun; p.level = "low"; p.ground = true;
      F->spawnProjectile(this, p);
      F->shake(5); F->dust(x + f * 40, 1.2f);
      A::sfx("smash");
    }
    if (t >= s.charge + s.after) set("stand");
  } else if (type == "rising") {
    if (t == 1) invuln = (int)s.invuln;
    if (t < 4) { frame = "crouch"; return; }
    if (t == 4) { vy = s.vy; vx = f * s.vx; A::sfx("swH"); }
    frame = "sp2";
    vy += GRAV; y += vy;
    if (vy < 1 && !hitDone) {
      const Frame& fr2 = fr->at("sp2");
      float x0 = f > 0 ? x - 12 : x - 40;
      S.box = Box{x0, y + fr2.box[1], 52, 70, boxMove(s.dmg, s.stun, 0, 16, 2, "mid", true, "hk", 2, 4, -7), true};
    }
    if (y >= GROUND && t > 6) {
      int rec = (int)s.rec;
      y = GROUND; vy = 0; vx = 0; sp.reset(); set("land", "crouch"); t = -rec; F->dust(x, 0.8f);
    }
  } else if (type == "spin") {
    frame = "sp2";
    spinFlip = (t / 5) % 2 == 1;
    vx = t < s.time ? f * s.vx : 0;
    if (t % 10 == 1) A::sfx("spin", 0.7f);
    int n = (int)std::floor(t / s.every);
    if (t < s.time && n < s.hits && hitDone <= n) {
      const Frame& fr2 = fr->at("sp2");
      const int* b = fr2.box;
      Move m = boxMove(s.dmg, s.stun, 14, 10, 1.6f, "mid", n == (int)s.hits - 1, "lp", 1, 0, 0, n + 1);
      S.box = Box{x - (b[2] - b[0]) / 2.f + 4, y + b[1] + 18, (float)(b[2] - b[0] - 8), 40, m, true};
    }
    if (t >= s.time + (s.rec ? s.rec : 12)) set("stand");
  } else if (type == "dashkick") {
    if (t < s.pre) { frame = "sp1a"; return; }
    frame = "sp1b";
    vx = t < s.pre + s.time * 0.7f ? f * s.vx : vx * 0.8f;
    if (t == (int)s.pre) A::sfx("swH");
    if (t > s.pre + 2 && t < s.pre + 14 && !hitDone) {
      Box bx = boxAtFront("sp1b", 6, 0);
      bx.m = boxMove(s.dmg, s.stun, 0, 16, 3, s.level.empty() ? "mid" : s.level.c_str(), true, "hk", 2, 3);
      if (s.level == "low") { bx.y = y - 34; bx.h = 34; }
      S.box = bx;
    }
    if (t >= s.pre + s.time + 10) set("stand");
  } else if (type == "flip") {
    if (t == 1) invuln = (int)s.invuln;
    if (t < 3) { frame = "sp1a"; return; }
    if (t == 3) { vy = s.vy; vx = f * s.vx; y = std::min(y, GROUND - 1); A::sfx("swH"); }
    frame = "sp2";
    vy += GRAV; y += vy;
    if (!hitDone && t > 5 && t < 30) {
      const int* b = fr->at("sp2").box;
      float w = (float)(b[2] - b[0]);
      S.box = Box{f > 0 ? x + b[0] + 10 : x - b[2] + 10, y + b[1], w - 20 + 14, 60, boxMove(s.dmg, s.stun, 0, 14, 2, "over", true, "hk", 2, 3, -6), true};
    }
    if (y >= GROUND && t > 6) { y = GROUND; vy = 0; vx = 0; int rec = (int)s.rec; set("land", "crouch"); t = -rec; F->dust(x, 0.8f); }
  } else if (type == "charge") {
    frame = "sp1a";
    if (t == 1) { armor = (int)s.armor; A::sfx("charge"); }
    vx = t < s.time ? f * s.vx : vx * 0.75f;
    if (t % 8 == 0 && t < s.time) F->dust(x - f * 20, 0.5f);
    if (t > 3 && t < s.time && !hitDone) {
      Box bx = boxAtFront("sp1a", 0, 6);
      bx.h = 60; bx.y -= 20;
      bx.m = boxMove(s.dmg, s.stun, 0, 16, 4, "mid", true, "hp", 2, 5);
      S.box = bx;
    }
    if (hitDone && t < s.time) t = (int)s.time;
    if (t >= s.time + 16) { armor = 0; set("stand"); }
  } else if (type == "teleport") {
    // fade out, reappear behind the opponent, slash
    Fighter& o = opp();
    if (t == 1) { invuln = 30; A::sfx("fire", 0.6f); }
    if (t < 12) { frame = "sp1a"; alpha = 1 - t / 12.f; return; }
    if (t == 12) {
      float sd = o.x >= x ? 1 : -1;
      float nx = o.x + sd * 58;
      float lo = F->cam.x + 30, hi = F->cam.x + W - 30;
      if (nx < lo || nx > hi) nx = o.x - sd * 58;  // no room behind: land in front
      x = U::clamp(nx, lo, hi);
      face = o.x > x ? 1 : -1;
    }
    if (t < 18) { frame = "sp2"; alpha = (t - 12) / 6.f; return; }
    alpha = 1;
    frame = "sp2";
    if (t == 18) A::sfx("swH");
    if (t >= 18 && t < 26 && !hitDone) {
      Box bx = boxAtFront("sp2", 8, 0);
      bx.h = 50; bx.y -= 10;
      bx.m = boxMove(s.dmg, s.stun, 22, 14, 3.5f, "mid", false, "hk", 2, 3);
      S.box = bx;
    }
    if (t >= 46) set("stand");
  } else if (type == "grab") {
    Fighter& o = opp();
    if (t == 1) { frame = "grab"; A::sfx("swL"); }
    if (t <= 5) { frame = "grab"; return; }
    if (t == 6 && !S.caught) {
      float d = std::fabs(o.x - x);
      if (d < s.range + (o.def->push - 38) / 2 && o.grounded() && o.throwable() && o.state != "hitstun" && o.state != "blockstun") {
        S.caught = true; grabbed = &o; o.holder = this; o.set("thrown"); o.thrownFrame = "hit";
        A::sfx("grab");
      }
    }
    if (!S.caught) { frame = "grab"; if (t >= 30) set("stand"); return; }
    if (t < 38) {
      frame = "sp1b"; o.thrownFrame = "fall";
      float k = std::min(1.f, (t - 6) / 14.f);
      o.x = x + f * U::lerp(40, 4, k); o.y = GROUND - U::lerp(10, 120, k);
      o.face = -f;
      if (t == 14) voice("heavy", 1);
    } else if (t == 38) {
      frame = "sp2";
      o.holder = nullptr; grabbed = nullptr;
      o.x = x + f * 56; o.y = GROUND;
      F->applyDamage(this, &o, std::round(s.dmg * 10 * def->power), s.stun);
      o.set("down", "ko"); o.vx = f * 1.5f;
      F->shake(9); F->dust(o.x, 2); F->flashScreen(4);
      A::sfx("slam"); A::sfx("hp");
      if (o.hp <= 0) F->onKO(this, &o);
    } else {
      frame = "sp2";
      if (t >= 64) { set("stand"); faceOpp(); }
    }
  }
}

/* ---------- getting hit ---------- */
void Fighter::fallTick() {
  frame = "fall";
  vy += GRAV * 0.9f; y += vy; vx *= 0.99f;
  if (y >= GROUND) {
    y = GROUND;
    if (vy > 3 && !bounced) { vy = -vy * 0.32f; bounced = true; fight->dust(x, 1.4f); A::sfx("fall"); fight->shake(3); return; }
    vy = 0; bounced = false;
    set("down", "ko");
    fight->dust(x, 1);
  }
}
void Fighter::startDizzy() {
  set("dizzy", "hit"); dizzyT = 150; stun = 0;
  A::sfx("dizzy");
}

/* ---------- drawing ---------- */
void Fighter::draw(Canvas& ctx, float camX, bool shadowOnly) {
  auto it = fr->find(frame);
  if (it == fr->end()) return;
  const Frame& f = it->second;
  float sx = std::round(x - camX), sy = std::round(y);
  if (shadowOnly) {
    float hgt = GROUND - y;
    float w = (def->push + 34) * std::max(0.4f, 1 - hgt / 260);
    ctx.fillStyle(BLRgba32(0, 0, 0, 84));
    ctx.beginPath(); ctx.ellipse(sx, GROUND + 1, w / 2, 5, 0, 0, U::TAU); ctx.fill();
    return;
  }
  int fc = face;
  if (spinFlip) fc = -fc;
  ctx.save();
  if (alpha < 1) ctx.globalAlpha(std::max(0.f, alpha));
  if (rot != 0 && frame == "jump") {
    float cy = sy - f.ay + f.h / 2.f;
    ctx.translate(sx, cy); ctx.rotate(rot * fc); ctx.scale(fc, 1);
    blit(ctx, f, (float)-f.ax, -f.h / 2.f);
  } else {
    ctx.translate(sx, sy); ctx.scale(fc, 1);
    float ox = 0;
    if ((state == "hitstun" && t < 6) || state == "dizzy") ox = (t % 2 ? 1 : -1) * (state == "dizzy" ? 0 : 2);
    blit(ctx, f, -f.ax + ox, (float)-f.ay);
  }
  ctx.restore();
  if (state == "dizzy") fight->drawStars(ctx, sx, sy - fr->at("idle0").ay - 4, t);
}
// the frame, every second tick of a hit flash as a white silhouette (source-atop with 85 % white)
void Fighter::blit(Canvas& ctx, const Frame& f, float dx, float dy) {
  if (flash > 0 && flash % 2 == 0) {
    static Img tint;
    if (tint.pw() < f.w || tint.ph() < f.h) { tint.img.create(std::max(320, f.w), std::max(320, f.h), BL_FORMAT_PRGB32); tint.w = (float)tint.pw(); tint.h = (float)tint.ph(); tint.pix = true; }
    BLContext c(tint.img);
    c.set_comp_op(BL_COMP_OP_SRC_COPY);
    c.fill_rect(BLRect(0, 0, f.w, f.h), BLRgba32(0));
    c.blit_image(BLPointI(0, 0), img->img, BLRectI(f.x, f.y, f.w, f.h));
    c.set_comp_op(BL_COMP_OP_SRC_ATOP);
    c.fill_rect(BLRect(0, 0, f.w, f.h), BLRgba32(255, 255, 255, 217));
    c.end();
    ctx.drawImage(tint, 0, 0, f.w, f.h, dx, dy, f.w, f.h);
  } else ctx.drawImage(*img, f.x, f.y, f.w, f.h, dx, dy, f.w, f.h);
}
}  // namespace KC
