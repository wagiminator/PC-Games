// GEOSCOPE: Field Lab – identify minerals with the classic hand tests
// Six specimens a day. Each test adds a line to the notebook; the field guide lists the minerals of the day
// with their properties. Fewer tests, more stars.
#include <algorithm>
#include <cmath>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "states.h"
#include "store.h"

namespace I = Input;

namespace GEO {
using namespace UI;

namespace {
enum Tool { NAIL = 0, COIN, GLASS, FILE_, STREAK, MAGNET, ACID, UV, LENS, HAND, TOOLS };
const char* TOOL_IMG[TOOLS] = {"t_nail", "t_coin", "t_glass", "t_file", "t_streak", "t_magnet", "t_acid", "t_uv", "t_lens", "t_hand"};
const char* TOOL_EN[TOOLS] = {"Fingernail", "Copper coin", "Glass plate", "Steel file", "Streak plate", "Magnet", "Acid (HCl)", "UV lamp", "Hand lens", "Heft"};
const char* TOOL_DE[TOOLS] = {"Fingernagel", "Kupfermünze", "Glasplatte", "Stahlfeile", "Strichtafel", "Magnet", "Salzsäure", "UV-Lampe", "Lupe", "Wiegen"};
const float TOOL_H[4] = {2.5f, 3.5f, 5.5f, 6.5f};

// the answer of a hardness test, as a key: 0 softer, 1 about the same, 2 harder, 3 depends on the direction
int hardKey(const MineralData& m, int tool) {
  float T = TOOL_H[tool];
  if (m.hMax - m.hMin >= 2 && m.hMin < T && m.hMax > T) return 3;
  if (m.hMax < T - 0.01f) return 0;
  if (m.hMin > T + 0.01f) return 2;
  return 1;
}
int heft(const MineralData& m) { return m.sg < 2.5f ? 0 : m.sg < 3.4f ? 1 : m.sg < 5 ? 2 : 3; }
// the answer of a test as a comparable key (the hand lens describes, it never rules a mineral out)
std::string key(const MineralData& m, int tool) {
  switch (tool) {
    case NAIL: case COIN: case GLASS: case FILE_: return std::to_string(hardKey(m, tool));
    case STREAK: return m.noStreak ? "-" : m.streakEn;
    case MAGNET: return std::to_string(m.magnet);
    case ACID: return std::to_string(m.acid);
    case UV: return m.uv ? (m.uvCol.b > m.uvCol.r ? "b" : "r") : "0";
    case HAND: return std::to_string(heft(m));
    default: return "";
  }
}
std::string cap(std::string s) { if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') s[0] = (char)(s[0] - 32); return s; }
std::string result(const MineralData& m, int tool) {
  switch (tool) {
    case NAIL: case COIN: case FILE_: {
      int k = hardKey(m, tool);
      std::string T = num(TOOL_H[tool], 1);
      static const char* WHO_EN[4] = {"The fingernail", "The coin", "", "The file"};
      static const char* WHO_DE[4] = {"Der Fingernagel", "Die Münze", "", "Die Feile"};
      std::string who = L(WHO_EN[tool], WHO_DE[tool]);
      if (k == 0) return who + L(" scratches it – softer than ", " ritzt es – weicher als ") + T + ".";
      if (k == 2) return who + L(" leaves no mark – harder than ", " hinterlässt keine Spur – härter als ") + T + ".";
      if (k == 1) return L("Only a faint mark – about as hard as ", "Nur eine schwache Spur – etwa so hart wie ") + T + ".";
      return L("Scratched along the crystal, not across it – the hardness depends on the direction.",
               "Längs des Kristalls geritzt, quer nicht – die Härte hängt von der Richtung ab.");
    }
    case GLASS: {
      int k = hardKey(m, tool);
      if (k == 0) return L("It does not scratch the glass – softer than 5.5.", "Es ritzt das Glas nicht – weicher als 5,5.");
      if (k == 2) return L("It scratches the glass – harder than 5.5.", "Es ritzt das Glas – härter als 5,5.");
      if (k == 1) return L("It barely scratches the glass – about 5.5.", "Es ritzt das Glas kaum – etwa 5,5.");
      return L("One edge scratches the glass, another does not – the hardness depends on the direction.",
               "Eine Kante ritzt das Glas, eine andere nicht – die Härte hängt von der Richtung ab.");
    }
    case STREAK:
      if (m.noStreak) return L("No streak – it scratches the plate instead (harder than about 6.5).", "Kein Strich – es ritzt stattdessen die Tafel (härter als etwa 6,5).");
      return L("Streak: ", "Strich: ") + std::string(L(m.streakEn, m.streakDe)) + ".";
    case MAGNET:
      if (m.magnet == 2) return L("It snaps to the magnet – strongly magnetic.", "Es springt an den Magneten – stark magnetisch.");
      if (m.magnet == 1) return L("A weak pull – the magnet just holds it.", "Ein schwacher Zug – der Magnet hält es gerade so.");
      return L("No pull at all.", "Keinerlei Anziehung.");
    case ACID:
      if (m.acid == 2) return L("It fizzes vigorously.", "Es braust heftig auf.");
      if (m.acid == 1) return L("Hardly anything on the crystal – but scratched-off powder fizzes slowly.", "Am Kristall kaum etwas – aber abgeschabtes Pulver braust langsam.");
      return L("Nothing happens.", "Nichts passiert.");
    case UV:
      if (!m.uv) return L("It stays dark under UV light.", "Es bleibt unter UV-Licht dunkel.");
      return m.uvCol.b > m.uvCol.r ? L("It glows blue under UV light!", "Es leuchtet unter UV-Licht blau!") : L("It glows red to pink under UV light!", "Es leuchtet unter UV-Licht rot bis rosa!");
    case LENS:
      return L("Luster: ", "Glanz: ") + std::string(L(m.lusterEn, m.lusterDe)) + ". " + L("Cleavage: ", "Spaltbarkeit: ") + L(m.cleaveEn, m.cleaveDe) + ". " +
             cap(L(m.lensEn, m.lensDe)) + ".";
    default: {
      static const char* EN[4] = {"Feels light for its size.", "An ordinary weight for its size.", "Feels heavy for its size.", "Surprisingly heavy – like a piece of metal."};
      static const char* DE[4] = {"Fühlt sich für seine Größe leicht an.", "Ein gewöhnliches Gewicht für seine Größe.", "Fühlt sich für seine Größe schwer an.", "Überraschend schwer – wie ein Stück Metall."};
      return L(EN[heft(m)], DE[heft(m)]);
    }
  }
}
std::string range(const MineralData& m) { return m.hMin == m.hMax ? num(m.hMin, m.hMin == std::floor(m.hMin) ? 0 : 1) : num(m.hMin, m.hMin == std::floor(m.hMin) ? 0 : 1) + "–" + num(m.hMax, m.hMax == std::floor(m.hMax) ? 0 : 1); }

const float DUR = 1.25f;          // seconds of a test animation
const float SX = 560, SY = 372;   // the specimen on the mat
const float SBOX = 330;
}  // namespace

struct FieldLab : GameState {
  std::vector<const Spec*> pool, day;
  int idx = 0;
  std::vector<int> done;            // the tests of this specimen, in order
  int anim = -1; float at = 0;      // the running test
  bool guide = false; int sel = -1; bool hints = false;
  int guesses = 0;
  enum Phase { TEST, RESULT, END } phase = TEST;
  bool right = false, isNew = false;
  std::vector<int> got;             // stars per specimen
  float autoT = 0;

  FieldLab() : GameState(FIELDLAB, 6) {}
  std::string levelName(int i) override {
    static const char* EN[6] = {"Day 1 · Common minerals", "Day 2 · Rock builders", "Day 3 · Ores and colours", "Day 4 · Gems and rarities", "Day 5 · Mixed bag", "Day 6 · No hand lens"};
    static const char* DE[6] = {"Tag 1 · Häufige Minerale", "Tag 2 · Gesteinsbildner", "Tag 3 · Erze und Farben", "Tag 4 · Edelsteine und Raritäten", "Tag 5 · Bunt gemischt", "Tag 6 · Ohne Lupe"};
    return L(EN[i], DE[i]);
  }
  std::string levelNote(int i) override {
    int n = 0, f = 0;
    for (auto& s : specs()) if (s.kind == MINERAL && s.m->level <= std::min(i, 3)) { n++; if (Cabinet::has(s.id)) f++; }
    return std::to_string(n) + L(" minerals in the guide · ", " Minerale im Buch · ") + std::to_string(f) + L(" found", " gefunden");
  }
  const Spec& cur() const { return *day[idx]; }
  void start(int lvl) override {
    hints = Store::getBool("fl_hints", false);
    pool.clear();
    for (auto& s : specs()) if (s.kind == MINERAL && s.m->level <= std::min(lvl, 3)) pool.push_back(&s);
    // the day: minerals not yet in the cabinet first
    std::vector<const Spec*> fresh, old;
    for (auto* s : pool) (Cabinet::has(s->id) ? old : fresh).push_back(s);
    std::shuffle(fresh.begin(), fresh.end(), U::rngEngine);
    std::shuffle(old.begin(), old.end(), U::rngEngine);
    day = fresh; for (auto* s : old) day.push_back(s);
    day.resize(std::min<size_t>(6, day.size()));
    std::shuffle(day.begin(), day.end(), U::rngEngine);
    idx = 0; got.clear(); next(false);
  }
  void next(bool advance) {
    if (advance) idx++;
    if (idx >= (int)day.size()) {
      phase = END;
      int sum = 0; for (int g : got) sum += g;
      finish((int)std::lround((float)sum / std::max<size_t>(1, got.size())));
      A::sfx("done"); focus(30);
      return;
    }
    phase = TEST; done.clear(); anim = -1; guide = false; sel = -1; guesses = 0; autoT = 0;
    focus(0);
  }
  bool toolOk(int k) const { return !(level == 5 && k == LENS); }
  void runTest(int k) {
    if (anim >= 0 || !toolOk(k)) return;
    if (std::find(done.begin(), done.end(), k) != done.end()) { A::sfx("bump", 0.5f); return; }
    anim = k; at = 0;
    A::sfx("pick");
  }
  void effectSound(int k) {
    const MineralData& m = *cur().m;
    switch (k) {
      case NAIL: case COIN: case FILE_: case GLASS: A::sfx(hardKey(m, k) == 2 && k != GLASS ? "slide" : (k == GLASS && hardKey(m, k) == 0) ? "slide" : "scratch"); break;
      case STREAK: A::sfx("scratch", 0.7f); break;
      case MAGNET: A::sfx(m.magnet ? "magnet" : "clink", m.magnet ? 1 : 0.4f); break;
      case ACID: A::sfx(m.acid ? "fizz" : "drop", m.acid == 1 ? 0.5f : 1); break;
      case UV: A::sfx("uv"); break;
      case LENS: A::sfx("focus"); break;
      default: A::sfx("drop", 0.6f); break;
    }
  }
  int score() const {
    int n = (int)done.size();
    int s = n <= 3 ? 3 : n <= 5 ? 2 : 1;
    return guesses > 1 ? std::min(s, 1) : s;
  }
  bool consistent(const Spec& s) const {
    for (int k : done) if (k != LENS && key(*s.m, k) != key(*cur().m, k)) return false;
    return true;
  }
  void guess(const Spec* s) {
    guesses++;
    if (s == &cur()) {
      right = true; isNew = !Cabinet::has(s->id);
      got.push_back(score());
      found(s->id);
      if (!isNew) A::sfx("right");
      Gfx::burst(SX, SY, Rgb{255, 220, 140}, 40, 220);
      phase = RESULT; guide = false; focus(20);
    } else if (guesses < 2) {
      A::sfx("wrong");
      Gfx::floatText(W / 2, 640, L("Not this one – look again!", "Das ist es nicht – schau noch einmal!"), Rgb{255, 170, 150}, 22);
      sel = -1;
    } else {
      A::sfx("wrong");
      right = false; isNew = false; got.push_back(0);
      phase = RESULT; guide = false; focus(20);
    }
  }
  bool onBack() override {
    if (guide) { guide = false; A::sfx("back"); return true; }
    return false;
  }
  void play(double) override {
    int c = clicked();
    if (phase == END) {
      if (c == 30) { A::sfx("ok"); start(level); }
      if (c == 31) { A::sfx("back"); toPicker(); }
      if (c == 32) leave();
      return;
    }
    if (phase == RESULT) {
      if (c == 20 || I::hit("confirm")) { A::sfx("ok"); next(true); }
      return;
    }
    if (guide) {
      if (c >= 200 && c < 200 + (int)pool.size()) { sel = c - 200; A::sfx("tap"); }
      if (c == 190 && sel >= 0) guess(pool[sel]);
      if (c == 191) { hints = !hints; Store::setBool("fl_hints", hints); A::sfx("tap"); }
      if (c == 192) { guide = false; A::sfx("back"); }
      if (I::mouse.rclicked) { guide = false; A::sfx("back"); }
      return;
    }
    if (c >= 0 && c < TOOLS) runTest(c);
    if (anim < 0) {
      static const char* KEYS[TOOLS] = {"Digit1", "Digit2", "Digit3", "Digit4", "Digit5", "Digit6", "Digit7", "Digit8", "Digit9", "Digit0"};
      for (int k = 0; k < TOOLS; k++) if (I::pressed.count(KEYS[k])) runTest(k);
    }
    if (c == 10 || I::pressed.count("KeyG")) { guide = true; sel = -1; A::sfx("page"); focus(200); }
  }
  void tick(double dt) override {
    if (anim >= 0) {
      float before = at;
      at += (float)dt;
      if (before < 0.38f && at >= 0.38f) effectSound(anim);
      if (at >= DUR) { done.push_back(anim); anim = -1; }
    }
    if (Test::autoplay && phase == TEST && anim < 0) {
      autoT += (float)dt;
      if (autoT > 0.4f) {
        autoT = 0;
        int order[] = {LENS, STREAK, GLASS, ACID, NAIL, HAND, MAGNET, UV};
        bool any = false;
        for (int k : order) if (toolOk(k) && std::find(done.begin(), done.end(), k) == done.end() && (int)done.size() < 4) { runTest(k); any = true; break; }
        if (!any) { if (!guide) { guide = true; sel = -1; } else { for (int i = 0; i < (int)pool.size(); i++) if (pool[i] == &cur()) sel = i; guess(pool[sel]); } }
      }
    }
    if (Test::autoplay && phase == RESULT) { autoT += (float)dt; if (autoT > 2.5f) { autoT = 0; next(true); } }
  }
  std::string info() override { return phase == END ? "end" : day.empty() ? "" : std::string(cur().id) + " tests " + std::to_string(done.size()); }

  /* ---------- drawing ---------- */
  void toolButton(Canvas& ctx, int k, float x, float y, float w, float h) {
    bool used = std::find(done.begin(), done.end(), k) != done.end();
    bool ok = toolOk(k);
    region(ok ? k : 1000 + k, x, y, w, h);
    bool hov = hovered() == k && anim < 0 && phase == TEST && !guide;
    ctx.fillStyle(used ? rgba(40, 52, 40, 0.75f) : hov ? rgba(60, 52, 38, 0.92f) : rgba(32, 28, 22, 0.78f));
    ctx.beginPath(); ctx.roundRect(x, y, w, h, 12); ctx.fill();
    ctx.strokeStyle(hov ? "rgba(255,206,140,0.95)" : used ? "rgba(170,220,150,0.6)" : "rgba(240,220,190,0.3)"); ctx.lineWidth(hov ? 2.5 : 1.3); ctx.stroke();
    float a = !ok ? 0.25f : (anim == k ? 0.2f : 1);
    Gfx::picture(ctx, Gfx::specimen(TOOL_IMG[k]), x + w / 2, y + 38, w - 40, 58, a);
    plain(ctx, L(TOOL_EN[k], TOOL_DE[k]), x + w / 2, y + h - 16, 15, ok ? "#f6ecd8" : "#8a8478", Align::Center, 800, w - 12);
    plain(ctx, k == 9 ? "0" : std::to_string(k + 1), x + 9, y + 13, 12, "rgba(255,240,210,0.5)", Align::Left, 800);
    if (used) { ctx.strokeStyle("#a8e08c"); ctx.lineWidth(3); ctx.beginPath(); ctx.moveTo(x + w - 26, y + 14); ctx.lineTo(x + w - 19, y + 21); ctx.lineTo(x + w - 8, y + 8); ctx.stroke(); }
  }
  // the specimen and the running test
  void bench(Canvas& ctx) {
    if (day.empty() || phase == END) return;
    const MineralData& m = *cur().m;
    float p = anim >= 0 ? at / DUR : 0;
    float ox = 0, oy = 0;
    int k = anim;
    float in = U::clamp(p / 0.3f, 0, 1), out = U::clamp((p - 0.85f) / 0.15f, 0, 1);
    float ein = 1 - (1 - in) * (1 - in);
    if (k == MAGNET && m.magnet && p > 0.38f && p < 0.9f) ox = (m.magnet == 2 ? 26 : 8) * std::sin(U::clamp((p - 0.38f) / 0.1f, 0, 1) * 1.5708f);
    if (k == HAND) oy = -std::sin(U::clamp((p - 0.3f) / 0.55f, 0, 1) * U::PI * 2) * (heft(m) >= 2 ? 6 : 16);
    // shadow
    ctx.fillStyle(radial(SX, SY + SBOX * 0.42f, 0, SX, SY + SBOX * 0.42f, SBOX * 0.55f).stop(0, "rgba(0,0,0,0.35)").stop(1, "rgba(0,0,0,0)"));
    ctx.fillRect(SX - SBOX * 0.6f, SY + SBOX * 0.2f, SBOX * 1.2f, SBOX * 0.45f);
    float uvDark = k == UV ? U::clamp(std::min(p / 0.25f, (1 - p) / 0.15f), 0, 1) : 0;
    if (k == UV && m.uv) Gfx::glow(ctx, SX, SY, SBOX * 0.7f, m.uvCol, 0.0f);
    if (k == HAND) Gfx::picture(ctx, Gfx::specimen("t_hand"), SX + 10, SY + 120 + oy + (1 - ein) * 200, 230, 230, 1 - out);
    Gfx::picture(ctx, Gfx::specimen(cur().id), SX + ox, SY + oy, SBOX, SBOX);
    if (uvDark > 0) {
      ctx.fillStyle(rgba(14, 6, 30, 0.86f * uvDark)); ctx.fillRect(170, 0, 640, H);
      if (m.uv) {
        Gfx::glow(ctx, SX, SY, SBOX * 0.62f, m.uvCol, 0.75f * uvDark);
        Gfx::glow(ctx, SX, SY, SBOX * 0.32f, Rgb{255, 255, 255}, 0.25f * uvDark);
      }
    }
    if (k < 0) return;
    // the tool on its way
    float tx = 0, ty = 0, tw = 120, th = 120, ta = 1 - out;
    switch (k) {
      case NAIL: case COIN: case FILE_: case GLASS: {
        float s = U::clamp((p - 0.35f) / 0.45f, 0, 1);
        tx = SX + 120 - s * 150; ty = SY - 110 + s * 110; tw = th = k == GLASS ? 150 : 130;
        if (k == GLASS) { tx = SX + 40; ty = SY + 120; }
        break;
      }
      case STREAK: {
        // the plate below, a streak drawn across it
        float px = SX - 120, py = SY + 120, pw = 240, ph = 90;
        ctx.globalAlpha(ta * ein);
        ctx.fillStyle("#f4f1ea"); ctx.beginPath(); ctx.roundRect(px, py, pw, ph, 6); ctx.fill();
        ctx.strokeStyle("rgba(0,0,0,0.25)"); ctx.lineWidth(1); ctx.stroke();
        float s = U::clamp((p - 0.38f) / 0.4f, 0, 1);
        if (s > 0) {
          if (m.noStreak) { ctx.strokeStyle("rgba(120,120,120,0.8)"); ctx.lineWidth(1.5); }
          else { ctx.strokeStyle(rgba(m.streak.r, m.streak.g, m.streak.b, 0.95f)); ctx.lineWidth(12); ctx.lineCap(BL_STROKE_CAP_ROUND); }
          ctx.beginPath(); ctx.moveTo(px + 30, py + ph / 2 + 8); ctx.lineTo(px + 30 + (pw - 60) * s, py + ph / 2 - 8); ctx.stroke();
          ctx.lineCap(BL_STROKE_CAP_BUTT);
          if (!m.noStreak && m.streak.r > 225 && m.streak.g > 225) { ctx.strokeStyle("rgba(0,0,0,0.12)"); ctx.lineWidth(1); ctx.stroke(); }
        }
        ctx.globalAlpha(1);
        return;
      }
      case MAGNET: tx = SX + 230 - ein * 60 - (m.magnet && p > 0.38f ? 10 : 0); ty = SY - 20; tw = th = 140; break;
      case ACID: {
        tx = SX + 10; ty = SY - 210 + ein * 30; tw = th = 130;
        // drops, then bubbles
        for (int i = 0; i < 3; i++) {
          float d = (p - 0.25f - i * 0.05f) / 0.12f;
          if (d > 0 && d < 1) { ctx.fillStyle("rgba(210,230,255,0.85)"); ctx.beginPath(); ctx.arc(SX + 4, SY - 150 + d * 130, 4, 0, U::TAU); ctx.fill(); }
        }
        if (m.acid && p > 0.38f) {
          int n = m.acid == 2 ? 40 : 8;
          for (int i = 0; i < n; i++) {
            float ph = std::fmod((float)U::hash(i, 7) + (p - 0.38f) * (1.5f + (float)U::hash(i, 3)), 1.f);
            float bx = SX - 60 + (float)U::hash(i, 1) * 120, by = SY - 10 - ph * 80;
            ctx.strokeStyle(rgba(230, 245, 255, 0.8f * (1 - ph) * ta)); ctx.lineWidth(1.4);
            ctx.beginPath(); ctx.arc(bx, by, 2 + (float)U::hash(i, 2) * 4, 0, U::TAU); ctx.stroke();
          }
        }
        break;
      }
      case UV: tx = SX + 170; ty = SY - 150 + ein * 20; tw = th = 140; break;
      case LENS: {
        // a magnified circle (drawn square-clipped with a round frame)
        float a = U::clamp(std::min(p / 0.25f, (1 - p) / 0.15f), 0, 1);
        if (a > 0.02f) {
          float r = 120;
          ctx.save(); ctx.globalAlpha(a);
          ctx.clipRect(SX - r * 0.72f, SY - r * 0.72f, r * 1.44f, r * 1.44f);
          ctx.fillStyle("#2a2e2a"); ctx.fillRect(SX - r, SY - r, r * 2, r * 2);
          Gfx::picture(ctx, Gfx::specimen(cur().id), SX, SY, SBOX * 2.2f, SBOX * 2.2f, a);
          ctx.restore();
          ctx.strokeStyle(rgba(200, 170, 90, a)); ctx.lineWidth(10); ctx.beginPath(); ctx.rect(SX - r * 0.72f, SY - r * 0.72f, r * 1.44f, r * 1.44f); ctx.stroke();
          ctx.globalAlpha(1);
        }
        return;
      }
      default: return;   // the hand is drawn under the specimen
    }
    // from the tool button towards its place
    float bx = 28 + (k % 2) * 148 + 68, by = 96 + (k / 2) * 108 + 40;
    float x = U::lerp(bx, tx, ein), y = U::lerp(by, ty, ein);
    Gfx::picture(ctx, Gfx::specimen(TOOL_IMG[k]), x, y, tw, th, ta);
  }
  void notebook(Canvas& ctx) {
    float x = 830, y = 76, w = 420, h = 534;
    ctx.fillStyle("rgba(0,0,0,0.3)"); ctx.beginPath(); ctx.roundRect(x + 6, y + 8, w, h, 8); ctx.fill();
    ctx.fillStyle("#f3ead4"); ctx.beginPath(); ctx.roundRect(x, y, w, h, 8); ctx.fill();
    ctx.strokeStyle("rgba(110,150,190,0.25)"); ctx.lineWidth(1);
    for (float ly = y + 64; ly < y + h - 8; ly += 22) { ctx.beginPath(); ctx.moveTo(x + 14, ly); ctx.lineTo(x + w - 14, ly); ctx.stroke(); }
    ctx.strokeStyle("rgba(210,90,90,0.4)"); ctx.beginPath(); ctx.moveTo(x + 52, y + 8); ctx.lineTo(x + 52, y + h - 8); ctx.stroke();
    title(ctx, L("Notebook", "Notizbuch"), x + w / 2, y + 30, 28, "#3a3226");
    float yy = y + 66;
    if (done.empty()) wrap(ctx, L("Pick a tool on the left to test the mineral. Every result lands here.", "Wähle links ein Werkzeug, um das Mineral zu testen. Jedes Ergebnis landet hier."),
                           x + 62, yy, w - 80, 21, 15, "#6a604f", Align::Left, 600);
    const MineralData& m = *cur().m;
    for (int k : done) {
      Gfx::picture(ctx, Gfx::specimen(TOOL_IMG[k]), x + 30, yy + 8, 34, 30);
      std::string r = result(m, k);
      float ny = wrap(ctx, r, x + 62, yy + 2, w - 80, 19, 14.5f, "#2c271f", Align::Left, 650);
      if (k == STREAK && !m.noStreak) {
        ctx.fillStyle(rgba(m.streak.r, m.streak.g, m.streak.b, 1)); ctx.beginPath(); ctx.roundRect(x + w - 44, yy - 6, 28, 16, 4); ctx.fill();
        ctx.strokeStyle("rgba(0,0,0,0.3)"); ctx.lineWidth(1); ctx.stroke();
      }
      if (k == UV && m.uv) Gfx::glow(ctx, x + w - 30, yy + 2, 16, m.uvCol, 0.9f);
      yy = ny + 6;
    }
  }
  void fieldGuide(Canvas& ctx) {
    ctx.fillStyle(rgba(8, 10, 14, 0.6f)); ctx.fillRect(0, 0, W, H);
    float x = 40, y = 18, w = W - 80, h = H - 36;
    ctx.fillStyle("#f3ead4"); ctx.beginPath(); ctx.roundRect(x, y, w, h, 10); ctx.fill();
    title(ctx, L("Field guide", "Bestimmungsbuch"), x + 26, y + 32, 30, "#3a3226", Align::Left);
    plain(ctx, L("Pick the mineral, then press THIS ONE.", "Wähle das Mineral und drücke DIESES."), x + w - 26, y + 32, 15, "#6a604f", Align::Right, 700);
    static const float CX[8] = {0, 250, 330, 520, 760, 840, 935, 1050};
    static const char* HEN[8] = {"Mineral", "Hardness", "Streak", "Luster", "Density", "Magnet", "Acid", "UV"};
    static const char* HDE[8] = {"Mineral", "Härte", "Strich", "Glanz", "Dichte", "Magnet", "Säure", "UV"};
    float tx = x + 22, hy = y + 70;
    for (int c = 0; c < 8; c++) plain(ctx, L(HEN[c], HDE[c]), tx + CX[c], hy, 14, "#6a5a40", Align::Left, 800);
    float rh = std::min(18.f, (h - 150) / std::max<size_t>(1, pool.size()));
    float ry = hy + 14;
    for (int i = 0; i < (int)pool.size(); i++) {
      const Spec& s = *pool[i]; const MineralData& m = *s.m;
      float yy = ry + i * rh;
      region(200 + i, x + 10, yy, w - 20, rh);
      bool hov = hovered() == 200 + i, on = sel == i;
      if (on || hov) { ctx.fillStyle(on ? "rgba(240,180,90,0.45)" : "rgba(160,140,100,0.18)"); ctx.fillRect(x + 10, yy, w - 20, rh); }
      else if (i % 2) { ctx.fillStyle("rgba(120,100,60,0.06)"); ctx.fillRect(x + 10, yy, w - 20, rh); }
      bool fit = !hints || consistent(s);
      ctx.globalAlpha(fit ? 1 : 0.28f);
      const char* col = "#2c271f";
      float cy = yy + rh / 2, fs = 13;
      plain(ctx, nameOf(s), tx + CX[0], cy, fs, col, Align::Left, 800, CX[1] - CX[0] - 8);
      plain(ctx, range(m), tx + CX[1], cy, fs, col, Align::Left, 650);
      if (!m.noStreak) { ctx.fillStyle(rgba(m.streak.r, m.streak.g, m.streak.b, 1)); ctx.fillRect(tx + CX[2], cy - 5, 18, 10); ctx.strokeStyle("rgba(0,0,0,0.25)"); ctx.lineWidth(1); ctx.strokeRect(tx + CX[2], cy - 5, 18, 10); }
      plain(ctx, m.noStreak ? L("none", "keiner") : L(m.streakEn, m.streakDe), tx + CX[2] + (m.noStreak ? 0 : 24), cy, fs, col, Align::Left, 650, CX[3] - CX[2] - 32);
      plain(ctx, L(m.lusterEn, m.lusterDe), tx + CX[3], cy, fs, col, Align::Left, 650, CX[4] - CX[3] - 8);
      plain(ctx, num(m.sg, 2), tx + CX[4], cy, fs, col, Align::Left, 650);
      plain(ctx, m.magnet == 2 ? L("strong", "stark") : m.magnet ? L("weak", "schwach") : "–", tx + CX[5], cy, fs, col, Align::Left, 650);
      plain(ctx, m.acid == 2 ? L("fizzes", "braust") : m.acid ? L("powder", "Pulver") : "–", tx + CX[6], cy, fs, col, Align::Left, 650);
      plain(ctx, m.uv ? (m.uvCol.b > m.uvCol.r ? L("blue", "blau") : L("red", "rot")) : "–", tx + CX[7], cy, fs, col, Align::Left, 650);
      ctx.globalAlpha(1);
    }
    float by = y + h - 52;
    button(ctx, 190, x + w - 280, by, 250, 42, sel >= 0 ? std::string(L("THIS ONE: ", "DIESES: ")) + nameOf(*pool[sel]) : L("THIS ONE", "DIESES"), PRIMARY, sel >= 0, 17);
    button(ctx, 191, x + 26, by, 300, 42, hints ? L("HINTS: dim what does not fit", "HILFE: Unpassendes abblenden") : L("HINTS: off", "HILFE: aus"), hints ? TOGGLE_ON : CHOICE, true, 16);
    button(ctx, 192, x + w - 450, by, 150, 42, L("CLOSE", "SCHLIESSEN"), NORMAL, true, 17);
  }
  void scene(Canvas& ctx) override {
    Gfx::scenery(ctx, "fieldlab");
    if (picking) return;
    if (phase == END) {
      ctx.fillStyle(rgba(8, 10, 14, 0.5f)); ctx.fillRect(0, 0, W, H);
      panel(ctx, 240, 90, 800, 540, 0.9f);
      title(ctx, L("Field day done", "Feldtag geschafft"), W / 2, 150, 46);
      int sum = 0; for (int g : got) sum += g;
      int st = (int)std::lround((float)sum / std::max<size_t>(1, got.size()));
      stars(ctx, W / 2, 210, 22, st);
      for (int i = 0; i < (int)day.size(); i++) {
        float x = 300 + (i % 3) * 230, y = 260 + (i / 3) * 150;
        Gfx::picture(ctx, Gfx::specimen(day[i]->id), x + 50, y + 50, 90, 90);
        plain(ctx, nameOf(*day[i]), x + 104, y + 36, 16, "#fff6e6", Align::Left, 800);
        if (i < (int)got.size()) stars(ctx, x + 136, y + 66, 8, got[i]);
      }
      button(ctx, 30, 300, 560, 220, 50, L("ANOTHER DAY", "NOCH EIN TAG"), PRIMARY, true, 19);
      button(ctx, 31, 530, 560, 220, 50, L("CHOOSE DAY", "TAG WÄHLEN"), NORMAL, true, 19);
      button(ctx, 32, 760, 560, 220, 50, L("MAIN MENU", "HAUPTMENÜ"), QUIET, true, 19);
      return;
    }
    // status
    if (phase == TEST) ctx.fillStyle("rgba(16,22,16,0.55)"); else ctx.fillStyle("rgba(0,0,0,0)"); ctx.beginPath(); ctx.roundRect(SX - 200, 18, 400, 44, 22); ctx.fill();
    text(ctx, levelName(level).substr(0, levelName(level).find(" ·")) + "  ·  " + L("specimen ", "Fundstück ") + std::to_string(idx + 1) + L(" of ", " von ") + std::to_string(day.size()) +
         "  ·  " + L("tests: ", "Tests: ") + std::to_string(done.size()), SX, 40, 17, phase == TEST ? "#f4efe2" : "rgba(0,0,0,0)", Align::Center, 800);
    for (int k = 0; k < TOOLS; k++) toolButton(ctx, k, 28 + (k % 2) * 148, 96 + (k / 2) * 108, 136, 98);
    bench(ctx);
    notebook(ctx);
    button(ctx, 10, 830, 626, 420, 56, L("IDENTIFY  (field guide)", "BESTIMMEN  (Bestimmungsbuch)"), PRIMARY, anim < 0, 21);
    if (guide) { clearFrame(); fieldGuide(ctx); }
    if (phase == RESULT) {
      clearFrame();
      ctx.fillStyle(rgba(8, 10, 14, 0.55f)); ctx.fillRect(0, 0, W, H);
      title(ctx, right ? (guesses == 1 ? L("Right!", "Richtig!") : L("Right – on the second try", "Richtig – im zweiten Anlauf")) : L("Not quite – this was it:", "Leider nicht – das war es:"),
            W / 2, 70, 40, right ? "#c8f0a8" : "#ffc0a8");
      specCard(ctx, cur(), 140, 110, 1000, 480, isNew);
      if (right) stars(ctx, W / 2, 616, 14, got.back());
      button(ctx, 20, W / 2 - 130, 640, 260, 52, idx + 1 < (int)day.size() ? L("NEXT SPECIMEN", "NÄCHSTES FUNDSTÜCK") : L("FINISH THE DAY", "TAG ABSCHLIESSEN"), PRIMARY, true, 19);
    }
  }
};

void initFieldLab() { registerState("game0", new FieldLab()); }
}  // namespace GEO
