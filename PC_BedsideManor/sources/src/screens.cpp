// BEDSIDE MANOR (native): the shared screens (counterpart of js/screens.js): title menu, options, controls,
// highscores and name entry, and the drawing helpers and menus all screens use.
#include <cmath>
#include <ctime>
#include <sstream>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "states.h"
#include "store.h"

namespace I = Input;

namespace BM {
namespace UI {
/* ---------- drawing helpers ---------- */
void txt(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color, Align align, bool outline) {
  ctx.font(600, size, Family::Comic); ctx.textAlign(align); ctx.textBaseline(Baseline::Middle);
  if (outline) { ctx.lineJoin(BL_STROKE_JOIN_ROUND); ctx.lineWidth(std::max(3.f, size / 6)); ctx.strokeStyle(OUT); ctx.strokeText(s, x, y); }
  ctx.fillStyle(color); ctx.fillText(s, x, y);
}
// a title text filled with a gradient (the logo)
void txtGrad(Canvas& ctx, const std::string& s, float x, float y, float size, const Grad& g) {
  ctx.font(600, size, Family::Comic); ctx.textAlign(Align::Center); ctx.textBaseline(Baseline::Middle);
  ctx.lineJoin(BL_STROKE_JOIN_ROUND); ctx.lineWidth(std::max(3.f, size / 6)); ctx.strokeStyle(OUT); ctx.strokeText(s, x, y);
  ctx.fillStyle(g); ctx.fillText(s, x, y);
}
void bodyText(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color, Align align) {
  ctx.font(700, size, Family::Body); ctx.textAlign(align); ctx.textBaseline(Baseline::Middle);
  ctx.lineJoin(BL_STROKE_JOIN_ROUND); ctx.lineWidth(std::max(3.f, size / 6)); ctx.strokeStyle(OUT); ctx.strokeText(s, x, y);
  ctx.fillStyle(color); ctx.fillText(s, x, y);
}
void panel(Canvas& ctx, float x, float y, float w, float h) {
  ctx.fillStyle("rgba(24,40,58,0.88)"); ctx.beginPath(); ctx.roundRect(x, y, w, h, 14); ctx.fill();
  ctx.strokeStyle("rgba(160,220,215,0.75)"); ctx.lineWidth(3); ctx.stroke();
}
float wrap(Canvas& ctx, const std::string& s, float x, float y, float maxW, float lh, float size, const char* col) {
  ctx.font(600, size, Family::Body); ctx.textAlign(Align::Left); ctx.textBaseline(Baseline::Middle); ctx.fillStyle(col);
  std::string line, w;
  float yy = y;
  std::istringstream in(s);
  while (in >> w) {
    std::string t = line.empty() ? w : line + " " + w;
    if (ctx.measureText(t) > maxW && !line.empty()) { ctx.fillText(line, x, yy); line = w; yy += lh; }
    else line = t;
  }
  if (!line.empty()) ctx.fillText(line, x, yy);
  return yy + lh;
}
bool inRect(float mx, float my, float x, float y, float w, float h) { return mx >= x && mx <= x + w && my >= y && my <= y + h; }

/* ---------- menus ---------- */
std::string selCol(float t) { char b[48]; std::snprintf(b, sizeof b, "rgba(59,179,168,%.3f)", 0.85f + 0.08f * std::sin(t * 5)); return b; }
static std::vector<Item*> visible(Menu& m) {
  std::vector<Item*> v;
  for (auto& it : m.items) if (!it.hidden || !it.hidden()) v.push_back(&it);
  return v;
}
void menuInput(Menu& m) {
  auto items = visible(m);
  int n = (int)items.size();
  if (m.sel >= n) m.sel = 0;
  if (I::hit("up")) { m.sel = (m.sel + n - 1) % n; A::sfx("menuMove"); }
  if (I::hit("down")) { m.sel = (m.sel + 1) % n; A::sfx("menuMove"); }
  int hi = -1;
  for (int i = 0; i < n; i++) if (inRect(I::mouse.x, I::mouse.y, m.cx - m.w / 2, m.y + i * (m.h + m.gap), m.w, m.h)) hi = i;
  if (I::mouse.moved && hi >= 0 && hi != m.sel) { m.sel = hi; A::sfx("menuMove"); }
  Item& it = *items[m.sel];
  if (it.adjust) {
    if (I::hit("left")) it.adjust(-1);
    if (I::hit("right")) it.adjust(1);
    if (I::mouse.wheel && hi == m.sel) it.adjust(I::mouse.wheel > 0 ? -1 : 1);
  }
  if (I::hit("confirm") || (I::mouse.clicked && hi == m.sel && hi >= 0)) {
    if (it.action) { A::sfx("menuOk"); it.action(); }
    else if (it.adjust) it.adjust(1);
  }
}
void menuDraw(Canvas& ctx, Menu& m, float t) {
  auto items = visible(m);
  for (int i = 0; i < (int)items.size(); i++) {
    float y = m.y + i * (m.h + m.gap);
    bool sel = i == m.sel;
    if (sel) { ctx.fillStyle(selCol(t)); ctx.beginPath(); ctx.roundRect(m.cx - m.w / 2, y, m.w, m.h, 14); ctx.fill(); }
    txt(ctx, items[i]->label(), m.cx, y + m.h / 2 + 2, sel ? 33 : 30, sel ? "#ffffff" : "#f4f8fb");
  }
}
static std::function<std::string()> fixed(const char* s) { return [s] { return std::string(s); }; }

/* ---------- highscores (top 10, "name|score|level|date" per line) ---------- */
struct Entry { std::string name; long long score; std::string stage, date; };
static const Entry HS_DEFAULT[10] = {{"DR QUACK", 300000, "1", ""}, {"MATRON", 240000, "1", ""}, {"NURSE PRIM", 190000, "1", ""}, {"DR PILLS", 150000, "1", ""},
                                     {"DR SNIFF", 120000, "1", ""}, {"PORTER", 90000, "1", ""}, {"DR PLASTER", 70000, "1", ""}, {"DR SPLINT", 50000, "1", ""},
                                     {"INTERN", 30000, "1", ""}, {"PATIENT", 10000, "1", ""}};
static std::vector<Entry> hsList() {
  std::vector<Entry> l;
  std::istringstream in(Store::getStr("scores", ""));
  std::string line;
  while (std::getline(in, line)) {
    std::vector<std::string> p;
    std::string part;
    std::istringstream ls(line);
    while (std::getline(ls, part, '|')) p.push_back(part);
    if (p.size() < 2) continue;
    l.push_back({p[0], std::atoll(p[1].c_str()), p.size() > 2 ? p[2] : "", p.size() > 3 ? p[3] : ""});
  }
  if (l.empty()) l.assign(HS_DEFAULT, HS_DEFAULT + 10);
  return l;
}
static int hsRank(long long score) {
  if (score <= 0) return -1;
  auto l = hsList();
  int i = 0;
  while (i < (int)l.size() && l[i].score >= score) i++;
  return i < 10 ? i : -1;
}
static int hsAdd(const std::string& name, long long score, const std::string& stage) {
  auto l = hsList();
  char d[16] = "";
  std::time_t now = std::time(nullptr);
  std::strftime(d, sizeof d, "%Y-%m-%d", std::localtime(&now));
  l.push_back({name, score, stage, d});
  int pos = (int)l.size() - 1;
  // stable sort by score as Array.sort, keeping track of the new entry
  std::vector<int> idx(l.size());
  for (size_t i = 0; i < idx.size(); i++) idx[i] = (int)i;
  std::stable_sort(idx.begin(), idx.end(), [&](int a, int b) { return l[a].score > l[b].score; });
  std::ostringstream o;
  int at = -1;
  for (int k = 0; k < (int)idx.size() && k < 10; k++) {
    const Entry& e = l[idx[k]];
    if (idx[k] == pos) at = k;
    o << e.name << '|' << e.score << '|' << e.stage << '|' << e.date << '\n';
  }
  Store::set("scores", o.str());
  return at;
}

void finishRun() {
  if (run && !run->cheated && !cheat && hsRank(run->score) >= 0) Main::setState("nameentry");
  else Main::setState("highscores");
}

/* ---------- title (the native version starts here, with QUIT as the last entry) ---------- */
struct Title : State {
  float t = 0;
  Menu menu;
  Title() {
    // the entries come from game.cpp (continue, new game ...); QUIT is added there as the last one
    menu.y = 316; menu.h = 48; menu.gap = 6;  // 330 / 50 / 8 in the browser, which has one entry less
  }
  void enter(const Arg&) override { titleEnter(); t = 0; A::playSong("title"); Main::setCursor(true); }
  void input(float) override { menuInput(menu); }
  void update(float dt) override { t += dt; }
  void draw(Canvas& ctx) override {
    back(ctx, t, "title");
    logo(ctx, t, 190);
    menuDraw(ctx, menu, t);
    bodyText(ctx, "Arrows / W S + Enter · mouse · gamepad", W / 2, 690, 20, "#e6eef4");
    bodyText(ctx, "CC-BY-SA 3.0 wagiminator.github.io", W - 14, H - 12, 13, "#e6eef4", Align::Right);
    if (cheat) { ctx.fillStyle("#ffd040"); ctx.beginPath(); ctx.arc(W - 20, 20, 5, 0, U::TAU); ctx.fill(); }
  }
};

/* ---------- options ---------- */
static bool optionsFromPlay = false, controlsFromPlay = false;
bool fromPlay() { return (Main::state == "options" && optionsFromPlay) || (Main::state == "controls" && controlsFromPlay); }
struct Options : State {
  float t = 0;
  std::string backTo = "title";
  Menu menu;
  static std::string num(float v) { return std::to_string((int)std::lround(v * 10)); }
  Options() {
    menu.items = {
      {[] { return "MUSIC  ◂ " + num(A::musicVol) + " ▸"; }, nullptr, [](int d) { A::setMusicVol(U::clamp(std::round(A::musicVol * 10 + d) / 10, 0, 1)); A::sfx("menuMove"); }, nullptr},
      {[] { return "SOUND  ◂ " + num(A::sfxVol) + " ▸"; }, nullptr, [](int d) { A::setSfxVol(U::clamp(std::round(A::sfxVol * 10 + d) / 10, 0, 1)); A::sfx("menuOk"); }, nullptr},
      {[] { return std::string("VOICE  ◂ ") + (A::voiceOn ? "ON" : "OFF") + " ▸"; }, nullptr,
       [](int) { A::setVoice(!A::voiceOn); if (A::voiceOn) A::say("Welcome to Bedside Manor.", {1, 1, true}); }, nullptr},
      {fixed("TOGGLE FULLSCREEN"), [] { Main::toggleFullscreen(); }, nullptr, nullptr},
      {fixed("BACK"), [this] { leave(); }, nullptr, nullptr}};
    menu.y = 230;
  }
  void enter(const Arg& a) override { t = 0; backTo = a.back.empty() ? "title" : a.back; menu.sel = 0; optionsFromPlay = backTo == "play"; }
  void leave() { if (backTo == "play") { Arg a; a.resume = true; Main::setState("play", a); } else Main::setState(backTo); }
  void input(float) override { if (I::hit("back")) { A::sfx("menuBack"); leave(); return; } menuInput(menu); }
  void update(float dt) override { t += dt; }
  void draw(Canvas& ctx) override {
    back(ctx, t, "menu");
    txt(ctx, "OPTIONS", W / 2, 130, 64, "#ffd36b");
    menuDraw(ctx, menu, t);
    bodyText(ctx, "Left / right changes a value · Esc goes back", W / 2, 680, 22, "#e6eef4");
  }
};

/* ---------- controls ---------- */
struct Controls : State {
  float t = 0;
  std::string backTo = "title";
  void enter(const Arg& a) override { t = 0; backTo = a.back.empty() ? "title" : a.back; controlsFromPlay = backTo == "play"; }
  void input(float) override {
    if (t > 0.2f && (I::hit("back") || I::hit("confirm") || I::mouse.clicked)) {
      A::sfx("menuBack");
      if (backTo == "play") { Arg a; a.resume = true; Main::setState("play", a); } else Main::setState(backTo);
    }
  }
  void update(float dt) override { t += dt; }
  void draw(Canvas& ctx) override {
    back(ctx, t, "menu");
    txt(ctx, "HOW TO PLAY", W / 2, 60, 52, "#ffd36b");
    struct Col { const char* title; std::vector<std::pair<const char*, const char*>> rows; };
    static const Col cols[3] = {
      {"MOUSE", {{"left click", "build · select"}, {"left drag", "draw a room"}, {"right drag", "move the view"}, {"right click", "cancel"}, {"wheel", "zoom"}}},
      {"KEYBOARD", {{"W A S D / arrows", "move the view"}, {"Q / E", "zoom"}, {"Space · 1 2 3", "pause · speed"}, {"R", "turn an object"}, {"Esc", "cancel · menu"}, {"F5", "save"}}},
      {"HOSPITAL", {{"reception", "+ receptionist"}, {"GP's office", "+ doctor"}, {"diagnosis", "exam · scope"}, {"cures", "pharmacy & co."}, {"operations", "ward + theatre"}, {"HOSPITAL window", "bank · prices"}}},
    };
    float cw = (W - 80) / 3;
    for (int k = 0; k < 3; k++) {
      float x = 40 + k * cw;
      panel(ctx, x + 8, 110, cw - 16, 400);
      txt(ctx, cols[k].title, x + cw / 2, 145, 30, "#ffd36b");
      for (size_t i = 0; i < cols[k].rows.size(); i++) {
        bodyText(ctx, cols[k].rows[i].first, x + 28, 190 + i * 32.f, 20, "#ffd36b", Align::Left);
        bodyText(ctx, cols[k].rows[i].second, x + cw - 28, 190 + i * 32.f, 20, "#ffffff", Align::Right);
      }
    }
    panel(ctx, 48, 526, W - 96, 136);
    wrap(ctx, "Patients register at the reception, see the GP, go on to a diagnosis room if the doctor is not sure, then need the right treatment room. Drag a rectangle for a room, click a wall for the door and place its equipment. Faxes bring emergencies, visitors, epidemics and pay demands; the HOSPITAL window holds the bank, the prices, the policy and the research. Hungry people need a cafeteria and a cook, operations need a ward and two surgeons, and a consultant teaches in the training room. Seven hospitals, each bigger and harder than the last – or a sandbox with your own settings.",
         72, 550, W - 144, 22, 17, "#ffffff");
    bodyText(ctx, "Press any button", W / 2, 694, 20, "#e6eef4");
  }
};

/* ---------- highscores ---------- */
struct Highscores : State {
  float t = 0;
  int mark = -1;
  void enter(const Arg& a) override { t = 0; mark = a.mark; A::playSong("title"); Main::setCursor(true); }
  void input(float) override { if (t > 0.4f && (I::hit("confirm") || I::hit("back") || I::mouse.clicked)) { A::sfx("menuBack"); Main::setState("title"); } }
  void update(float dt) override { t += dt; }
  void draw(Canvas& ctx) override {
    back(ctx, t, "menu");
    txt(ctx, "FINEST HOSPITALS", W / 2, 66, 60, "#ffd36b");
    panel(ctx, W / 2 - 420, 116, 840, 524);
    bodyText(ctx, "RANK", W / 2 - 340, 146, 20, "#e6eef4"); bodyText(ctx, "NAME", W / 2 - 250, 146, 20, "#e6eef4", Align::Left);
    bodyText(ctx, "LEVEL", W / 2 + 120, 146, 20, "#e6eef4"); bodyText(ctx, "SCORE", W / 2 + 360, 146, 20, "#e6eef4", Align::Right);
    auto l = hsList();
    for (int i = 0; i < (int)l.size(); i++) {
      float y = 190 + i * 44.f;
      bool mk = i == mark && (int)std::floor(t * 4) % 2 == 0;
      const char* col = mk ? "#ffe040" : i == 0 ? "#ffd36b" : "#ffffff";
      txt(ctx, std::to_string(i + 1) + ".", W / 2 - 340, y, 28, col);
      txt(ctx, l[i].name, W / 2 - 250, y, 28, col, Align::Left);
      bodyText(ctx, l[i].stage.empty() ? "-" : l[i].stage, W / 2 + 120, y, 22, col);
      txt(ctx, U::fmt((double)l[i].score), W / 2 + 360, y, 28, col, Align::Right);
    }
    bodyText(ctx, "Press any button", W / 2, 680, 22, "#e6eef4");
  }
};

/* ---------- name entry ---------- */
static const char* KEYS[4] = {"ABCDEFGHIJ", "KLMNOPQRST", "UVWXYZ0123", "456789.-! "};
struct Cell { std::string ch; float x, y, w, h; };
struct NameEntry : State {
  float t = 0;
  std::string name;
  int sel = 0, rank = 0;
  void enter(const Arg&) override {
    t = 0; name = Store::getStr("lastName", ""); sel = 0; rank = hsRank(run->score);
    A::playSong("title"); Main::setCursor(true);
    A::say("A new record! The patients will talk about this for years.", {1, 1, true});
  }
  std::vector<Cell> cells() {
    std::vector<Cell> out;
    for (int rr = 0; rr < 4; rr++)
      for (int c = 0; KEYS[rr][c]; c++) out.push_back({std::string(1, KEYS[rr][c]), W / 2 - 330 + c * 66, 320 + rr * 62.f, 58, 52});
    out.push_back({"DEL", W / 2 - 330, 568, 190, 52}); out.push_back({"SAVE", W / 2 - 124, 568, 250, 52}); out.push_back({"SKIP", W / 2 + 142, 568, 190, 52});
    return out;
  }
  // the name counts characters (Ä Ö Ü are one each)
  static int len(const std::string& s) { int n = 0; for (unsigned char c : s) if ((c & 0xC0) != 0x80) n++; return n; }
  static void pop(std::string& s) { while (!s.empty()) { unsigned char c = s.back(); s.pop_back(); if ((c & 0xC0) != 0x80) break; } }
  void press(const std::string& ch) {
    if (ch == "DEL") { pop(name); A::sfx("menuBack"); }
    else if (ch == "SAVE") save();
    else if (ch == "SKIP") { A::sfx("menuBack"); Main::setState("highscores"); }
    else if (len(name) < 10) { name += ch; A::sfx("menuMove"); }
  }
  void save() {
    std::string n = name;
    while (!n.empty() && n.back() == ' ') n.pop_back();
    while (!n.empty() && n.front() == ' ') n.erase(n.begin());
    if (n.empty()) n = "PLAYER";
    Store::set("lastName", n);
    int pos = hsAdd(n, run->score, stageLabel());
    A::sfx("menuOk");
    Arg a; a.mark = pos;
    Main::setState("highscores", a);
  }
  void input(float) override {
    for (auto& ch : I::typed) {
      std::string c = ch;
      if (c.size() == 1) c[0] = (char)std::toupper((unsigned char)c[0]);
      else if (c == "ä") c = "Ä"; else if (c == "ö") c = "Ö"; else if (c == "ü") c = "Ü";
      bool okc = (c.size() == 1 && (std::isupper((unsigned char)c[0]) || std::isdigit((unsigned char)c[0]) || std::string(" .-!").find(c[0]) != std::string::npos)) || c == "Ä" || c == "Ö" || c == "Ü";
      if (okc && len(name) < 10) { name += c; A::sfx("menuMove"); }
    }
    if (I::pressed.count("Backspace")) { pop(name); A::sfx("menuBack"); }
    if (I::pressed.count("Enter") || I::pressed.count("NumpadEnter")) { save(); return; }
    if (I::pressed.count("Escape")) { A::sfx("menuBack"); Main::setState("highscores"); return; }
    auto cs = cells();
    static const int PADDIR[4] = {12, 13, 14, 15};
    auto nav = [&](const char* d, int k, const char* key) { return I::rep.count(key) || I::pad.dir.count(d) || I::pad.pressed.count(PADDIR[k]); };
    auto rowOf = [](int i) { return i >= 40 ? 4 : i / 10; };
    auto colOf = [](int i) { return i >= 40 ? i - 40 : i % 10; };
    int s = sel;
    if (nav("right", 3, "ArrowRight")) s = s >= 40 ? 40 + ((s - 40 + 1) % 3) : rowOf(s) * 10 + ((colOf(s) + 1) % 10);
    if (nav("left", 2, "ArrowLeft")) s = s >= 40 ? 40 + ((s - 40 + 2) % 3) : rowOf(s) * 10 + ((colOf(s) + 9) % 10);
    if (nav("down", 1, "ArrowDown")) s = s >= 40 ? std::min(9, (s - 40) * 4) : s >= 30 ? 40 + std::min(2, (int)std::floor(colOf(s) / 3.4)) : s + 10;
    if (nav("up", 0, "ArrowUp")) s = s >= 40 ? 30 + (s - 40) * 4 : s < 10 ? 40 + std::min(2, (int)std::floor(s / 3.4)) : s - 10;
    if (s != sel) { sel = s; A::sfx("menuMove"); }
    int hi = -1;
    for (int i = 0; i < (int)cs.size(); i++) if (inRect(I::mouse.x, I::mouse.y, cs[i].x, cs[i].y, cs[i].w, cs[i].h)) hi = i;
    if (I::mouse.moved && hi >= 0) sel = hi;
    if (I::pad.pressed.count(0) || (I::mouse.clicked && hi >= 0)) press(cs[sel].ch);
    if (I::pad.pressed.count(1)) press("DEL");
    if (I::pad.pressed.count(9)) save();
  }
  void update(float dt) override { t += dt; }
  void draw(Canvas& ctx) override {
    back(ctx, t, "menu");
    txt(ctx, "NEW HIGHSCORE", W / 2, 70, 56, "#ffd36b");
    bodyText(ctx, "Rank " + std::to_string(rank + 1) + " with " + U::fmt((double)run->score) + " points", W / 2, 130, 30, "#ffffff");
    bodyText(ctx, "Enter your name to join the list – or skip it.", W / 2, 166, 24, "#e6eef4");
    panel(ctx, W / 2 - 260, 200, 520, 80);
    txt(ctx, name + (len(name) < 10 && (int)std::floor(t * 2.5f) % 2 ? "_" : " "), W / 2, 242, 40, "#ffffff");
    auto cs = cells();
    for (int i = 0; i < (int)cs.size(); i++) {
      const Cell& c = cs[i];
      bool s = i == sel;
      ctx.fillStyle(s ? selCol(t).c_str() : c.ch.size() > 1 ? "rgba(255,255,255,0.25)" : "rgba(0,0,0,0.45)");
      ctx.beginPath(); ctx.roundRect(c.x, c.y, c.w, c.h, 10); ctx.fill();
      ctx.strokeStyle(s ? "#ffffff" : "rgba(255,255,255,0.4)"); ctx.lineWidth(2); ctx.stroke();
      txt(ctx, c.ch == " " ? "␣" : c.ch, c.x + c.w / 2, c.y + c.h / 2 + 2, c.ch.size() > 1 ? 22 : 28, "#ffffff");
    }
    bodyText(ctx, "Type with the keyboard · Enter saves · Esc skips · Gamepad: A types, B deletes, Start saves", W / 2, H - 30, 20, "#e6eef4");
  }
};

static Title* titleState = nullptr;
Menu& titleMenu() { return titleState->menu; }
void init() {
  registerState("title", titleState = new Title());
  registerState("options", new Options());
  registerState("controls", new Controls());
  registerState("highscores", new Highscores());
  registerState("nameentry", new NameEntry());
}
}  // namespace UI
}  // namespace BM
