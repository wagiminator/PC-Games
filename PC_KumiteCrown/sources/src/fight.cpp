// KUMITE CROWN (native): one match – rounds, timer, hits and blocks, projectiles, effects, camera and HUD
// (counterpart of fight.js and the effect, projectile and health bar parts of draw.js)
#include <SDL3/SDL.h>
#include <algorithm>
#include "audio.h"
#include "game.h"

namespace KC {
namespace A = Audio;
static inline float jsRound(float v) { return std::floor(v + 0.5f); }

Fight::Fight(const FightOpts& opts) : o(opts) {
  f[0] = std::make_unique<Fighter>(o.def1, 0, o.pal1);
  f[1] = std::make_unique<Fighter>(o.def2, 1, o.pal2);
  f[0]->fight = this; f[1]->fight = this;
  f[0]->ctrl = o.ctrl1; f[1]->ctrl = o.ctrl2;
  stage = std::make_unique<Stage>(o.stage);
  toWin = o.toWin; timerOn = o.timer;
  score[0] = o.score[0]; score[1] = o.score[1];
  startRound();
  A::music(STAGES[o.stage].music);
}

/* ---------- round flow ---------- */
void Fight::startRound() {
  round++;
  phase = "intro"; pt = 0; time = 99; timeT = 0;
  Fighter &a = *f[0], &b = *f[1];
  a.reset(WORLD / 2 - 130); b.reset(WORLD / 2 + 130);
  a.set("intro"); b.set("intro");
  cam.x = (WORLD - W) / 2;
  projectiles.clear(); fx.clear(); texts.clear();
  winner = nullptr; loser = nullptr; slow = 0; perfect = false;
  roundDmg[0] = roundDmg[1] = 0;
}
void Fight::banner(const std::string& text, int t, float size, const std::string& color) { texts.push_back({text, t, t, 150, size, color}); }

void Fight::phaseTick() {
  pt++;
  const std::string P = phase;
  int t = pt;
  if (P == "intro") {
    if (t == 20) {
      bool last = f[0]->wins == toWin - 1 && f[1]->wins == toWin - 1;
      if (last) { banner("FINAL ROUND", 80); A::voice("ann_final"); }
      else { banner("ROUND " + std::to_string(round), 80); A::voice("ann_round" + std::to_string(std::min(3, round))); }
    }
    if (t == 112) { banner("FIGHT!", 46, 44, "#ff4b2b"); A::voice("ann_fight"); }
    if (t == 122) { phase = "fight"; for (auto& x : f) x->set("stand"); }
  } else if (P == "fight") {
    if (timerOn && ++timeT >= 60) {
      timeT = 0; time--;
      if (time <= 10 && time > 0) A::sfx("tick", 0.6f);
      if (time <= 0) timeOver();
    }
  } else if (P == "ko") {
    // slow motion, then wait until the loser is lying on the ground
    if (t > 40) slow = 0;
    bool down = !loser || loser->state == "down";
    if (down && !downAt) downAt = t;
    if (downAt && t - downAt == 50) declare();
    if (declared && t - declared == 170) endRound();
  } else if (P == "timeover") {
    if (t == 70) declare();
    if (declared && t - declared == 170) endRound();
  }
}
void Fight::timeOver() {
  phase = "timeover"; pt = 0;
  A::voice("ann_timeover"); banner("TIME OVER", 70, 34);
  Fighter &a = *f[0], &b = *f[1];
  float ra = a.hp / a.maxHp, rb = b.hp / b.maxHp;
  winner = ra > rb ? &a : rb > ra ? &b : nullptr;
  loser = winner ? &winner->opp() : nullptr;
}
void Fight::onKO(Fighter* att, Fighter* def, const float* attX) {
  if (phase != "fight") return;
  Fighter& other = def->opp();
  if (other.hp <= 0) { winner = nullptr; loser = nullptr; A::voice("ann_doubleko"); banner("DOUBLE K.O.", 90, 36, "#ff4b2b"); }
  else { winner = att; loser = def; A::voice("ann_ko"); banner("K.O.", 90, 56, "#ff3b2b"); }
  def->koed = true;
  def->voice("ko", 1);
  if (def->state != "down" && def->state != "thrown") { def->set("fall", "fall"); def->vy = -6.5f; def->vx = (def->x > (attX ? *attX : att->x) ? 1 : -1) * 3.f; }
  phase = "ko"; pt = 0; downAt = 0; declared = 0;
  slow = 1; flashScreen(10); shake(8);
  A::sfx("ko");
}
void Fight::declare() {
  declared = pt;
  Fighter* w = winner;
  if (!w) {
    // draw: both or nobody gets the round; on a time-over draw nobody does
    if (phase == "ko") { f[0]->wins++; f[1]->wins++; }
    banner("DRAW GAME", 120, 32); A::voice("ann_draw");
    for (auto& x : f) if (!x->koed) x->set("lose");
    return;
  }
  w->wins++;
  w->set("win");
  A::sfx("cheer", 0.7f);
  if (loser && !loser->koed) loser->set("lose");
  if (w->hp >= w->maxHp) { perfect = true; banner("PERFECT", 120, 40, "#7fe0ff"); A::voice("ann_perfect"); }
  // round bonus
  int side = w->side;
  long long vit = (long long)jsRound(w->hp / w->maxHp * 10000);
  score[side] += time * 100 + vit + (perfect ? 20000 : 0);
  bonusText = Bonus{side, 150, (long long)time * 100, vit, perfect};
  if (w->wins >= toWin) { w->voice("win", 1); A::musicStop(); A::sfxMusic("mus_win"); }
}
void Fight::endRound() {
  Fighter &a = *f[0], &b = *f[1];
  if (a.wins >= toWin || b.wins >= toWin || round >= 9) {
    int w = a.wins > b.wins ? 0 : b.wins > a.wins ? 1 : -1;
    phase = "over";
    if (o.onEnd) o.onEnd({w, {score[0], score[1]}});
    return;
  }
  startRound();
}

/* ---------- simulation ---------- */
void Fight::update() {
  if (paused) return;
  tick++;
  stage->update();
  if (slow && tick % 3 != 0) { updateFx(); return; }
  phaseTick();
  f[0]->update(); f[1]->update();
  for (auto& fp : f) {
    Fighter& x = *fp;
    if (x.hitstop > 0 || x.holder) continue;
    bool jumping = x.state == "air" || (x.state == "special" && x.sp && (x.sp->d.type == "rising" || x.sp->d.type == "flip")) || x.state == "fall";
    if (!jumping && x.y < GROUND && x.state != "thrown") x.y = std::min(GROUND, x.y + 6);
    x.x += x.vx;
  }
  separate();
  camera();
  if (phase == "fight" || phase == "ko") hits();
  updateProjectiles();
  updateFx();
  for (auto& fp : f) {
    Fighter& x = *fp;
    // the combo ends as soon as the fighter who is being hit can act again
    static const char* HELD[] = {"hitstun", "fall", "down", "thrown", "dizzy", "getup"};
    bool inCombo = false;
    for (const char* s : HELD) if (x.state == s) inCombo = true;
    if (!inCombo) x.combo = 0;
    // health bars drain smoothly
    x.shownHp += (x.hp - x.shownHp) * 0.35f;
    if (x.redHp > x.hp) x.redHp -= (x.state == "hitstun" || x.state == "fall") ? 0 : 6;
    if (x.redHp < x.hp) x.redHp = x.hp;
  }
}
void Fight::separate() {
  Fighter &a = *f[0], &b = *f[1];
  if (a.holder || b.holder) return;
  float need = (a.def->push + b.def->push) / 2;
  float dx = b.x - a.x;
  bool vert = std::fabs(a.y - b.y) < 110;
  if (vert && std::fabs(dx) < need && a.state != "down" && b.state != "down") {
    float push = (need - std::fabs(dx)) / 2;
    float s = dx == 0 ? (a.face > 0 ? 1.f : -1.f) : (dx > 0 ? 1.f : -1.f);
    a.x -= s * push; b.x += s * push;
  }
  // stay inside the screen and the stage
  for (auto& x : f) x->x = U::clamp(x->x, 26, WORLD - 26);
  float maxD = W - 56;
  float d = b.x - a.x;
  if (std::fabs(d) > maxD) {
    float over = (std::fabs(d) - maxD) / 2, s = d > 0 ? 1.f : -1.f;
    a.x += s * over; b.x -= s * over;
  }
}
void Fight::camera() {
  Fighter &a = *f[0], &b = *f[1];
  float target = U::clamp((a.x + b.x) / 2 - W / 2.f, 0, WORLD - W);
  cam.x += (target - cam.x) * 0.25f;
  for (auto& x : f) x->x = U::clamp(x->x, cam.x + 22, cam.x + W - 22);
}

static bool overlap(const Box& a, const Box& b) { return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h; }

void Fight::hits() {
  struct R { Fighter* att; Fighter* def; Box box; };
  std::vector<R> res;
  for (auto& fp : f) {
    Fighter& att = *fp;
    Box box = att.activeBox();
    if (!box.valid) continue;
    Fighter& def = att.opp();
    if (def.invuln > 0 || def.holder) continue;
    Box hb = def.hurtBox();
    if (!hb.valid) continue;
    if (overlap(box, hb)) res.push_back({&att, &def, box});
  }
  for (auto& r : res) resolve(r.att, r.def, r.box.m, &r.box);
}

bool Fight::canBlock(Fighter& d, const std::string& level) {
  if (!d.grounded() || d.koed) return false;
  if (!(d.state == "stand" || d.state == "walk" || d.state == "crouch" || d.state == "blockstun" || d.state == "land")) return false;
  if (d.in.dx != -1) return false;
  bool crouch = d.in.dy < 0;
  if (level == "low" && !crouch) return false;
  if (level == "over" && crouch) return false;
  return true;
}

void Fight::resolve(Fighter* att, Fighter* def, const Move& m, const Box* box, const Projectile* proj) {
  float ax = proj ? proj->x - proj->vx * 4 : att->x;
  float dir = def->x >= ax ? 1 : -1;
  Box hb = def->hurtBox();
  float cx = box && hb.valid ? (std::max(box->x, hb.x) + std::min(box->x + box->w, hb.x + hb.w)) / 2 : def->x;
  float cy = box ? box->y + box->h / 2 : def->y - 100;
  // (the browser version passes a stand-in object for a projectile, which then wins the round instead of its owner
  //  when it knocks out: the round is replayed and the score becomes NaN; here the owner wins)
  const float* kx = proj ? &ax : nullptr;
  if (!proj) {
    if (box) att->hitDone = m.multi ? m.multi : 1;
    if (att->sp) att->sp->box = Box();  // a special hits once per box
    att->hits++;
  }
  int bs = m.bs ? m.bs : 10, hs = m.hs ? m.hs : 14;
  float push = m.push ? m.push : 3;
  if (canBlock(*def, m.level)) {
    def->set("blockstun", def->in.dy < 0 ? "cblock" : "block");
    def->crouchBlock = def->in.dy < 0;
    def->stunT = bs;
    def->vx = dir * push;
    if (m.special && m.chip) applyDamage(att, def, m.chip * 10, 0, true);
    if (!proj) att->hitstop = 6;
    def->hitstop = 6;
    spark(cx, cy, "block");
    A::sfx("block");
    // pushed into the corner: the attacker slides back instead
    if (!proj && (def->x <= cam.x + 30 || def->x >= cam.x + W - 30)) att->vx = -dir * push * 0.8f;
    if (def->hp <= 0) onKO(att, def, kx);
    return;
  }
  if (def->armor > 0) {
    def->armor--;
    applyDamage(att, def, jsRound(m.dmg * 10 * att->def->power * 0.8f), 0);
    if (!proj) att->hitstop = 8;
    def->hitstop = 8; def->flash = 8;
    spark(cx, cy, "hit"); A::sfx(m.sfx.empty() ? "hp" : m.sfx);
    if (def->hp <= 0) onKO(att, def, kx);
    return;
  }
  static const float SCALE[] = {1, 1, 0.85f, 0.72f, 0.6f, 0.5f};
  float scale = SCALE[std::min(5, def->combo)];
  float dmg = std::max(10.f, jsRound(m.dmg * 10 * att->def->power * scale));
  def->combo++;
  if (def->combo >= 2 && !proj) { att->comboShow = 70; att->comboN = def->combo; }
  bool heavy = m.dmg >= 9;
  if (def->state == "dizzy") def->dizzyT = 0;
  applyDamage(att, def, dmg, m.stun);
  def->flash = 6;
  bool wasCrouch = def->state == "crouch" || (def->state == "attack" && def->move && def->move->crouch);
  if (def->holder) { def->holder->grabbed = nullptr; def->holder = nullptr; }
  if (!def->grounded() || m.kd || def->hp <= 0 || def->state == "fall") {
    def->set("fall", "fall");
    def->vy = m.launch ? m.launch : -5.2f; def->vx = dir * 2.4f; def->y = std::min(def->y, GROUND - 1);
    def->face = (int)-dir;
  } else {
    def->set("hitstun", wasCrouch ? "crouch" : "hit");
    def->crouchHit = wasCrouch;
    def->stunT = hs;
    def->vx = dir * push;
    if (!proj && (def->x <= cam.x + 30 || def->x >= cam.x + W - 30)) att->vx = -dir * push * 0.7f;
  }
  if (!proj) att->hitstop = heavy ? 10 : 7;
  def->hitstop = heavy ? 10 : 7;
  spark(cx, cy, heavy ? "big" : "hit");
  A::sfx(m.sfx.empty() ? "lp" : m.sfx);
  def->voice("hurt", heavy ? 0.55f : 0.2f);
  if (m.shake) shake(m.shake);
  if (def->hp <= 0) onKO(att, def, kx);
}
void Fight::applyDamage(Fighter* att, Fighter* def, float dmg, float stun, bool chip) {
  def->hp = std::max(chip ? 1.f : 0.f, def->hp - dmg);
  if (chip && def->hp <= 1 && dmg > 0) def->hp = 0;
  def->stun += stun;
  score[att->side] += (long long)(dmg * 10);
  roundDmg[def->side] += dmg;
}

/* ---------- projectiles ---------- */
void Fight::spawnProjectile(Fighter* owner, Projectile p) {
  p.owner = owner; p.t = 0; p.w = p.ground ? 56.f : 44.f; p.h = p.ground ? 40.f : 30.f; p.dead = false;
  projectiles.push_back(p);
}
void Fight::updateProjectiles() {
  auto& ps = projectiles;
  for (auto& p : ps) {
    if (p.owner->hitstop > 0 && p.t < 2) continue;
    p.t++; p.x += p.vx;
    if (p.ground && p.t % 6 == 0) dust(p.x, 0.5f, "#cfe8ff");
    if (p.x < cam.x - 80 || p.x > cam.x + W + 80) p.dead = true;
  }
  // two projectiles cancel each other out
  for (size_t i = 0; i < ps.size(); i++)
    for (size_t j = i + 1; j < ps.size(); j++) {
      Projectile &a = ps[i], &b = ps[j];
      if (a.owner != b.owner && !a.dead && !b.dead && std::fabs(a.x - b.x) < (a.w + b.w) / 2 && std::fabs(a.y - b.y) < 40) {
        a.dead = b.dead = true; spark((a.x + b.x) / 2, (a.y + b.y) / 2, "fire"); A::sfx("phit");
      }
    }
  for (size_t i = 0; i < ps.size(); i++) {
    Projectile p = ps[i];
    if (p.dead) continue;
    Fighter& d = p.owner->opp();
    if (d.invuln > 0 || d.holder) continue;
    Box hb = d.hurtBox();
    if (!hb.valid) continue;
    Box box{p.x - p.w / 2, p.y - p.h / 2, p.w, p.h, Move(), true};
    if (p.ground) box.y = GROUND - p.h;
    if (overlap(box, hb)) {
      ps[i].dead = true;
      Move m;
      m.dmg = p.dmg; m.stun = p.stun; m.hs = 18; m.bs = 14; m.push = 3.2f; m.level = p.level; m.sfx = "phit"; m.special = true; m.chip = p.chip; m.shake = 3;
      m.kd = p.ground;
      resolve(p.owner, &d, m, &box, &p);
      spark(p.x, p.y, "fire");
    }
  }
  ps.erase(std::remove_if(ps.begin(), ps.end(), [](const Projectile& p) { return p.dead; }), ps.end());
}

/* ---------- effects ---------- */
void Fight::spark(float x, float y, const std::string& kind) {
  Effect e; e.type = "spark"; e.x = x; e.y = y; e.life = kind == "big" ? 14 : 10; e.kind = kind; e.rot = U::random() * 6;
  fx.push_back(e);
}
void Fight::dust(float x, float s, const std::string& color) {
  for (int i = 0; i < 5 * s; i++) {
    Effect e; e.type = "dust";
    e.x = x + U::rand(-14, 14) * s; e.y = GROUND - U::rand(0, 6); e.vx = U::rand(-1, 1) * s; e.vy = -U::rand(0.2f, 1.1f);
    e.life = U::randi(18, 30); e.r = U::rand(3, 6) * s; e.color = color.empty() ? stage->dustColor : color;
    fx.push_back(e);
  }
}
void Fight::shake(float a) { shakeT = std::max(shakeT, 10); shakeA = std::max(shakeA, a * (Settings.shake ? 1 : 0)); }
void Fight::flashScreen(int n) { flashT = std::max(flashT, n); }
void Fight::updateFx() {
  for (auto& e : fx) {
    e.t++;
    if (e.type == "dust") { e.x += e.vx; e.y += e.vy; e.vy *= 0.94f; }
  }
  fx.erase(std::remove_if(fx.begin(), fx.end(), [](const Effect& e) { return e.t >= e.life; }), fx.end());
  for (auto& t : texts) t.t--;
  texts.erase(std::remove_if(texts.begin(), texts.end(), [](const Banner& t) { return t.t <= 0; }), texts.end());
  if (shakeT > 0) { shakeT--; if (shakeT == 0) shakeA = 0; }
  if (flashT > 0) flashT--;
  if (bonusText && bonusText->t > 0) bonusText->t--;
}

/* ---------- drawing ---------- */
void Fight::drawEffect(Canvas& ctx, const Effect& e, float cam) {
  float x = jsRound(e.x - cam), y = jsRound(e.y);
  float k = (float)e.t / e.life;
  if (e.type == "dust") {
    ctx.globalAlpha((1 - k) * 0.7f);
    ctx.fillStyle(e.color);
    float r = jsRound(e.r * (0.6f + k));
    ctx.beginPath(); ctx.arc(x, y, r, 0, U::TAU); ctx.fill();
    ctx.globalAlpha(1);
    return;
  }
  if (e.type == "spark") {
    const char* C[3];
    if (e.kind == "block") { C[0] = "#bff3ff"; C[1] = "#4cc8ff"; C[2] = "#fff"; }
    else if (e.kind == "fire") { C[0] = "#fff3a0"; C[1] = "#ff9a2a"; C[2] = "#ff4a1a"; }
    else { C[0] = "#fff"; C[1] = "#fff07a"; C[2] = "#ffaa2a"; }
    float big = e.kind == "big" ? 1.5f : 1;
    float R = (8 + k * 22) * big;
    ctx.save();
    ctx.translate(x, y);
    ctx.rotate(e.rot);
    // rays
    ctx.fillStyle(C[1]);
    for (int i = 0; i < 8; i++) {
      ctx.rotate(U::PI / 4);
      float len = R * (i % 2 ? 0.7f : 1.15f);
      ctx.fillRect(R * 0.25f, -1.5f * big, len * (1 - k * 0.5f), 3 * big);
    }
    // core
    if (k < 0.6f) {
      Draw::star(ctx, 0, 0, (10 - k * 12) * big, C[0]);
      ctx.fillStyle(C[2]);
      ctx.fillRect(-2, -2, 4, 4);
    }
    ctx.restore();
  }
}
void Fight::drawProjectile(Canvas& ctx, const Projectile& p, float cam) {
  float x = jsRound(p.x - cam), y = jsRound(p.y);
  const auto& FX = Assets::fx;
  auto it = FX.find(p.type);
  if (it == FX.end() || it->second.empty()) return;
  const auto& list = it->second;
  if (p.type != "orb" && p.type != "ice") {
    const Rect& fr = list[(tick / 4) % list.size()];
    ctx.save(); ctx.translate(x, y); ctx.scale(p.vx < 0 ? -1 : 1, 1);
    ctx.drawImage(Assets::img("fx2"), fr.x, fr.y, fr.w, fr.h, -fr.w / 2.f, -fr.h / 2.f, fr.w, fr.h);
    ctx.restore();
    return;
  }
  if (p.type == "orb") {
    const Rect& fr = list[(tick / 4) % list.size()];
    ctx.save(); ctx.translate(x, y); ctx.scale(p.vx < 0 ? -1 : 1, 1);
    ctx.drawImage(Assets::img("fx"), fr.x, fr.y, fr.w, fr.h, -fr.w / 2.f, -fr.h / 2.f, fr.w, fr.h);
    ctx.restore();
    return;
  }
  // the ice shockwave along the ground
  const Rect& fr = list[std::min((int)list.size() - 1, p.t / 3) % list.size()];
  const Rect& fr2 = list[(tick / 5 + 1) % list.size()];
  ctx.save(); ctx.translate(x, GROUND); ctx.scale(p.vx < 0 ? -1 : 1, 1);
  ctx.drawImage(Assets::img("fx"), fr.x, fr.y, fr.w, fr.h, -fr.w / 2.f, -fr.h + 4.f, fr.w, fr.h);
  ctx.globalAlpha(0.5f);
  ctx.drawImage(Assets::img("fx"), fr2.x, fr2.y, fr2.w, fr2.h, -fr2.w / 2.f - 22, -fr2.h * 0.7f + 4, fr2.w * 0.7f, fr2.h * 0.7f);
  ctx.globalAlpha(1);
  ctx.restore();
}

void Fight::draw(Canvas& ctx) {
  float sx = shakeT > 0 ? jsRound(U::rand(-1, 1) * shakeA * 0.5f) : 0;
  float sy = shakeT > 0 ? jsRound(U::rand(-1, 1) * shakeA * 0.5f) : 0;
  ctx.save();
  ctx.translate(sx, sy);
  float c = jsRound(cam.x);
  stage->draw(ctx, c);
  for (auto& x : f) x->draw(ctx, c, true);
  // the fighter who attacks is drawn on top
  auto atk = [](const Fighter& x) { return x.state == "attack" || x.state == "special" || x.state == "throw" ? 1 : 0; };
  std::vector<Fighter*> order = {f[0].get(), f[1].get()};
  std::stable_sort(order.begin(), order.end(), [&](Fighter* a, Fighter* b) { return atk(*a) < atk(*b); });
  for (auto* x : order) x->draw(ctx, c);
  for (auto& p : projectiles) drawProjectile(ctx, p, c);
  for (auto& e : fx) drawEffect(ctx, e, c);
  stage->drawFront(ctx, c);
  ctx.restore();
  if (flashT > 0) { ctx.fillStyle(rgba(255, 255, 255, flashT / 14.f)); ctx.fillRect(0, 0, W, H); }
  drawHud(ctx);
}
void Fight::drawStars(Canvas& ctx, float x, float y, int t) {
  static const char* C[3] = {"#ffe14d", "#ff8a3d", "#fff"};
  for (int i = 0; i < 3; i++) {
    float a = t * 0.12f + i * (U::TAU / 3);
    float px = x + std::cos(a) * 22, py = y + std::sin(a) * 6;
    Draw::star(ctx, jsRound(px), jsRound(py), 5, C[i]);
  }
}

static void healthBar(Canvas& ctx, float x, float y, float w, const Fighter& f, bool right) {
  const float h = 14;
  ctx.fillStyle("#1a0e10"); ctx.fillRect(x - 2, y - 2, w + 4, h + 4);
  ctx.fillStyle("#c8a040"); ctx.fillRect(x - 1, y - 1, w + 2, h + 2);
  ctx.fillStyle("#3a0c10"); ctx.fillRect(x, y, w, h);
  float r = U::clamp(f.redHp / f.maxHp, 0, 1), g = U::clamp(f.shownHp / f.maxHp, 0, 1);
  float rw = jsRound(w * r), gw = jsRound(w * g);
  ctx.fillStyle("#e02a1c");
  if (right) ctx.fillRect(x, y, rw, h); else ctx.fillRect(x + w - rw, y, rw, h);
  bool low = g < 0.25f && (SDL_GetTicks() / 160) % 2;
  ctx.fillStyle(low ? "#ff7a1a" : "#ffd21f");
  if (right) ctx.fillRect(x, y, gw, h); else ctx.fillRect(x + w - gw, y, gw, h);
  ctx.fillStyle(BLRgba32(255, 255, 255, 115));
  if (right) ctx.fillRect(x, y + 2, gw, 2); else ctx.fillRect(x + w - gw, y + 2, gw, 2);
  ctx.fillStyle(BLRgba32(0, 0, 0, 64));
  if (right) ctx.fillRect(x, y + h - 4, gw, 4); else ctx.fillRect(x + w - gw, y + h - 4, gw, 4);
  // stun meter
  float s = U::clamp(f.stun / 100, 0, 1);
  if (s > 0.02f) {
    ctx.fillStyle("#2a2a40"); ctx.fillRect(x, y + h + 3, w * 0.4f, 3);
    ctx.fillStyle("#ff58c8");
    float sw = jsRound(w * 0.4f * s);
    if (right) ctx.fillRect(x, y + h + 3, sw, 3); else ctx.fillRect(x + w * 0.6f + (w * 0.4f - sw), y + h + 3, sw, 3);
  }
}
static std::string padStart(std::string s, size_t n) { while (s.size() < n) s = " " + s; return s; }

void Fight::drawHud(Canvas& ctx) {
  Fighter &a = *f[0], &b = *f[1];
  healthBar(ctx, 18, 18, 262, a, false);
  healthBar(ctx, W - 18 - 262, 18, 262, b, true);
  // names
  Draw::text(ctx, a.def->name, 20, 42, 10, "#fff", Align::Left);
  Draw::text(ctx, b.def->name, W - 20, 42, 10, "#fff", Align::Right);
  // round wins
  for (int i = 0; i < toWin; i++) {
    Draw::medal(ctx, 278 - i * 14.f, 46, i < a.wins);
    Draw::medal(ctx, W - 278 + i * 14.f, 46, i < b.wins);
  }
  // timer
  std::string tm = timerOn ? (time < 10 && time >= 0 ? "0" : "") + std::to_string(std::max(0, time)) : "--";
  Draw::text(ctx, tm, W / 2.f, 16, 22, time <= 10 && timerOn ? "#ff5a3c" : "#ffd23f", Align::Center, true);
  // scores
  if (o.showScore) {
    Draw::text(ctx, "1P " + padStart(U::fmt((double)score[0]), 8), 20, 4, 8, "#9fd8ff", Align::Left);
    if (o.mode == "versus") Draw::text(ctx, "2P " + U::fmt((double)score[1]), W - 20, 4, 8, "#ff9f9f", Align::Right);
  }
  // combo counters
  for (auto& fp : f)
    if (fp->comboShow > 0 && fp->comboN >= 2) {
      float x = fp->side == 0 ? 24 : W - 24;
      Draw::text(ctx, std::to_string(fp->comboN) + " HITS", x, 92, 14, "#ffd23f", fp->side == 0 ? Align::Left : Align::Right, true);
    }
  // banners
  for (auto& t : texts) {
    int age = t.life - t.t;
    float k = std::min(1.f, age / 6.f);
    float s = jsRound(t.size * (1.6f - 0.6f * k));
    Draw::text(ctx, t.text, W / 2.f, t.y - s / 2, s, t.color.c_str(), Align::Center, true);
  }
  if (bonusText && bonusText->t > 0 && bonusText->t < 120 && o.showScore) {
    const Bonus& bt = *bonusText;
    Draw::text(ctx, "TIME     " + U::fmt((double)bt.time), W / 2.f - 110, 196, 10, "#fff", Align::Left, true);
    Draw::text(ctx, "VITALITY " + U::fmt((double)bt.vit), W / 2.f - 110, 212, 10, "#fff", Align::Left, true);
    if (bt.perfect) Draw::text(ctx, "PERFECT  20,000", W / 2.f - 110, 228, 10, "#7fe0ff", Align::Left, true);
  }
}
}  // namespace KC
