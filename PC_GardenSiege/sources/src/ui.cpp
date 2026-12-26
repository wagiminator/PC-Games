// GARDEN SIEGE (native): the screens – title, adventure map, mini-games, puzzles, survival, seed chooser, play, pause,
// results, almanac, shop, options, help, high scores and name entry (js/ui.js).
#include <ctime>
#include <sstream>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "states.h"
#include "store.h"

namespace GS {
namespace I = Input;
using Btns = std::vector<Btn>;
static bool inR(const Input::Mouse& m, const Btn& b) { return m.x >= b.x && m.x <= b.x + b.w && m.y >= b.y && m.y <= b.y + b.h; }
static void setState(const Str& name, const Arg& a = {}) { ::Main::setState(name, a); }
static Arg kindArg(const Str& k) { Arg a; a.kind = k; return a; }
static Btn mk(float x, float y, float w, float h, const Str& label, std::function<void()> act = nullptr) {
  Btn b; b.x = x; b.y = y; b.w = w; b.h = h; b.label = label; b.act = std::move(act); return b;
}

/* ---------- buttons with mouse, keyboard and gamepad ---------- */
static void navigate(const Btns& btns) {
  auto& m = I::mouse;
  std::vector<const Btn*> act;
  for (auto& b : btns) if (!b.disabled || b.focusable) act.push_back(&b);
  if (act.empty()) return;
  const char* names[4] = {"up", "down", "left", "right"};
  const float D[4][2] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};
  for (int d = 0; d < 4; d++) {
    if (!I::hit(names[d])) continue;
    float dx = D[d][0], dy = D[d][1];
    const Btn* cur = nullptr;
    for (auto* b : act) if (inR(m, *b)) { cur = b; break; }
    if (!cur) { const Btn* b = act[0]; m.x = b->x + b->w / 2; m.y = b->y + b->h / 2; A::sfx("menuMove"); return; }
    float cx = cur->x + cur->w / 2, cy = cur->y + cur->h / 2;
    const Btn* best = nullptr;
    float bs = INFINITY;
    for (auto* b : act) {
      if (b == cur) continue;
      float bx = b->x + b->w / 2, by = b->y + b->h / 2;
      float along = (bx - cx) * dx + (by - cy) * dy;
      if (along <= 4) continue;
      float across = std::fabs((bx - cx) * dy) + std::fabs((by - cy) * dx);
      float s = along + across * 2.2f;
      if (s < bs) { bs = s; best = b; }
    }
    if (best) { m.x = best->x + best->w / 2; m.y = best->y + best->h / 2; A::sfx("menuMove"); }
  }
}
// returns a copy of the button that was clicked (the action may rebuild the list)
static std::optional<Btn> runButtons(const Btns& btns) {
  navigate(btns);
  auto& m = I::mouse;
  if (!m.clicked) return std::nullopt;
  for (auto& b : btns)
    if (inR(m, b)) {
      if (b.disabled) { A::sfx("deny"); return std::nullopt; }
      A::sfx(b.back ? "menuBack" : "menuOk");
      Btn copy = b;
      if (copy.act) copy.act();
      return copy;
    }
  return std::nullopt;
}
static void drawButtons(Canvas& c, const Btns& btns) {
  for (auto& b : btns) if (!b.custom) D::button(c, b, inR(I::mouse, b), b.color, b.disabled, b.size);
}
static void focusFirst(const Btns& btns) {
  if (I::lastDevice == "mouse" || btns.empty()) return;
  const Btn* b = &btns[0];
  for (auto& x : btns) if (!x.disabled) { b = &x; break; }
  I::mouse.x = b->x + b->w / 2; I::mouse.y = b->y + b->h / 2;
}
static void cursor(Canvas& c) { if (I::lastDevice != "mouse") D::hand(c, I::mouse.x, I::mouse.y); }

/* ---------- shared backdrop: the front yard ---------- */
struct DecoZ { Str id; float x, y, age; };
static struct { float t = 0; std::vector<DecoZ> zs; } deco;
static void backdrop(Canvas& c, float dt, float dark = 0.25f) {
  deco.t += dt;
  D::background(c, "day", 5);
  if (dt > 0) {
    static const Strs IDS = {"walker", "cone", "bucket", "flag", "pole"};
    static const std::vector<float> YS = {370, 482, 594, 706};
    if (U::random() < dt * 0.25f && deco.zs.size() < 4) deco.zs.push_back({U::pick(IDS), W + 40, U::pick(YS), U::rand(9)});
    for (auto& z : deco.zs) { z.x -= 16 * dt; z.age += dt; }
    deco.zs.erase(std::remove_if(deco.zs.begin(), deco.zs.end(), [](const DecoZ& z) { return z.x <= 1000; }), deco.zs.end());
  }
  for (auto& z : deco.zs) { c.save(); c.translate(z.x, z.y); Zombie d = G::dummyZombie(z.id, z.age); ZOMBIES[z.id].draw(c, d); c.restore(); }
  static const std::vector<std::tuple<const char*, float, float>> PL = {{"sunbloom", 310, 370}, {"pea", 410, 482}, {"nut", 510, 482}, {"double", 310, 594}, {"sunbloom", 410, 706}, {"cabbage", 310, 706}};
  for (auto& [id, x, y] : PL) G::drawPlantIcon(c, id, x, y, 1);
  c.fillStyle(rgba(10, 20, 5, dark)); c.fillRect(0, 0, W, H);
}
static void title(Canvas& c, const Str& s, float y, float size = 64) { D::TextOpt o; o.lw = size * 0.18f; D::text(c, s, W / 2, y, size, "#fff", Align::Center, o); }
static Btn backBtn(const Str& to) {
  Btn b = mk(20, H - 74, 170, 56, "Back", [to] { setState(to); });
  b.back = true; b.color = "#8a5a2b";
  return b;
}

/* ---------- start a level ---------- */
struct Current { Spec spec; Str from; const ListItem* item = nullptr; };
static std::optional<Current> current;
void UI::startSpec(const Spec& spec, const Str& from, const ListItem* item) {
  current = Current{spec, from, item};
  G::prepare(spec);
  Strs avail;
  for (auto& id : Save::plants()) if (!(spec.noSunPlants && P(id).sun)) avail.push_back(id);
  if (spec.izombie || !spec.conveyor.empty() || spec.vase || spec.slots || spec.raining) { G::begin({}); setState("play"); return; }
  if (spec.hasSeeds) {
    Strs s;
    for (auto& id : spec.seeds) if (U::has(avail, id) || spec.whack || spec.L == 0) s.push_back(id);
    G::begin(s); setState("play"); return;
  }
  if (!spec.chooser || (int)avail.size() <= Save::slots()) {
    avail.resize(std::min(avail.size(), (size_t)Save::slots()));
    G::begin(avail);
    setState("play");
    return;
  }
  setState("choose");
}
static void restart() { if (current) { Current c = *current; UI::startSpec(c.spec, c.from, c.item); } }

/* ================= TITLE ================= */
struct Title : State {
  Btns btns;
  void enter(const Arg&) override {
    A::playSong("title");
    int p = Save::progress();
    int L = std::min(49, Save::adv);
    const Spec& lv = ADVENTURE[L];
    Str t = lv.title.substr(0, lv.title.find(" · "));
    if (t.rfind("Level ", 0) == 0) t = t.substr(6);
    Str advLabel = Save::adv >= 50 ? "Adventure (done)" : "Adventure · " + t;
    float bw = 300, bh = 66, gx = W / 2 - bw - 12, gx2 = W / 2 + 12;
    btns.clear();
    Btn a = mk(W / 2 - 230, 250, 460, 84, advLabel, [] { setState("adventure"); }); a.size = 34; btns.push_back(a);
    Btn b = mk(gx, 352, bw, bh, "Mini-games", [] { setState("list", kindArg("mini")); }); b.disabled = p < 10; btns.push_back(b);
    b = mk(gx2, 352, bw, bh, "Puzzles", [] { setState("list", kindArg("puzzle")); }); b.disabled = p < 20; btns.push_back(b);
    b = mk(gx, 432, bw, bh, "Survival", [] { setState("list", kindArg("survival")); }); b.disabled = p < 30; btns.push_back(b);
    btns.push_back(mk(gx2, 432, bw, bh, "Almanac", [] { setState("almanac"); }));
    b = mk(gx, 512, bw, bh, "Gus's Shop", [] { setState("shop"); }); b.disabled = p < 10; btns.push_back(b);
    btns.push_back(mk(gx2, 512, bw, bh, "Options", [] { setState("options"); }));
    // the native version has a Quit button next to "How to play"
    b = mk(gx, 600, bw, 56, "How to play", [] { setState("help"); }); b.color = "#4a9ad8"; btns.push_back(b);
    b = mk(gx2, 600, bw, 56, "Quit", [] { ::Main::quit(); }); b.color = "#8a5a2b"; btns.push_back(b);
    focusFirst(btns);
  }
  void input(float) override { runButtons(btns); }
  void draw(Canvas& c) override {
    backdrop(c, (float)::Main::drawTime, 0.35f);
    float t = deco.t;
    c.save(); c.translate(W / 2, 130); c.rotate(std::sin(t * 1.2f) * 0.02f);
    D::TextOpt o; o.lw = 18; o.oc = "#1d3a0a";
    D::text(c, "GARDEN SIEGE", 0, 0, 104, "#8ee04a", Align::Center, o);
    c.restore();
    D::text(c, "Plants against the undead", W / 2, 205, 26, "#fff7c8");
    drawButtons(c, btns);
    static const std::map<Str, Str> locks = {{"Mini-games", "Level 2-1"}, {"Puzzles", "Level 3-1"}, {"Survival", "Level 4-1"}, {"Gus's Shop", "Level 2-1"}};
    for (auto& b : btns) { auto it = locks.find(b.label); if (b.disabled && it != locks.end()) D::text(c, "Unlocks at " + it->second, b.x + b.w / 2, b.y + b.h + 8, 14, "#ffe0a0"); }
    D::rr(c, W - 230, 18, 210, 44, 12, "rgba(0,0,0,0.35)", nullptr, 0);
    D::coin(c, W - 204, 40, "gold", 0);
    D::text(c, "$" + U::fmt(Save::coins), W - 110, 41, 24, "#ffe14a");
    D::text(c, "CC-BY-SA 3.0 wagiminator.github.io", W / 2, H - 16, 14, "#fff7c8");
    cursor(c);
  }
};

/* ================= ADVENTURE MAP ================= */
struct Adventure : State {
  Btns btns;
  void enter(const Arg&) override {
    A::playSong("title");
    int p = Save::progress();
    btns.clear();
    for (size_t ai = 0; ai < AREA_IDS.size(); ai++)
      for (int n = 0; n < 10; n++) {
        int L = (int)ai * 10 + n;
        bool open = L <= std::max(p, Save::adv) && L < 50;
        Btn b = mk(150 + n * 102, 130 + ai * 104, 90, 80, std::to_string(ai + 1) + "-" + std::to_string(n + 1), [L] { UI::startSpec(ADVENTURE[L], "adventure"); });
        b.L = L; b.area = AREA_IDS[ai]; b.disabled = !open; b.custom = true;
        btns.push_back(b);
      }
    btns.push_back(backBtn("title"));
    for (auto& b : btns)
      if (b.L == std::min(49, Save::adv) && I::lastDevice != "mouse") { I::mouse.x = b.x + 45; I::mouse.y = b.y + 40; }
  }
  void input(float) override { runButtons(btns); if (I::hit("back")) { A::sfx("menuBack"); setState("title"); } }
  void draw(Canvas& c) override {
    backdrop(c, (float)::Main::drawTime, 0.55f);
    title(c, "Adventure", 60, 56);
    static const std::map<Str, const char*> cols = {{"day", "#6fbf3a"}, {"night", "#4a5aa8"}, {"pool", "#3aa0d8"}, {"fog", "#7a8aa0"}, {"roof", "#b05a3a"}};
    for (size_t ai = 0; ai < AREA_IDS.size(); ai++) D::text(c, AREAS[AREA_IDS[ai]].name, 136, 170 + ai * 104, 18, "#fff", Align::Right);
    for (auto& b : btns) {
      if (!b.custom) continue;
      bool hov = inR(I::mouse, b) && !b.disabled;
      bool done = b.L < Save::adv;
      float up = hov ? 4 : 0;
      D::rr(c, b.x, b.y - up, b.w, b.h, 12, b.disabled ? "#6a6a5a" : cols.at(b.area), D::OUT, 3);
      D::text(c, b.label, b.x + b.w / 2, b.y + 30 - up, 26, b.disabled ? "#bbb" : "#fff");
      const Spec& lv = ADVENTURE[b.L];
      if (!b.disabled) {
        if (PLANTS.count(lv.award) && done) G::drawPlantIcon(c, lv.award, b.x + b.w / 2, b.y + b.h - 4 - up, 0.25f);
        else if (!lv.special.empty() || !lv.conveyor.empty()) D::text(c, lv.boss ? "Boss" : !lv.special.empty() ? "Special" : "Belt", b.x + b.w / 2, b.y + 60, 15, "#ffe14a");
        if (done) D::text(c, "✓", b.x + b.w - 14, b.y + 14, 18, "#ffe14a");
      }
    }
    for (auto& b : btns) if (b.custom && inR(I::mouse, b) && !b.disabled) { D::text(c, ADVENTURE[b.L].title, W / 2, H - 46, 26, "#ffe14a"); break; }
    drawButtons(c, btns);
    cursor(c);
  }
};

/* ================= LISTS: mini-games, puzzles, survival ================= */
struct List : State {
  Btns btns;
  Str kind = "mini";
  void enter(const Arg& a) override {
    if (!a.kind.empty()) kind = a.kind;
    A::playSong("title");
    const auto& items = kind == "mini" ? MINIGAMES : kind == "puzzle" ? PUZZLES : SURVIVAL;
    const auto& done = kind == "mini" ? Save::mini : kind == "puzzle" ? Save::puzzle : Save::surv;
    int p = Save::progress();
    int cols = kind == "survival" ? 3 : 5;
    float bw = kind == "survival" ? 360 : 222, bh = kind == "puzzle" ? 74 : 92;
    float gx = (W - cols * (bw + 12) + 12) / 2;
    btns.clear();
    for (size_t i = 0; i < items.size(); i++) {
      const ListItem* it = &items[i];
      bool open = Save::unlockAll || (p >= it->req && (it->needs.empty() || done.count(it->needs)));
      Btn b = mk(gx + (i % cols) * (bw + 12), 120 + (i / cols) * (bh + 12), bw, bh, it->name, [it] { UI::startSpec(it->spec(), "list", it); });
      b.it = it; b.done = done.count(it->id) > 0; b.disabled = !open; b.custom = true;
      btns.push_back(b);
    }
    btns.push_back(backBtn("title"));
    focusFirst(btns);
  }
  void input(float) override { runButtons(btns); if (I::hit("back")) { A::sfx("menuBack"); setState("title"); } }
  void draw(Canvas& c) override {
    backdrop(c, (float)::Main::drawTime, 0.6f);
    title(c, kind == "mini" ? "Mini-games" : kind == "puzzle" ? "Puzzles" : "Survival", 60, 56);
    for (auto& b : btns) {
      if (!b.custom) continue;
      bool hov = inR(I::mouse, b) && !b.disabled;
      float up = hov ? 3 : 0;
      D::rr(c, b.x, b.y - up, b.w, b.h, 12, b.disabled ? "#5a5a4a" : b.done ? "#c8a040" : "#6a9a3a", D::OUT, 3);
      if (b.disabled) D::text(c, "Locked", b.x + b.w / 2, b.y + b.h / 2, 22, "#aaa");
      else {
        D::text(c, b.label, b.x + b.w / 2, b.y + 28 - up, b.label.size() > 20 ? 17 : 21, "#fff");
        auto bi = Save::best.find(b.it->id);
        int best = bi == Save::best.end() ? 0 : bi->second;
        D::text(c, b.done ? "✓ Done" : best ? "Best: " + std::to_string(best) : "", b.x + b.w / 2, b.y + b.h - 22, 16, "#fff7c8");
      }
    }
    for (auto& b : btns) if (b.custom && inR(I::mouse, b)) { D::text(c, b.disabled ? "Keep playing the adventure to unlock this." : b.it->desc, W / 2, H - 46, 22, "#ffe14a"); break; }
    drawButtons(c, btns);
    cursor(c);
  }
};

/* ================= SEED CHOOSER ================= */
struct Choose : State {
  Btns btns;
  Strs picked, avail;
  bool round = false;
  int slots = 6;
  float t = 0;
  Btn rock;
  void enter(const Arg& a) override {
    round = a.round;
    avail.clear();
    for (auto& id : Save::plants()) if (!(G::spec.noSunPlants && P(id).sun)) avail.push_back(id);
    slots = Save::slots();
    picked.clear();
    if (round) { for (auto& s : G::seeds) if (U::has(avail, s.id)) picked.push_back(s.id); }
    else {
      std::istringstream in(Store::getStr("lastSeeds", ""));
      Str w;
      while (in >> w && (int)picked.size() < slots) if (U::has(avail, w)) picked.push_back(w);
    }
    if (!round) A::playSong("choose");
    build();
    focusFirst(btns);
    t = 0;
  }
  void build() {
    int cols = 8;
    float pw = 74, gx = 300, gy = 168;
    btns.clear();
    for (size_t i = 0; i < PLANT_ORDER.size() && i < 48; i++) {
      const Str& id = PLANT_ORDER[i];
      Btn b = mk(gx + (i % cols) * (pw + 6), gy + (i / cols) * 70, pw, 64, "");
      b.id = id; b.custom = true; b.kind = "plant"; b.disabled = !U::has(avail, id);
      btns.push_back(b);
    }
    for (int i = 0; i < slots; i++) { Btn b = mk(100 + i * 66, 10, 62, 86, ""); b.kind = "slot"; b.idx = i; b.custom = true; btns.push_back(b); }
    bool full = (int)picked.size() >= std::min(slots, (int)avail.size());
    rock = mk(300 + 4 * 80 - 140, 628, 280, 58, "Let's go!", [this] { go(); });
    rock.disabled = !full;
    btns.push_back(rock);
    Btn back = mk(20, H - 70, 150, 52, "Back", [this] {
      if (round) return;
      setState(current && current->from == "adventure" ? "adventure" : current ? (current->from == "list" ? "list" : current->from) : "title");
    });
    back.back = true; back.color = "#8a5a2b";
    btns.push_back(back);
  }
  void go() {
    Str s;
    for (auto& id : picked) s += (s.empty() ? "" : " ") + id;
    Store::set("lastSeeds", s);
    Strs copy = picked;
    if (round) { G::nextRound(&copy); G::areaMusic(); }
    else G::begin(copy);
    Arg a; a.keep = round;
    setState("play", a);
  }
  void input(float) override {
    auto b = runButtons(btns);
    if (b && b->kind == "plant") {
      auto it = std::find(picked.begin(), picked.end(), b->id);
      if (it != picked.end()) picked.erase(it);
      else if ((int)picked.size() < slots) { picked.push_back(b->id); A::sfx("plant"); }
      else A::sfx("deny");
      build();
    } else if (b && b->kind == "slot") {
      if (b->idx < (int)picked.size()) { picked.erase(picked.begin() + b->idx); A::sfx("shovel"); build(); }
    }
    if (I::hit("back") && !round) { A::sfx("menuBack"); setState(current && !current->from.empty() ? current->from : "title"); }
  }
  void update(float dt) override { t += dt; G::t += dt; }
  void draw(Canvas& c) override {
    G::drawBoard(c, true);
    // the bank with the picked seeds
    D::rr(c, 4, 2, slots * 66 + 110, 100, 12, "#7a4a22", D::OUT, 3);
    D::rr(c, 10, 10, 84, 86, 10, "#f2e6b7", "#5a4520", 2.5f);
    D::sun(c, 52, 40, 22, t);
    D::text(c, std::to_string(G::sun), 52, 80, 20, "#2a2a1a", Align::Center, D::body(900));
    for (int i = 0; i < slots; i++) {
      if (i < (int)picked.size()) D::packet(c, picked[i], 100 + i * 66, 10);
      else D::rr(c, 100 + i * 66, 10, 62, 86, 7, "rgba(0,0,0,0.25)", "#5a4520", 2);
    }
    // the plant picker
    D::panel(c, 270, 106, 680, 608);
    D::text(c, round ? "Choose your plants for the next flag" : "Choose your plants", 610, 140, 28, "#5a3a17", Align::Center, D::plain());
    for (auto& b : btns) {
      if (b.kind != "plant") continue;
      bool hov = inR(I::mouse, b);
      if (b.disabled) { D::rr(c, b.x, b.y, b.w, b.h, 7, "#c8bc98", "#9a8a60", 2); continue; }
      bool used = U::has(picked, b.id);
      c.save(); c.globalAlpha(used ? 0.35f : 1);
      c.translate(0, hov ? -3 : 0);
      D::packetFrame(c, b.x, b.y, b.w, b.h, true);
      c.save(); c.clipRect(b.x + 3, b.y + 3, b.w - 6, b.h - 20);
      G::drawPlantIcon(c, b.id, b.x + b.w / 2, b.y + b.h - 18, P(b.id).wide ? 0.22f : 0.32f);
      c.restore();
      D::text(c, std::to_string(P(b.id).cost), b.x + b.w / 2, b.y + b.h - 9, 13, "#2a2a1a", Align::Center, D::body(900));
      if (P(b.id).mushroom && !G::night) D::text(c, "z", b.x + b.w - 10, b.y + 10, 14, "#9ad8ff");
      c.restore();
    }
    for (auto& b : btns)
      if (b.kind == "plant" && inR(I::mouse, b) && !b.disabled) {
        const PlantDef& d = P(b.id);
        D::rr(c, 960, 250, 300, 190, 14, "rgba(20,30,10,0.85)", D::OUT, 3);
        D::text(c, d.name, 1110, 280, 24, "#ffe14a");
        D::para(c, d.desc + (d.mushroom && !G::night ? " Sleeps here unless you wake it with a Wake Bean." : ""), 975, 300, 270, 16, "#fff");
        break;
      }
    Btns plain;
    for (auto& b : btns) if (!b.custom) plain.push_back(b);
    drawButtons(c, plain);
    if (rock.disabled) D::text(c, "Pick " + std::to_string(std::min(slots, (int)avail.size()) - (int)picked.size()) + " more", rock.x + rock.w / 2, rock.y - 14, 16, "#5a3a17", Align::Center, D::plain());
    cursor(c);
  }
};

/* ================= PLAY ================= */
static void endGame();
struct Play : State {
  bool paused = false;
  float lostT = 0;
  Btns pauseBtns;
  void enter(const Arg&) override {
    paused = false;
    lostT = 0;
    ::Main::setCursor(true);
    if (I::lastDevice != "mouse") { I::mouse.x = G::colX(2); I::mouse.y = G::rowY(2) - 40; }
  }
  void pause() {
    if (paused || !G::result.empty() || !G::lost.empty()) return;
    paused = true;
    A::sfx("menuBack");
    float bx = W / 2 - 170;
    pauseBtns.clear();
    pauseBtns.push_back(mk(bx, 250, 340, 62, "Resume", [this] { paused = false; }));
    pauseBtns.push_back(mk(bx, 324, 340, 62, "Restart level", [] { restart(); }));
    Btn m = mk(bx, 398, 340, 62, Str("Music: ") + (A::musicVol > 0 ? "on" : "off"), [this] {
      A::setMusicVol(A::musicVol > 0 ? 0 : 0.7f);
      pauseBtns[2].label = Str("Music: ") + (A::musicVol > 0 ? "on" : "off");
    });
    m.color = "#4a9ad8"; pauseBtns.push_back(m);
    Btn mm = mk(bx, 472, 340, 62, "Main menu", [] { if (G::spec.endless) { endGame(); return; } setState("title"); });
    mm.color = "#8a5a2b"; pauseBtns.push_back(mm);
    focusFirst(pauseBtns);
  }
  void input(float dt) override {
    auto& m = I::mouse;
    if (paused) {
      runButtons(pauseBtns);
      if (::Main::state == "play" && (I::hit("pause") || I::hit("back"))) paused = false;
      return;
    }
    if (!G::lost.empty() || !G::result.empty()) return;
    if (m.clicked && inR(m, G::MENU_BTN)) { pause(); return; }
    if (G::roundBreak && G::continueBtn) {
      navigate({*G::continueBtn});
      if (m.clicked && inR(m, *G::continueBtn)) {
        A::sfx("menuOk");
        if (G::spec.laststand) G::nextRound();
        else { Arg a; a.round = true; setState("choose", a); }
      }
      return;
    }
    bool consumed = G::input(dt);
    if (!consumed && (I::pressed.count("KeyP") || I::pad.pressed.count(9) || (I::pressed.count("Escape") && !G::tool))) pause();
  }
  void update(float dt) override {
    if (paused) return;
    G::update(dt);
    if (!G::lost.empty() && !lostT) lostT = 0.01f;
    if (lostT) { lostT += dt; if (lostT > 1.6f) { lostT = 0; setState("gameover"); return; } }
    if (G::result == "won") setState("result");
  }
  void draw(Canvas& c) override {
    c.save();
    if (G::shake > 0.3f) c.translate(U::rand(-G::shake, G::shake), U::rand(-G::shake, G::shake));
    G::drawBoard(c);
    c.restore();
    G::drawHud(c);
    if (paused) {
      c.fillStyle(rgba(0, 0, 0, 0.55f)); c.fillRect(0, 0, W, H);
      D::panel(c, W / 2 - 220, 150, 440, 420);
      D::text(c, "Paused", W / 2, 205, 44, "#5a3a17", Align::Center, D::plain());
      drawButtons(c, pauseBtns);
    }
    cursor(c);
  }
};
static Play* playState = nullptr;
void UI::pausePlay() { if (playState) playState->pause(); }
bool UI::paused() { return ::Main::state == "play" && playState && playState->paused; }

/* ================= RESULT (award) ================= */
static const char* NOTES[] = {
  "Dear neighbor,\nwe would love to drop by tonight for a snack. Please leave the door open.\n\nWarm regards, the zombies",
  "Dear homeowner,\nwe hear you have a pool. We have brought our rubber rings.\n\nSee you soon, the zombies",
  "Dear friend,\nit is getting very foggy. Do not worry, we can smell our way to your brains.\n\nThe zombies",
  "Hello up there,\nwe are coming over the roof next. We have ladders. And a catapult.\n\nYours, the zombies",
};
struct Result : State {
  Btns btns;
  float t = 0;
  Str msg, kind;
  int money = 0;
  void enter(const Arg&) override {
    const Spec& spec = current->spec;
    t = 0; msg.clear(); kind = spec.award.empty() ? "money" : spec.award; money = 0;
    if (spec.mode == "adventure") {
      bool first = spec.L >= Save::adv;
      if (first) Save::adv = spec.L + 1;
      if (!first && PLANTS.count(kind)) kind = "money";
      if (kind == "note") msg = spec.L / 10 < 4 ? NOTES[spec.L / 10] : "";
    } else if (spec.mode == "mini") Save::mini.insert(current->item->id);
    else if (spec.mode == "puzzle") Save::puzzle.insert(current->item->id);
    else if (spec.mode == "survival" || spec.survival) Save::surv.insert(current->item->id);
    if (kind == "money") { money = 250; Save::addCoins(250); }
    if (kind == "trophy") { money = 1000; Save::addCoins(1000); }
    Save::save();
    A::SayOpt o; o.force = true;
    A::say(PLANTS.count(kind) ? "You got a new plant!" : kind == "trophy" ? "You won! The garden is safe." : "Level complete!", o);
    build();
  }
  void build() {
    const Spec& spec = current->spec;
    btns.clear();
    bool next = spec.mode == "adventure" && spec.L < 49;
    if (next) { int L = spec.L + 1; btns.push_back(mk(W / 2 + 20, 590, 300, 66, "Next level", [L] { UI::startSpec(ADVENTURE[L], "adventure"); })); }
    Btn m = mk(next ? W / 2 - 320 : W / 2 - 150, 590, 300, 66, "Menu", [spec] { setState(spec.mode == "adventure" ? "adventure" : current->from.empty() ? "title" : current->from); });
    m.color = "#8a5a2b";
    btns.push_back(m);
    focusFirst(btns);
  }
  void input(float) override { if (t > 0.8f) runButtons(btns); }
  void update(float dt) override { t += dt; }
  void draw(Canvas& c) override {
    G::drawBoard(c);
    c.fillStyle(rgba(255, 250, 220, std::min(0.85f, t))); c.fillRect(0, 0, W, H);
    if (t < 0.6f) return;
    D::panel(c, 240, 60, 800, 500, "#f8f0d8");
    if (PLANTS.count(kind)) {
      const PlantDef& d = P(kind);
      D::text(c, "You got a new plant!", W / 2, 120, 44, "#ffe14a");
      c.save(); c.translate(W / 2, 330); c.scale(1.8, 1.8); Plant p = G::dummyPlant(kind); d.draw(c, p); c.restore();
      D::text(c, d.name, W / 2, 380, 36, "#5a3a17", Align::Center, D::plain());
      D::para(c, d.desc, 330, 410, 620, 22, "#3a2a10");
      D::text(c, "Cost: " + std::to_string(d.cost) + " sun", W / 2, 500, 22, "#7a5a2a", Align::Center, D::body(900));
    } else if (kind == "note") {
      D::text(c, "You found a note!", W / 2, 120, 44, "#ffe14a");
      D::rr(c, 360, 160, 560, 350, 6, "#fffbe8", D::OUT, 3);
      D::para(c, msg, 390, 190, 500, 24, "#3a3a6a", 1.35f);
    } else if (kind == "trophy") {
      D::text(c, "Victory!", W / 2, 120, 56, "#ffe14a");
      D::poly(c, {W / 2 - 60, 170, W / 2 + 60, 170, W / 2 + 40, 260, W / 2 - 40, 260}, "#ffd23a", D::OUT, 4);
      D::rr(c, W / 2 - 12, 260, 24, 40, 4, "#e8b020", D::OUT, 3); D::rr(c, W / 2 - 50, 300, 100, 26, 6, "#a87a10", D::OUT, 3);
      D::para(c, "Dr. Zed and his robot are beaten. Your garden is safe… for now. Everything is unlocked: try the mini-games, puzzles and survival levels.", 330, 360, 620, 22, "#3a2a10");
    } else {
      D::text(c, "Level complete!", W / 2, 140, 52, "#ffe14a");
      D::ellipse(c, W / 2, 310, 70, 62, "#c8a050", D::OUT, 4); D::rr(c, W / 2 - 22, 232, 44, 26, 8, "#a88030", D::OUT, 4);
      D::text(c, "$", W / 2, 314, 60, "#6a4a10", Align::Center, D::plain());
    }
    if (money) D::text(c, "+$" + std::to_string(money), W / 2, 540, 28, "#3a8a1a", Align::Center, D::plain());
    drawButtons(c, btns);
    cursor(c);
  }
};

/* ================= HIGH SCORES (endless survival) ================= */
namespace HS {
struct Entry { Str name; int flags; Str date; };
static std::vector<Entry> list() {
  std::vector<Entry> l;
  std::istringstream in(Store::getStr("hs", ""));
  Str line;
  while (std::getline(in, line)) {
    size_t a = line.find('|'), b = line.find('|', a + 1);
    if (b == Str::npos) continue;
    l.push_back({line.substr(0, a), std::atoi(line.c_str() + a + 1), line.substr(b + 1)});
  }
  return l;
}
static void store(const std::vector<Entry>& l) {
  Str s;
  for (auto& e : l) s += e.name + "|" + std::to_string(e.flags) + "|" + e.date + "\n";
  Store::set("hs", s);
}
static int rank(int v) {
  auto l = list();
  int i = -1;
  for (size_t k = 0; k < l.size(); k++) if (v > l[k].flags) { i = (int)k; break; }
  if (l.size() < 10) return i < 0 ? (int)l.size() : i;
  return i;
}
static int add(const Str& name, int flags) {
  auto l = list();
  char date[16];
  time_t now = time(nullptr);
  std::strftime(date, sizeof date, "%Y-%m-%d", std::localtime(&now));
  l.push_back({name, flags, date});
  std::stable_sort(l.begin(), l.end(), [](const Entry& a, const Entry& b) { return a.flags > b.flags; });
  if (l.size() > 10) l.resize(10);
  store(l);
  for (size_t k = 0; k < l.size(); k++) if (l[k].name == name && l[k].flags == flags) return (int)k;
  return -1;
}
}  // namespace HS

/* ================= GAME OVER ================= */
static void endGame() {
  const Spec& spec = current->spec;
  if (spec.endless) {
    const ListItem* it = current->item;
    int score = spec.vase ? G::streak : spec.izombie ? G::streak : G::flagsDone;
    if (score > (Save::best.count(it->id) ? Save::best[it->id] : 0)) { Save::best[it->id] = score; Save::save(); }
    if (spec.survival && score > 0 && HS::rank(score) >= 0) { Arg a; a.score = score; setState("nameentry", a); return; }
    if (spec.survival) { setState("highscores"); return; }
  }
  setState(current->from == "adventure" ? "adventure" : current->from.empty() ? "title" : current->from);
}
struct GameOver : State {
  Btns btns;
  float t = 0;
  void enter(const Arg&) override {
    t = 0;
    A::jingle("gameover");
    A::SayOpt o; o.force = true;
    A::say(G::lost == "brains" ? "The zombies ate your brains!" : "Game over", o);
    btns.clear();
    btns.push_back(mk(W / 2 - 320, 520, 300, 66, current->spec.endless ? "Play again" : "Try again", [] { restart(); }));
    Btn m = mk(W / 2 + 20, 520, 300, 66, "Menu", [] { endGame(); }); m.color = "#8a5a2b"; btns.push_back(m);
    focusFirst(btns);
  }
  void input(float) override { if (t > 1) runButtons(btns); }
  void update(float dt) override { t += dt; G::t += dt; }
  void draw(Canvas& c) override {
    G::drawBoard(c);
    c.fillStyle(rgba(20, 0, 0, std::min(0.7f, t))); c.fillRect(0, 0, W, H);
    float s = std::min(1.f, t * 1.5f);
    c.save(); c.translate(W / 2, 300); c.scale(s, s); c.rotate(std::sin(t * 3) * 0.03f);
    D::TextOpt o; o.lw = 16;
    if (G::lost == "brains") { D::text(c, "THE ZOMBIES", 0, -60, 90, "#9ae04a", Align::Center, o); D::text(c, "ATE YOUR BRAINS!", 0, 40, 90, "#9ae04a", Align::Center, o); }
    else D::text(c, G::lost.empty() ? "Game over" : G::lost, 0, 0, 64, "#ffe14a");
    c.restore();
    const Spec& spec = current->spec;
    if (spec.endless) D::text(c, spec.survival ? "Flags survived: " + std::to_string(G::flagsDone) : "Streak: " + std::to_string(G::streak), W / 2, 450, 32, "#fff");
    if (t > 1) drawButtons(c, btns);
    cursor(c);
  }
};

/* ================= ALMANAC ================= */
static const std::map<Str, int> ZKNOWN = {{"walker", 0}, {"flag", 9}, {"cone", 2}, {"pole", 5}, {"bucket", 7}, {"paper", 10}, {"door", 12}, {"football", 15}, {"dancer", 17}, {"backup", 17},
  {"floatie", 20}, {"snorkel", 22}, {"zamboni", 25}, {"bobsled", 26}, {"dolphin", 27}, {"jack", 30}, {"balloon", 32}, {"miner", 35}, {"pogo", 37}, {"yeti", 39}, {"bungee", 40},
  {"ladder", 42}, {"catapult", 45}, {"giant", 47}, {"imp", 47}, {"redeye", 49}, {"peahead", 22}, {"nuthead", 22}, {"zed", 49}};
struct Almanac : State {
  Btns btns;
  Str tab = "plants", sel;
  void enter(const Arg&) override { A::playSong("shop"); build(); focusFirst(btns); }
  void build() {
    btns.clear();
    Strs have = Save::plants();
    int p = Save::progress();
    const Strs& ids = tab == "plants" ? PLANT_ORDER : ZOMBIE_ORDER;
    int cols = 8;
    float s = 72;
    for (size_t i = 0; i < ids.size(); i++) {
      const Str& id = ids[i];
      bool known;
      if (tab == "plants") known = U::has(have, id) || (!P(id).upgradeOf.empty() && U::has(have, P(id).upgradeOf));
      else { auto k = ZKNOWN.find(id); known = Save::unlockAll || p > (k == ZKNOWN.end() ? 99 : k->second) || id == "walker"; }
      Btn b = mk(40 + (i % cols) * (s + 6), 120 + (i / cols) * (s + 6), s, s, "");
      b.id = id; b.known = known; b.custom = true; b.kind = "cell";
      btns.push_back(b);
    }
    Btn a = mk(40, 50, 200, 52, "Plants", [this] { tab = "plants"; sel.clear(); build(); }); a.color = tab == "plants" ? "#6fbf3a" : "#8a8a7a"; btns.push_back(a);
    Btn z = mk(252, 50, 200, 52, "Zombies", [this] { tab = "zombies"; sel.clear(); build(); }); z.color = tab == "zombies" ? "#6fbf3a" : "#8a8a7a"; btns.push_back(z);
    btns.push_back(backBtn("title"));
    if (sel.empty()) sel = btns[0].id;
  }
  void input(float) override {
    auto b = runButtons(btns);
    if (b && b->kind == "cell") sel = b->id;
    for (auto& x : btns) if (x.kind == "cell" && inR(I::mouse, x) && I::lastDevice != "mouse") { sel = x.id; break; }
    if (I::hit("back")) { A::sfx("menuBack"); setState("title"); }
  }
  void draw(Canvas& c) override {
    backdrop(c, (float)::Main::drawTime, 0.7f);
    D::text(c, "Almanac", W - 330, 70, 50, "#fff");
    for (auto& b : btns) {
      if (b.kind != "cell") continue;
      bool s = sel == b.id;
      D::rr(c, b.x, b.y, b.w, b.h, 10, s ? "#f8e8a8" : b.known ? "#e8dcb8" : "#6a6a5a", s ? "#fff" : D::OUT, s ? 4 : 2.5f);
      c.save(); c.clipRect(b.x + 2, b.y + 2, b.w - 4, b.h - 4);
      if (!b.known) D::text(c, "?", b.x + b.w / 2, b.y + b.h / 2, 34, "#aaa");
      else if (tab == "plants") G::drawPlantIcon(c, b.id, b.x + b.w / 2, b.y + b.h - 8, P(b.id).wide ? 0.3f : 0.48f);
      else if (Gfx::fitZombie(c, b.id, b.x + 4, b.y + 4, b.w - 8, b.h - 8, false)) {}
      else if (b.id == "zed") BossAI::drawZed(c, b.x + b.w / 2, b.y + b.h + 10, 0.42f);
      c.restore();
    }
    // detail
    const Btn* b = nullptr;
    for (auto& x : btns) if (x.id == sel && x.kind == "cell") { b = &x; break; }
    D::panel(c, 690, 110, 560, 560, "#f8f0d8");
    if (b && b->known) {
      if (tab == "plants") {
        const PlantDef& d = P(b->id);
        D::rr(c, 790, 130, 360, 240, 16, G::night ? "#2e5a32" : "#77c447", D::OUT, 3);
        c.save(); c.translate(970 - (d.wide ? 50 : 0), 340); c.scale(1.6, 1.6); Plant p = G::dummyPlant(b->id); d.draw(c, p); c.restore();
        D::text(c, d.name, 970, 400, 34, "#5a3a17", Align::Center, D::plain());
        float y = D::para(c, d.desc, 720, 425, 500, 21, "#3a2a10");
        D::para(c, d.stats + ".", 720, y + 4, 500, 19, "#6a4a1a");
        D::text(c, "Cost: " + std::to_string(d.cost), 720, 630, 22, "#3a2a10", Align::Left, D::body(900));
        D::text(c, Str("Recharge: ") + (d.recharge >= 50 ? "very slow" : d.recharge >= 30 ? "slow" : "fast"), 900, 630, 22, "#3a2a10", Align::Left, D::body(900));
        if (!d.upgradeOf.empty()) D::text(c, "Upgrade · sold by Gus", 1210, 600, 16, "#a85a10", Align::Right, D::body(900));
      } else {
        const ZombieDef& d = Z(b->id);
        D::rr(c, 790, 130, 360, 240, 16, "#7d8085", D::OUT, 3);
        c.save(); c.clipRect(792, 132, 356, 236);
        if (!Gfx::fitZombie(c, b->id, 806, 144, 328, 212, true) && b->id == "zed") BossAI::drawZed(c, 970, 360, 1.2f);
        c.restore();
        D::text(c, d.name, 970, 400, 34, "#5a3a17", Align::Center, D::plain());
        D::para(c, d.desc, 720, 425, 500, 21, "#3a2a10");
        D::text(c, "Toughness: " + d.tough, 720, 630, 22, "#3a2a10", Align::Left, D::body(900));
      }
    } else D::text(c, "Not discovered yet", 970, 380, 30, "#8a7a5a", Align::Center, D::plain());
    Btns plain;
    for (auto& x : btns) if (!x.custom) plain.push_back(x);
    drawButtons(c, plain);
    cursor(c);
  }
};

/* ================= SHOP ================= */
struct ShopItem { Str id, name, desc, plant, icon; int price = 0; bool locked = false; };
struct Shop : State {
  Btns btns;
  std::vector<ShopItem> items;
  Str msg;
  int sel = -1;
  float talkT = 0;
  void enter(const Arg&) override { A::playSong("shop"); msg = "Welcome, neighbor! Have a look around."; talkT = 1.6f; build(); focusFirst(btns); }
  void build() {
    items.clear();
    int p = Save::progress();
    Strs have = Save::plants();
    static const std::map<int, int> SLOT_PRICE = {{6, 750}, {7, 3000}, {8, 10000}, {9, 25000}};
    if (Save::slotsN < 10) items.push_back({"slot", "Seed slot #" + std::to_string(Save::slotsN + 1), "One more seed packet to take into battle.", "", "slot", SLOT_PRICE.at(Save::slotsN)});
    for (auto& u : UPGRADES) {
      const PlantDef& d = P(u);
      if (Save::owned.count(u)) continue;
      items.push_back({u, d.name, d.desc, u, "", d.price, !U::has(have, d.upgradeOf)});
    }
    if (!Save::owned.count("poolCleaner")) items.push_back({"poolCleaner", "Pool Cleaners", "Protect the pool lanes like lawn mowers do.", "", "", 1000, p < 20});
    if (!Save::owned.count("roofCleaner")) items.push_back({"roofCleaner", "Roof Cleaners", "Protect the roof lanes like lawn mowers do.", "", "", 3000, p < 40});
    btns.clear();
    for (size_t i = 0; i < items.size(); i++) {
      Btn b = mk(420 + (i % 4) * 206, 120 + (i / 4) * 170, 194, 158, "");
      b.custom = true; b.kind = "item"; b.disabled = items[i].locked; b.focusable = true; b.shopIdx = (int)i;
      btns.push_back(b);
    }
    btns.push_back(backBtn("title"));
  }
  void buy(const ShopItem& it) {
    if (Save::coins < it.price) { msg = "You need more money for that one."; A::sfx("deny"); return; }
    Save::coins -= it.price;
    if (it.id == "slot") Save::slotsN++;
    else Save::owned.insert(it.id);
    Save::save();
    A::sfx("coin");
    msg = "Pleasure doing business with you!";
    A::SayOpt o; o.pitch = 1.1f;
    A::say("Thank you!", o);
    talkT = 1.2f;
    build();
  }
  void input(float) override {
    auto b = runButtons(btns);
    if (b && b->kind == "item") { ShopItem it = items[b->shopIdx]; buy(it); }
    sel = -1;
    for (auto& x : btns) if (x.kind == "item" && inR(I::mouse, x)) { sel = x.shopIdx; break; }
    if (I::hit("back")) { A::sfx("menuBack"); setState("title"); }
  }
  void update(float dt) override { if (talkT > 0) talkT -= dt; }
  void draw(Canvas& c) override {
    backdrop(c, (float)::Main::drawTime, 0.55f);
    // Gus, the neighbor
    float t = deco.t;
    bool talk = talkT > 0;
    c.save(); c.translate(205, 690); c.scale(2.05, 2.05 * (1 + std::sin(t * 2.2f) * 0.008f));
    Gfx::spr(c, talk && std::sin(t * 9) > -0.6f ? "gus_talk" : "gus"); c.restore();
    D::rr(c, 40, 140, 340, 120, 18, "#fffbe8", D::OUT, 3);
    D::poly(c, {180, 258, 220, 258, 196, 290}, "#fffbe8", nullptr, 0);
    D::para(c, sel >= 0 && sel < (int)items.size() ? items[sel].desc : msg, 60, 158, 300, 19, "#3a2a10");
    D::text(c, "Gus's Garden Shop", 210, 70, 34, "#fff");
    D::rr(c, W - 250, 30, 220, 50, 12, "rgba(0,0,0,0.45)", nullptr, 0);
    D::coin(c, W - 222, 55, "gold", 0);
    D::text(c, "$" + U::fmt(Save::coins), W - 120, 56, 26, "#ffe14a");
    int n = 0;
    for (auto& b : btns) {
      if (b.kind != "item") continue;
      n++;
      const ShopItem& it = items[b.shopIdx];
      bool hov = inR(I::mouse, b);
      float up = hov ? 3 : 0;
      D::rr(c, b.x, b.y - up, b.w, b.h, 14, it.locked ? "#7a7a6a" : "#f2e6b7", D::OUT, 3);
      if (it.locked) { D::text(c, "Sold out… for now", b.x + b.w / 2, b.y + b.h / 2, 16, "#ddd"); continue; }
      if (!it.plant.empty()) G::drawPlantIcon(c, it.plant, b.x + b.w / 2, b.y + 100, P(it.plant).wide ? 0.35f : 0.65f);
      else if (it.icon == "slot") { D::PacketOpt o; o.showCost = false; D::packet(c, "pea", b.x + b.w / 2 - 31, b.y + 14, o); }
      else D::mower(c, b.x + b.w / 2 + 10, b.y + 96, it.id == "poolCleaner" ? "pool" : "roof");
      D::text(c, it.name, b.x + b.w / 2, b.y + 120, it.name.size() > 14 ? 15 : 18, "#5a3a17", Align::Center, D::plain());
      D::text(c, "$" + U::fmt(it.price), b.x + b.w / 2, b.y + 144, 18, Save::coins >= it.price ? "#2a7a1a" : "#a83020", Align::Center, D::body(900));
    }
    if (n == 0) D::text(c, "You bought everything!", 840, 300, 34, "#fff");
    Btns plain;
    for (auto& x : btns) if (!x.custom) plain.push_back(x);
    drawButtons(c, plain);
    cursor(c);
  }
};

/* ================= OPTIONS ================= */
struct Options : State {
  Btns btns;
  bool confirm = false;
  Str pct[2];
  void enter(const Arg&) override { confirm = false; build(); focusFirst(btns); }
  void build() {
    float x = W / 2 - 300, w = 600, h = 56;
    auto pc = [](float v) { return std::to_string((int)std::lround(v * 100)) + " %"; };
    btns.clear();
    btns.push_back(mk(x, 130, 120, h, "−", [this] { A::setMusicVol(U::clamp(A::musicVol - 0.1f, 0, 1)); build(); }));
    btns.push_back(mk(x + w - 120, 130, 120, h, "+", [this] { A::setMusicVol(U::clamp(A::musicVol + 0.1f, 0, 1)); build(); }));
    btns.push_back(mk(x, 200, 120, h, "−", [this] { A::setSfxVol(U::clamp(A::sfxVol - 0.1f, 0, 1)); build(); A::sfx("sun"); }));
    btns.push_back(mk(x + w - 120, 200, 120, h, "+", [this] { A::setSfxVol(U::clamp(A::sfxVol + 0.1f, 0, 1)); build(); A::sfx("sun"); }));
    btns.push_back(mk(x, 270, w, h, Str("Voice: ") + (A::voiceOn ? "on" : "off"), [this] { A::setVoice(!A::voiceOn); build(); }));
    Btn b = mk(x, 340, w, h, Str("Collect sun and coins automatically: ") + (::Main::autoCollect ? "on" : "off"), [this] { ::Main::autoCollect = !::Main::autoCollect; Store::setBool("autoCollect", ::Main::autoCollect); build(); });
    b.size = 22; btns.push_back(b);
    b = mk(x, 410, w, h, Str("Keep the screen awake: ") + (::Main::keepAwake ? "on" : "off"), [this] { ::Main::keepAwake = !::Main::keepAwake; Store::setBool("keepAwake", ::Main::keepAwake); build(); });
    b.size = 24; btns.push_back(b);
    btns.push_back(mk(x, 480, w, h, "Fullscreen (F)", [] { ::Main::toggleFullscreen(); }));
    b = mk(x, 550, 290, h, Str("Unlock everything: ") + (Save::unlockAll ? "on" : "off"), [this] { Save::unlockAll = !Save::unlockAll; Save::save(); build(); });
    b.size = 20; b.color = "#4a9ad8"; btns.push_back(b);
    b = mk(x + 310, 550, 290, h, confirm ? "Really reset?" : "Reset progress", [this] { if (confirm) { Save::reset(); confirm = false; } else confirm = true; build(); });
    b.size = 22; b.color = "#c84a3a"; btns.push_back(b);
    btns.push_back(backBtn("title"));
    pct[0] = pc(A::musicVol); pct[1] = pc(A::sfxVol);
  }
  void input(float) override { runButtons(btns); if (I::hit("back")) { A::sfx("menuBack"); setState("title"); } }
  void draw(Canvas& c) override {
    backdrop(c, (float)::Main::drawTime, 0.65f);
    title(c, "Options", 70, 56);
    drawButtons(c, btns);
    D::text(c, "Music " + pct[0], W / 2, 158, 26, "#fff");
    D::text(c, "Effects " + pct[1], W / 2, 228, 26, "#fff");
    cursor(c);
  }
};

/* ================= HELP ================= */
struct Help : State {
  Btns btns;
  void enter(const Arg&) override { btns = {backBtn("title")}; focusFirst(btns); }
  void input(float) override { runButtons(btns); if (::Main::state == "help" && (I::hit("back") || I::hit("click"))) { A::sfx("menuBack"); setState("title"); } }
  void draw(Canvas& c) override {
    backdrop(c, (float)::Main::drawTime, 0.7f);
    title(c, "How to play", 60, 52);
    D::panel(c, 60, 100, 560, 520, "#f8f0d8");
    D::panel(c, 660, 100, 560, 520, "#f8f0d8");
    D::text(c, "The garden", 340, 140, 28, "#5a3a17", Align::Center, D::plain());
    D::para(c, "Zombies walk in from the street on the right. Stop them before they reach your house.\n\nCollect sun by clicking it. Pick a seed packet, then click a tile to plant it. Packets need time to recharge.\n\nEvery lane has one lawn mower as a last line of defense. Mushrooms sleep in daylight unless you wake them with a Wake Bean. On water, plant a Lily Raft first; on the roof, a Clay Pot. Straight shots from the left half of the roof hit the slope, so catapult plants work best up there.\n\nCoins dropped by zombies buy upgrades and seed slots in Gus's shop.", 90, 170, 500, 18, "#3a2a10", 1.3f);
    D::text(c, "Controls", 940, 140, 28, "#5a3a17", Align::Center, D::plain());
    D::para(c, "Mouse or touch: click (tap) everything. Right click cancels.\n\nKeyboard: arrow keys move the cursor tile by tile (up from the top row reaches the seed bank), Enter or Space clicks, 1–0 pick a packet, Q/E cycle packets, S shovel, C collect all sun and coins, P or Esc pause, M mute, F fullscreen.\n\nGamepad: left stick or D-pad moves the cursor, A clicks, B cancels, X shovel, Y collect, LB/RB cycle packets, Start pause.", 690, 170, 500, 18, "#3a2a10", 1.3f);
    drawButtons(c, btns);
    cursor(c);
  }
};

struct Highscores : State {
  Btns btns;
  int mark = -1;
  void enter(const Arg& a) override {
    mark = a.mark;
    Btn b = backBtn("list");
    b.act = [] { setState("list", kindArg("survival")); };
    btns = {b};
    focusFirst(btns);
  }
  void input(float) override { runButtons(btns); if (::Main::state == "highscores" && I::hit("back")) setState("list", kindArg("survival")); }
  void draw(Canvas& c) override {
    backdrop(c, (float)::Main::drawTime, 0.7f);
    title(c, "Endless Survival · Best gardeners", 70, 46);
    D::panel(c, W / 2 - 330, 110, 660, 520, "#f8f0d8");
    auto l = HS::list();
    if (l.empty()) D::text(c, "No entries yet", W / 2, 360, 30, "#8a7a5a", Align::Center, D::plain());
    for (size_t i = 0; i < l.size(); i++) {
      float y = 160 + i * 46;
      const char* col = (int)i == mark ? "#c84a10" : "#3a2a10";
      D::text(c, std::to_string(i + 1) + ".", W / 2 - 270, y, 26, col, Align::Left, D::plain());
      D::text(c, l[i].name, W / 2 - 210, y, 26, col, Align::Left, D::plain());
      D::text(c, std::to_string(l[i].flags) + " flags", W / 2 + 270, y, 26, col, Align::Right, D::plain());
    }
    drawButtons(c, btns);
    cursor(c);
  }
};

static const char* KEYS[] = {"ABCDEFGHIJ", "KLMNOPQRST", "UVWXYZ0123", "456789 .-!"};
struct NameEntry : State {
  Btns btns;
  Str name;
  int score = 0;
  void enter(const Arg& a) override {
    score = a.score; name = Store::getStr("lastName", "");
    btns.clear();
    for (int r = 0; r < 4; r++)
      for (int c = 0; c < 10; c++) {
        char ch = KEYS[r][c];
        Btn b = mk(W / 2 - 330 + c * 66, 300 + r * 62, 58, 52, ch == ' ' ? "␣" : Str(1, ch), [this, ch] { if (name.size() < 10) name += ch; });
        b.size = 24;
        btns.push_back(b);
      }
    Btn d = mk(W / 2 - 330, 300 + 4 * 62, 190, 52, "Delete", [this] { if (!name.empty()) name.pop_back(); }); d.size = 22; d.color = "#c84a3a"; btns.push_back(d);
    Btn s = mk(W / 2 - 124, 300 + 4 * 62, 250, 52, "Save", [this] { save(); }); s.size = 24; btns.push_back(s);
    Btn k = mk(W / 2 + 142, 300 + 4 * 62, 190, 52, "Skip", [] { setState("highscores"); }); k.size = 22; k.color = "#8a5a2b"; btns.push_back(k);
    focusFirst(btns);
  }
  void save() {
    Str n = name;
    while (!n.empty() && n.back() == ' ') n.pop_back();
    while (!n.empty() && n.front() == ' ') n.erase(0, 1);
    if (n.empty()) n = "GARDENER";
    Store::set("lastName", n);
    Arg a; a.mark = HS::add(n, score);
    setState("highscores", a);
  }
  void input(float) override {
    for (auto& ch : I::typed) {
      if (ch.size() != 1) continue;
      char c = (char)std::toupper((unsigned char)ch[0]);
      if (((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ' || c == '.' || c == '-' || c == '!') && name.size() < 10) name += c;
    }
    if (I::pressed.count("Backspace") && !name.empty()) name.pop_back();
    if (I::pressed.count("Enter") || I::pressed.count("NumpadEnter")) { save(); return; }
    navigate(btns);
    if (I::mouse.clicked && I::lastDevice != "keyboard")
      for (auto& b : btns) if (inR(I::mouse, b)) { A::sfx("menuMove"); auto act = b.act; act(); break; }
  }
  void draw(Canvas& c) override {
    backdrop(c, (float)::Main::drawTime, 0.7f);
    title(c, "New high score!", 80, 56);
    D::text(c, std::to_string(score) + " flags survived", W / 2, 150, 30, "#ffe14a");
    D::rr(c, W / 2 - 250, 200, 500, 70, 14, "#fffbe8", D::OUT, 3);
    D::text(c, name + (std::sin(::Main::clock() * 5) > 0 ? "_" : ""), W / 2, 236, 40, "#3a2a10", Align::Center, D::plain());
    drawButtons(c, btns);
    cursor(c);
  }
};

// test mode (--auto): pick plants at random and start
void UI::autoChoose() {
  auto* c = dynamic_cast<Choose*>(::Main::get("choose"));
  if (!c || ::Main::state != "choose") return;
  Strs pool = c->avail;
  U::shuffle(pool);
  // something that makes sun first, and the bases the lawn needs
  std::stable_sort(pool.begin(), pool.end(), [](const Str& a, const Str& b) {
    auto rank = [](const Str& id) { return id == "sunbloom" || id == "dawn" || id == "lily" || id == "pot" ? 0 : P(id).instant || !P(id).upgradeOf.empty() ? 2 : 1; };
    return rank(a) < rank(b);
  });
  c->picked.clear();
  for (auto& id : pool) if ((int)c->picked.size() < std::min(c->slots, (int)c->avail.size())) c->picked.push_back(id);
  c->go();
}

void UI::init() {
  registerState("title", new Title());
  registerState("adventure", new Adventure());
  registerState("list", new List());
  registerState("choose", new Choose());
  playState = new Play();
  registerState("play", playState);
  registerState("result", new Result());
  registerState("gameover", new GameOver());
  registerState("almanac", new Almanac());
  registerState("shop", new Shop());
  registerState("options", new Options());
  registerState("help", new Help());
  registerState("highscores", new Highscores());
  registerState("nameentry", new NameEntry());
}
}  // namespace GS
