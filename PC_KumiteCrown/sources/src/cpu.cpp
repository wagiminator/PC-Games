// KUMITE CROWN (native): the CPU opponent. It presses the same virtual buttons as a player (counterpart of cpu.js).
#include "game.h"

namespace KC {
struct Level { float react, block, aggro, aa, sp, combo, think; };
static const Level LEVELS[4] = {
  {24, 0.3f, 0.45f, 0.18f, 0.18f, 0.1f, 26},   // easy
  {15, 0.58f, 0.6f, 0.42f, 0.32f, 0.35f, 18},  // normal
  {9, 0.8f, 0.72f, 0.68f, 0.45f, 0.65f, 12},   // hard
  {6, 0.9f, 0.8f, 0.85f, 0.55f, 0.85f, 9},     // shadow boss
};

CtrlFn makeCPU(int level) {
  const Level L = LEVELS[(int)U::clamp((float)level, 0, 3)];
  struct St {
    int holdX = 0, holdY = 0, holdT = 0, think = 0, threatT = 0, cancel = 0;
    std::string threat;
    bool hasThreat = false, blockDecision = false, jumpProj = false, aaDecided = false, aa = false;
  };
  auto st = std::make_shared<St>();
  auto pick = [](std::vector<std::string> l) { return U::pick(l); };

  return [L, st, pick](Fighter& me) -> Ctrl {
    Ctrl out;
    Fight* F = me.fight;
    if (!F || F->phase != "fight") return out;
    Fighter& o = me.opp();
    float dist = std::fabs(o.x - me.x);
    int toward = o.x > me.x ? 1 : -1;  // absolute direction to the opponent
    auto setDir = [&](int rx, int ry) {  // rx: +1 forward, -1 back (relative)
      int ax = rx * toward;
      if (ax > 0) out.h.right = true;
      if (ax < 0) out.h.left = true;
      if (ry > 0) out.h.up = true;
      if (ry < 0) out.h.down = true;
    };
    auto plan = [&](int rx, int ry, int t) { st->holdX = rx; st->holdY = ry; st->holdT = t; };

    // ---------- defence: block what is coming ----------
    bool oAtk = o.state == "attack" || o.state == "special" || (o.state == "air" && o.airAtk) || o.state == "throw";
    const Projectile* proj = nullptr;
    int projIndex = -1;
    for (size_t i = 0; i < F->projectiles.size(); i++) {
      const Projectile& p = F->projectiles[i];
      float sv = p.vx > 0 ? 1.f : p.vx < 0 ? -1.f : 0.f;
      if (p.owner == &o && sv == toward * -1 && std::fabs(p.x - me.x) < 190) { proj = &p; projIndex = (int)i; break; }
    }
    std::string threat;
    bool hasThreat = false;
    if (oAtk && dist < 170) { threat = o.state + (o.move ? o.move->name : "") + (o.sp ? o.sp->which : "") + (o.airAtk ? "j" : ""); hasThreat = true; }
    else if (proj) { threat = "proj" + std::to_string(projIndex); hasThreat = true; }
    if (hasThreat != st->hasThreat || threat != st->threat) {
      st->threat = threat; st->hasThreat = hasThreat; st->threatT = 0;
      st->blockDecision = U::random() < L.block;
      st->jumpProj = proj && U::random() < L.aa * 0.6f && (me.id == "tora" || me.id == "ginga" || me.id == "mirae" || me.id == "xenth");
    }
    if (hasThreat) st->threatT++;
    bool canMove = me.canAct() || me.state == "blockstun";
    if (me.state == "blockstun") { setDir(-1, me.crouchBlock ? -1 : 0); return out; }
    if (!canMove) {
      if (st->cancel > 0 && --st->cancel <= 4 && me.state == "attack" && me.hits) { st->cancel = 0; out.cmd = pick({"s1", "s2"}); return out; }
      // in the air: attack on the way down when near
      if (me.state == "air" && !me.airAtk && me.vy > -1 && dist < 95 && U::random() < 0.5f + L.combo * 0.4f) {
        std::string b = pick({"hk", "hk", "hp", "lk"});
        out.pressed |= b == "hk" ? Input::HK : b == "hp" ? Input::HP : Input::LK;
      }
      return out;
    }
    if (hasThreat && st->threatT >= L.react * 0.5f && st->threatT < L.react * 0.5f + 40) {
      if (proj && st->jumpProj && std::fabs(proj->x - me.x) < 150 && std::fabs(proj->x - me.x) > 70) { setDir(1, 1); return out; }
      if (st->blockDecision) {
        bool low = false;
        if (o.move && o.move->level == "low") low = true;
        if (proj && proj->level == "low") low = true;
        if (o.state == "air") low = false;
        if (!low && !proj && o.state != "air" && U::random() < 0.15f) low = true;
        setDir(-1, low ? -1 : 0);
        return out;
      }
    }

    // ---------- anti-air ----------
    float ovs = o.vx > 0 ? 1.f : o.vx < 0 ? -1.f : 0.f;
    if (o.state == "air" && dist < 150 && dist > 20 && ovs == -toward && o.vy > -3) {
      if (!st->aaDecided) { st->aaDecided = true; st->aa = U::random() < L.aa; }
      if (st->aa && dist < 120) {
        if (me.id == "tora" || me.id == "ginga" || me.id == "mirae") out.cmd = "s2";
        else out.cmd = dist < 70 ? "hp" : "hk";
        st->aaDecided = false;
        return out;
      }
    } else st->aaDecided = false;

    // ---------- punish recovery ----------
    if (((o.state == "attack" && o.move && o.t > o.move->start + o.move->active) || o.state == "land" || (o.state == "getup" && o.t > 10) || o.state == "dizzy") &&
        dist < 95 && U::random() < L.combo) {
      out.cmd = o.state == "dizzy" ? pick({"hp", "hk", "s1"}) : dist < 60 ? pick({"hp", "s1", "throw"}) : pick({"hk", "chk", "s1"});
      if (out.cmd == "throw" && o.state != "dizzy" && o.state != "stand") out.cmd = "hp";
      return out;
    }

    // ---------- neutral game ----------
    if (st->holdT > 0) { st->holdT--; setDir(st->holdX, st->holdY); if (st->holdY > 0) st->holdT = 0; return out; }
    if (--st->think > 0) { setDir(st->holdX, st->holdY); return out; }
    st->think = (int)L.think + U::randi(0, 10);
    float r = U::random();
    const std::string& id = me.id;
    if (dist > 240) {
      if ((id == "tora" || id == "valka" || id == "mirae" || id == "frida" || id == "serafina" || id == "xenth") && r < L.sp * (id == "tora" || id == "mirae" ? 1.6f : 1.0f)) { out.cmd = "s1"; return out; }
      if (id == "batu" && dist < 330 && r < L.sp * 0.6f) { out.cmd = "s1"; return out; }
      if (r < 0.75f) plan(1, 0, U::randi(18, 40)); else if (r < 0.85f) plan(1, 1, 1); else plan(0, 0, 10);
    } else if (dist > 95) {
      if (r < L.aggro * 0.25f) { plan(1, 1, 1); return out; }  // jump in
      if (id == "ginga" && r < L.aggro * 0.25f + L.sp * 0.5f) { out.cmd = "s1"; return out; }
      if (id == "valka" && r < L.aggro * 0.25f + L.sp * 0.3f) { out.cmd = dist < 130 && U::random() < 0.4f ? "s2" : "s1"; return out; }
      if (id == "batu" && r < L.aggro * 0.25f + L.sp * 0.6f) { out.cmd = "s1"; return out; }
      if ((id == "tora" || id == "mirae") && dist > 160 && r < L.aggro * 0.25f + L.sp * 0.6f) { out.cmd = "s1"; return out; }
      if (id == "frida" && r < L.aggro * 0.25f + L.sp * 0.5f) { out.cmd = dist < 170 ? "s2" : "s1"; return out; }
      if (id == "serafina" && r < L.aggro * 0.25f + L.sp * 0.4f) { out.cmd = dist < 120 ? "s2" : "s1"; return out; }
      if (id == "xenth" && r < L.aggro * 0.25f + L.sp * 0.45f) { out.cmd = U::random() < 0.5f ? "s2" : "s1"; return out; }
      if (dist < 135 && r < 0.6f) { out.cmd = pick({"hk", "chk", "clk"}); return out; }
      if (r < 0.88f) plan(1, 0, U::randi(10, 26)); else plan(-1, 0, U::randi(8, 20));
    } else {
      if (id == "batu" && dist < 80 && r < L.sp * 1.4f) { out.cmd = "s2"; return out; }
      if (dist < 58 && r < 0.18f) { out.cmd = "throw"; return out; }
      if (r < L.aggro) {
        out.cmd = pick({"lp", "lk", "clk", "clp", "hp", "hk", "chk", "chp"});
        // chain the poke into a special now and then
        if (U::random() < L.combo * 0.5f && (out.cmd == "lp" || out.cmd == "lk" || out.cmd == "clk")) st->cancel = 8;
        return out;
      }
      if (r < L.aggro + 0.15f) plan(-1, 0, U::randi(10, 24));
      else if (r < L.aggro + 0.25f) plan(-1, -1, U::randi(10, 24));
      else plan(0, 0, U::randi(6, 14));
    }
    setDir(st->holdX, st->holdY);
    return out;
  };
}
}  // namespace KC
