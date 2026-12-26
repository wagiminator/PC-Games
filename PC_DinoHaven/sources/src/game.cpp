// DINO HAVEN (native): interface, controls, theme, campaign, sandbox, saving and the play states (counterpart of js/game.js)
#include <cmath>
#include <ctime>
#include <fstream>
#include <sstream>
#include "paths.h"
#include "audio.h"
#include "game.h"
#include "input.h"
#include "prof.h"
#include "render.h"
#include "sim.h"
#include "states.h"
#include "store.h"
#include <SDL3/SDL.h>

namespace I = Input;

namespace DH {
const char* OUT = "#10140c";
bool cheat = false;
std::unique_ptr<Run> run;
using namespace Sim;
using UI::txt; using UI::bodyText; using UI::panel; using UI::wrap; using UI::Menu; using UI::menuInput; using UI::menuDraw;
static const char* GOLD = "#f2c14e";
static const char* SOFT = "#dfe8d4";
static const std::vector<std::string> PARK = {"park", "park2", "park3", "park4"};  // the park music, one song after another
static void speak(const std::string& s, bool force = false) { A::SayOpt o; o.force = force; A::say(s, o); }
static bool inRect(float x, float y, float w, float h) { return UI::inRect(I::mouse.x, I::mouse.y, x, y, w, h); }
static bool inRectP(float mx, float my, float x, float y, float w, float h) { return UI::inRect(mx, my, x, y, w, h); }
static std::string money(double v) { return std::isinf(v) ? "∞" : U::fmt(v); }

std::string stageLabel() { Park* p = S(); return p && p->campaign ? std::to_string(p->level + 1) : "-"; }
void onCheat(bool on) { if (on && S() && !S()->demo) S()->money += 100000; }

/* ---------- the title backdrop: a small demo park that runs by itself ---------- */
static bool inGame = false;
static double demoLast = -1, demoAcc = 0;
void back(Canvas& ctx, float t, const std::string& kind) {
  Park* s = S();
  if (!s || (!s->demo && !inGame)) { demo(); R::cam.z = 1.15; R::centerOn(S()->camI, S()->camJ); }
  if (S()->demo) {
    // the browser version runs one step per drawn frame; here steps of 1/60 s by the clock, whatever the display rate
    double now = Main::clock();
    if (demoLast < 0 || now - demoLast > 0.25) demoLast = now - 1 / 60.0;
    demoAcc += now - demoLast; demoLast = now;
    for (int n = 0; demoAcc >= 1 / 60.0 && n < 4; n++) { Sim::update(1 / 60.0); demoAcc -= 1 / 60.0; }
    if (demoAcc > 1 / 60.0) demoAcc = 0;
    auto p = R::iso(S()->camI + std::sin(t * 0.05) * 4, S()->camJ + std::cos(t * 0.04) * 3);
    R::cam.x = p[0]; R::cam.y = p[1];
  }
  R::draw(ctx, t);
  ctx.fillStyle(kind == "menu" ? "rgba(8,16,10,0.62)" : "rgba(8,16,10,0.35)"); ctx.fillRect(0, 0, W, H);
}
void logo(Canvas& ctx, float, float y) {
  ctx.save(); ctx.translate(W / 2, y);
  Grad g = linear(0, -50, 0, 40); g.stop(0, "#ffe3a0"); g.stop(1, "#d48a2a");
  UI::txtGrad(ctx, "DINO HAVEN", 0, 0, 104, g);
  ctx.restore();
  bodyText(ctx, "BUILD  ·  BREED  ·  BEWARE", W / 2, y + 74, 24, "#e8efd8");
}

/* ---------- saving: one slot for the campaign, one for the sandbox (files in the data folder) ---------- */
static std::string saveFile(const std::string& slot) { return Store::folder() + "save_" + slot + ".txt"; }
static std::string readSave(const std::string& slot) {
  std::ifstream f(osPath(saveFile(slot)), std::ios::binary);
  if (!f) return "";
  std::stringstream ss; ss << f.rdbuf();
  return ss.str();
}
struct SaveInfo { int level = -1, day = 0, N = 0; long long saved = 0; };
static std::optional<SaveInfo> saveInfo(const std::string& slot) {
  std::string d = readSave(slot);
  if (d.empty()) return std::nullopt;
  SaveInfo si;
  std::istringstream in(d);
  std::string line;
  bool ok = false;
  while (std::getline(in, line)) {
    if (line.rfind("level ", 0) == 0) si.level = std::atoi(line.c_str() + 6);
    else if (line.rfind("day ", 0) == 0) si.day = std::atoi(line.c_str() + 4);
    else if (line.rfind("N ", 0) == 0) { si.N = std::atoi(line.c_str() + 2); ok = true; }
    else if (line.rfind("saved ", 0) == 0) si.saved = std::atoll(line.c_str() + 6);
  }
  if (!ok) return std::nullopt;
  return si;
}
static std::string dateOf(long long t) { std::time_t tt = (std::time_t)t; char b[40]; std::strftime(b, sizeof b, "%Y-%m-%d %H:%M", std::localtime(&tt)); return b; }
static void flash(const std::string& s);
static bool saveGame(bool quiet) {
  Park* s = S();
  if (!s || s->demo || !s->over.empty()) return false;
  std::string slot = s->sandbox ? "sandbox" : "campaign", tmp = saveFile(slot) + ".tmp";
  bool ok = false;
  {
    std::ofstream f(osPath(tmp), std::ios::binary);
    if (f) { f << serialize(); ok = (bool)f; }
  }
  if (ok) ok = SDL_RenamePath(tmp.c_str(), saveFile(slot).c_str());
  if (!quiet) { if (ok) { flash("Game saved"); A::sfx("menuOk"); } else { flash("Could not save – the data folder is not writable"); A::sfx("deny"); } }
  return ok;
}
static void startSession(const std::string& greeting);
static bool loadGame(const std::string& slot) {
  std::string d = readSave(slot);
  if (d.empty() || !Sim::load(d)) return false;
  run = std::make_unique<Run>();
  run->cheated = cheat || slot == "sandbox";
  startSession(slot == "sandbox" ? "Welcome back to your sandbox!" : "Welcome back to " + LEVELS[S()->level].name + "!");
  return true;
}
static int progress() { return (int)Store::getNum("campaign", 0); }  // number of islands completed

/* ---------- game session ---------- */
struct Sel { DP dino; GP guest; BP b; int fence = -1, region = -1; bool any() const { return dino || guest || b || fence >= 0 || region >= 0; } };
static std::string tool = "select", cat = "build", panelMode;
static bool flipB = false;
static Sel sel;
struct Drag { int a[2]; };
static std::optional<Drag> drag;
static int speed = 1;
static double lastStars = 0;
struct RDown { float x, y, moved; };
static std::optional<RDown> rdown;
static std::optional<std::array<int, 2>> hover;
static float lastMouse[2] = {0, 0};
struct Toast { double t; Fin f; };
static std::optional<Toast> toast;
struct Msg { std::string s; double t; };
static std::optional<Msg> lastMsg;
static int view = 0;
struct HoverInfo { double cost; std::string why; size_t n; };
static std::optional<HoverInfo> hoverInfo;

static void newGame(Opts opts) {
  run = std::make_unique<Run>();
  run->cheated = cheat || opts.sandbox;
  newPark(-1, opts);
  if (cheat) S()->money += 100000;
  const Level* L = S()->campaign ? &LEVELS[S()->level] : nullptr;
  startSession(L ? "Island " + std::to_string(S()->level + 1) + ": " + L->name + ". " + L->text : "Welcome to your sandbox island!");
}
static void startSession(const std::string& greeting) {
  Park& s = *S();
  R::clearFx(); R::flash = 0;
  R::cam.z = 1; R::centerOn(s.camI, s.camJ);
  tool = "select"; cat = "build"; sel = Sel(); panelMode.clear(); speed = 1; lastStars = s.stars; toast.reset(); inGame = true; view = 0;
  Sim::onNews = [](const std::string& text, const std::string& kind) {
    A::sfx(kind == "alarm" ? "siren" : "news");
    if (kind == "alarm" && text.find("escaped") != std::string::npos) speak("Warning! A dinosaur has escaped!", true);
  };
  Sim::onEvent = [](const std::string& e, const EventArg& o) {
    if (e == "roar") { const std::string& s = o.d->sp; A::sfx(s == "raptor" || s == "dilo" || s == "galli" || s == "pachy" ? "roarSmall" : "roar"); }
    if (e == "break") A::sfx("crash");
    if (e == "scream") A::sfx("scream");
    if (e == "horn") A::sfx("horn");
    if (e == "storm") { A::sfx("thunder"); speak("A storm is coming!"); }
    if (e == "dart") A::sfx("dart");
    if (e == "coin") { R::text(o.x, o.y, "+$" + U::fmt(o.v), "rgba(150,255,120,A)", o.z + 26); A::sfx("coin"); }
  };
  Sim::onMonth = [](const Fin& f) {
    double inc = f.entry + f.shops + f.rides, exp = f.build + f.upkeep + f.food + f.other + f.staff;
    toast = Toast{0, f};
    A::sfx("month");
    News n; n.text = "Month " + std::to_string(f.month + 1) + " closed: income $" + U::fmt(inc) + ", costs $" + U::fmt(exp); n.kind = "info";
    S()->news.insert(S()->news.begin(), n);
    if (S()->over.empty()) saveGame(true);  // autosave every month
  };
  Main::setState("play");
  A::playSong("park");
  Main::later(0.4f, [greeting] { speak(greeting); });
}

/* ---------- toolbar: categories and their items ---------- */
struct Cat { std::string k, name, icon; std::vector<std::string> items; };
static std::vector<Cat> CATS;
static const float BAR = 74, CB = 52, IB = 44;
struct Btn { float x, y, w, h; };
static Btn catBtn(size_t n) { return {10 + n * (CB + 4), H - BAR + 6, CB, BAR - 12}; }
static float ITEM_X() { return 10 + CATS.size() * (CB + 4) + 14; }
struct ItemBtn { std::string k; Btn b; };
static std::vector<ItemBtn> itemButtons() {
  std::vector<ItemBtn> out;
  for (auto& c : CATS) if (c.k == cat) for (size_t n = 0; n < c.items.size(); n++) out.push_back({c.items[n], {ITEM_X() + n * (IB + 4), H - BAR + 15, IB, IB}});
  return out;
}
static bool lineKind(const std::string& k) { return k == "path" || k == "fence" || k == "terra" || k == "demolish" || k == "deco"; }
static bool locked(const std::string& k) { return !avail(k); }
static void drawIcon(Canvas& c, const std::string& k, float x, float y, float s) {
  const Item& it = item(k);
  float cx = x + s / 2, cy = y + s / 2;
  auto dia = [&](const char* col, const char* edge) {
    c.beginPath(); c.moveTo(cx, cy - 9); c.lineTo(cx + 17, cy); c.lineTo(cx, cy + 9); c.lineTo(cx - 17, cy); c.closePath(); c.fillStyle(col); c.fill();
    if (edge) { c.strokeStyle(edge); c.lineWidth(1.5); c.stroke(); }
  };
  if (k == "select") {
    c.fillStyle("#fff"); c.strokeStyle("#000"); c.lineWidth(1.5); c.beginPath(); c.moveTo(cx - 6, cy - 11); c.lineTo(cx + 8, cy + 2); c.lineTo(cx + 1, cy + 3); c.lineTo(cx + 5, cy + 11);
    c.lineTo(cx + 2, cy + 12); c.lineTo(cx - 2, cy + 4); c.lineTo(cx - 6, cy + 8); c.closePath(); c.fill(); c.stroke();
  } else if (k == "path") dia("#b8946a", "#6d5234");
  else if (k == "dig") { dia("#2f7f96", "#bfe8f0"); c.strokeStyle("#dff"); c.lineWidth(1.5); c.beginPath(); c.moveTo(cx - 8, cy); c.quadraticCurveTo(cx - 4, cy - 3, cx, cy); c.quadraticCurveTo(cx + 4, cy + 3, cx + 8, cy); c.stroke(); }
  else if (k == "fill") { dia("#d8c48c", "#8a7448"); c.fillStyle("#4a3a20"); c.beginPath(); c.moveTo(cx, cy - 8); c.lineTo(cx + 5, cy - 1); c.lineTo(cx - 5, cy - 1); c.fill(); }
  else if (k == "fence_w" || k == "fence_s") {
    bool st = k == "fence_s";
    for (int p = 0; p < 3; p++) { c.fillStyle(st ? "#9aa0a5" : "#7d5634"); c.fillRect(cx - 13 + p * 12, cy - 11, 3, 22); }
    c.strokeStyle(st ? "#d0d4d8" : "#a87a4c"); c.lineWidth(st ? 1 : 2.5);
    std::vector<float> hs = st ? std::vector<float>{-8, -3, 2, 7} : std::vector<float>{-6, 4};
    for (float h : hs) { c.beginPath(); c.moveTo(cx - 14, cy + h); c.lineTo(cx + 14, cy + h); c.stroke(); }
    if (st) { c.strokeStyle("#e0b020"); c.lineWidth(2); c.beginPath(); c.moveTo(cx - 14, cy - 11); c.lineTo(cx + 14, cy - 11); c.stroke(); }
  } else if (k == "demolish") { c.strokeStyle("#ff6a50"); c.lineWidth(4); c.lineCap(BL_STROKE_CAP_ROUND); c.beginPath(); c.moveTo(cx - 9, cy - 9); c.lineTo(cx + 9, cy + 9); c.moveTo(cx + 9, cy - 9); c.lineTo(cx - 9, cy + 9); c.stroke(); }
  else if (k == "dart") {
    c.strokeStyle("#7fd0ff"); c.lineWidth(2); c.beginPath(); c.arc(cx, cy, 11, 0, U::TAU);
    c.moveTo(cx - 15, cy); c.lineTo(cx - 5, cy); c.moveTo(cx + 5, cy); c.lineTo(cx + 15, cy); c.moveTo(cx, cy - 15); c.lineTo(cx, cy - 5); c.moveTo(cx, cy + 5); c.lineTo(cx, cy + 15); c.stroke();
  } else R::icon(c, it.kind == "dino" ? it.sp + "_w0" : !it.spr.empty() ? it.spr : k, cx, cy, s - 6);
}
static float pulse(double t) { return (float)(0.6 + 0.4 * std::sin(t * 8)); }
static bool alarm() { for (auto& d : S()->dinos) if (d->escaped && d->state != "crate") return true; return false; }
static void drawToolbar(Canvas& c, double t) {
  Park& s = *S();
  Grad g = linear(0, H - BAR, 0, H); g.stop(0, "rgba(16,26,16,0.86)"); g.stop(1, "rgba(8,14,8,0.96)");
  c.fillStyle(g); c.fillRect(0, H - BAR, W, BAR);
  c.fillStyle("rgba(200,190,140,0.5)"); c.fillRect(0, H - BAR, W, 1); c.fillRect(ITEM_X() - 8, H - BAR + 8, 1, BAR - 16);
  bool al = alarm();
  for (size_t n = 0; n < CATS.size(); n++) {
    Btn b = catBtn(n);
    bool on = CATS[n].k == cat, hov = inRect(b.x, b.y, b.w, b.h);
    c.fillStyle(on ? "rgba(196,120,40,0.9)" : hov ? "rgba(255,255,255,0.18)" : "rgba(255,255,255,0.07)");
    c.beginPath(); c.roundRect(b.x, b.y, b.w, b.h, 6); c.fill();
    drawIcon(c, CATS[n].icon, b.x + 4, b.y - 2, b.w - 8);
    std::string up = CATS[n].name; for (auto& ch : up) ch = (char)std::toupper((unsigned char)ch);
    bodyText(c, up, b.x + b.w / 2, b.y + b.h - 8, up.size() > 9 ? 8 : 9, on ? "#fff" : "#b9c4a8");
    if (CATS[n].k == "tools" && al) { c.strokeStyle(rgba(255, 70, 50, pulse(t))); c.lineWidth(2.5); c.beginPath(); c.roundRect(b.x - 1, b.y - 1, b.w + 2, b.h + 2, 7); c.stroke(); }
  }
  for (auto& ib : itemButtons()) {
    const Btn& b = ib.b;
    bool on = ib.k == tool, hov = inRect(b.x, b.y, b.w, b.h), lk = locked(ib.k);
    const Item& it = item(ib.k);
    c.fillStyle(on ? "rgba(196,120,40,0.9)" : hov ? "rgba(255,255,255,0.18)" : "rgba(255,255,255,0.07)");
    c.beginPath(); c.roundRect(b.x, b.y, b.w, b.h, 6); c.fill();
    if (on) { c.strokeStyle("#ffe0a0"); c.lineWidth(1.5); c.stroke(); }
    c.globalAlpha(lk ? 0.3 : 1); drawIcon(c, ib.k, b.x, b.y, b.w); c.globalAlpha(1);
    if (lk) { c.fillStyle(GOLD); c.font(800, 9, Family::Body); c.textAlign(Align::Center); c.textBaseline(Baseline::Alphabetic); c.fillText("ISLAND " + std::to_string(it.lv), b.x + b.w / 2, b.y + b.h - 4); }
    else if (it.kind == "dino" && s.dna[it.sp] < 50) { c.fillStyle("#7fd0ff"); c.font(800, 10, Family::Body); c.textAlign(Align::Center); c.textBaseline(Baseline::Alphabetic); c.fillText(std::to_string((int)std::floor(s.dna[it.sp])) + "% DNA", b.x + b.w / 2, b.y + b.h - 4); }
    if (ib.k == "dart" && al) { c.strokeStyle(rgba(255, 70, 50, pulse(t))); c.lineWidth(2.5); c.beginPath(); c.roundRect(b.x - 1, b.y - 1, b.w + 2, b.h + 2, 7); c.stroke(); }
  }
}
static void tooltip(Canvas& c) {
  std::string k;
  Btn b{};
  for (auto& ib : itemButtons()) if (inRect(ib.b.x, ib.b.y, ib.b.w, ib.b.h)) { k = ib.k; b = ib.b; }
  if (k.empty()) for (size_t n = 0; n < CATS.size(); n++) { Btn cb = catBtn(n); if (inRect(cb.x, cb.y, cb.w, cb.h) && CATS[n].k == "select") { k = "select"; b = cb; } }
  if (k.empty()) return;
  const Item& it = item(k);
  Park& s = *S();
  std::string info = it.info;
  if (locked(k)) info = "Becomes available on island " + std::to_string(it.lv) + ".";
  else if (it.kind == "dino") {
    const Species& p = sp(it.sp);
    info = p.info + " " + (p.diet == 'c' ? "Carnivore" : "Herbivore") + ", herd " + std::to_string(p.group[0]) + (p.group[1] > p.group[0] ? "–" + std::to_string(p.group[1]) : "") + ", DNA " + std::to_string((int)std::floor(s.dna[it.sp])) + "%.";
  }
  float w = 300, x = U::clamp(b.x + b.w / 2 - w / 2, 6, W - w - 6), y = H - BAR - 100;
  c.fillStyle("rgba(14,22,14,0.95)"); c.beginPath(); c.roundRect(x, y, w, 92, 8); c.fill(); c.strokeStyle("rgba(200,190,140,0.6)"); c.lineWidth(1); c.stroke();
  std::string up = it.name; for (auto& ch : up) ch = (char)std::toupper((unsigned char)ch);
  txt(c, up, x + 12, y + 18, 18, GOLD, Align::Left);
  if (it.cost) bodyText(c, "$" + U::fmt(it.cost) + (lineKind(it.kind) ? " / tile" : ""), x + w - 12, y + 18, 14, "#fff", Align::Right);
  wrap(c, info, x + 12, y + 42, w - 24, 17, 13, SOFT);
}

/* ---------- top bar ---------- */
static const int SPEEDS[4] = {0, 1, 2, 4};
static Btn speedBtn(int i) { return {W - 170 + i * 40.f, 7, 36, 30}; }
struct FeeBtn { int d; Btn b; };
static const FeeBtn FEEBTN[2] = {{-5, {560, 9, 26, 26}}, {5, {672, 9, 26, 26}}};
struct TopBtn { std::string k, label; Btn b; };
static const std::vector<TopBtn> TOPBTN = {{"park", "PARK", {712, 7, 66, 30}}, {"staff", "STAFF", {784, 7, 66, 30}}, {"lab", "DNA LAB", {856, 7, 86, 30}}, {"view", "VIEW", {948, 7, 66, 30}}};
static const char* VIEWS[4] = {"", "FENCES", "COMFORT", "GUESTS"};
static void star(Canvas& c, double x, double y, double r, double fill) {
  auto shape = [&] {
    c.beginPath();
    for (int i = 0; i < 10; i++) { double a = -U::PI / 2 + (i * U::PI) / 5, rr = i & 1 ? r * 0.45 : r; c.lineTo(x + std::cos(a) * rr, y + std::sin(a) * rr); }
    c.closePath();
  };
  shape();
  c.fillStyle("rgba(255,255,255,0.15)"); c.fill();
  // clip(star) + fillRect: the star again, clipped to the filled part
  if (fill > 0) { c.save(); c.clipRect(x - r, y - r, 2 * r * fill, 2 * r); c.fillStyle(GOLD); c.fill(); c.restore(); }
  c.strokeStyle("rgba(0,0,0,0.5)"); c.lineWidth(1); c.stroke();
}
static void topButton(Canvas& c, const Btn& b, bool on, const std::string& label) {
  c.fillStyle(on ? "rgba(196,120,40,0.9)" : inRect(b.x, b.y, b.w, b.h) ? "rgba(255,255,255,0.3)" : "rgba(255,255,255,0.12)");
  c.beginPath(); c.roundRect(b.x, b.y, b.w, b.h, 5); c.fill(); txt(c, label, b.x + b.w / 2, b.y + 16, 14, "#fff");
}
static void drawTop(Canvas& c) {
  Park& s = *S();
  Grad g = linear(0, 0, 0, 44); g.stop(0, "rgba(10,18,10,0.95)"); g.stop(1, "rgba(16,26,16,0.82)");
  c.fillStyle(g); c.fillRect(0, 0, W, 44); c.fillStyle("rgba(200,190,140,0.5)"); c.fillRect(0, 44, W, 1);
  txt(c, std::isinf(s.money) ? "$ ∞" : "$" + U::fmt(s.money), 14, 23, 24, s.money < 0 ? "#ff7060" : "#f6e7b0", Align::Left);
  bodyText(c, "Guests " + std::to_string(s.guests.size()), 160, 23, 15, "#fff", Align::Left);
  for (int i = 0; i < 5; i++) star(c, 254 + i * 21, 22, 9, U::clamp((float)(s.stars - i), 0, 1));
  std::string date = s.sandbox ? "Sandbox · Day " + std::to_string(s.day + 1) : s.campaign ? "Island " + std::to_string(s.level + 1) + " · Month " + std::to_string(s.month + 1) + "/" + std::to_string(s.monthsLimit) : "Month " + std::to_string(s.month + 1);
  bodyText(c, date, 370, 23, 14, SOFT, Align::Left);
  bodyText(c, "Entry $" + std::to_string(s.fee), 629, 23, 15, "#fff");
  for (auto& f : FEEBTN) {
    const Btn& b = f.b;
    c.fillStyle(inRect(b.x, b.y, b.w, b.h) ? "rgba(255,255,255,0.3)" : "rgba(255,255,255,0.12)"); c.beginPath(); c.roundRect(b.x, b.y, b.w, b.h, 5); c.fill();
    bodyText(c, f.d < 0 ? "–" : "+", b.x + b.w / 2, b.y + 14, 18, "#fff");
  }
  for (auto& b : TOPBTN) topButton(c, b.b, b.k == "view" ? view > 0 : panelMode == b.k, b.k == "view" && view ? VIEWS[view] : b.label);
  for (int i = 0; i < 4; i++) {
    Btn b = speedBtn(i);
    bool on = speed == SPEEDS[i];
    c.fillStyle(on ? "rgba(196,120,40,0.9)" : inRect(b.x, b.y, b.w, b.h) ? "rgba(255,255,255,0.3)" : "rgba(255,255,255,0.12)");
    c.beginPath(); c.roundRect(b.x, b.y, b.w, b.h, 5); c.fill();
    c.fillStyle("#fff");
    float cx = b.x + b.w / 2, cy = b.y + b.h / 2;
    if (SPEEDS[i] == 0) { c.fillRect(cx - 6, cy - 7, 4, 14); c.fillRect(cx + 2, cy - 7, 4, 14); }
    else { int n = SPEEDS[i] == 4 ? 3 : SPEEDS[i]; for (int k = 0; k < n; k++) { float x = cx - n * 4 + k * 8; c.beginPath(); c.moveTo(x, cy - 7); c.lineTo(x + 8, cy); c.lineTo(x, cy + 7); c.fill(); } }
  }
}
static void topClick(float mx, float my) {
  for (int i = 0; i < 4; i++) { Btn b = speedBtn(i); if (inRectP(mx, my, b.x, b.y, b.w, b.h)) { speed = SPEEDS[i]; A::sfx("tool"); return; } }
  for (auto& f : FEEBTN) if (inRectP(mx, my, f.b.x, f.b.y, f.b.w, f.b.h)) { setFee(S()->fee + f.d); A::sfx("tool"); return; }
  for (auto& b : TOPBTN) if (inRectP(mx, my, b.b.x, b.b.y, b.b.w, b.b.h)) {
    if (b.k == "view") { view = (view + 1) % 4; A::sfx("tool"); return; }
    panelMode = panelMode == b.k ? "" : b.k; sel = Sel(); A::sfx("select"); return;
  }
  if (inRectP(mx, my, 240, 8, 110, 28)) { panelMode = panelMode == "park" ? "" : "park"; sel = Sel(); A::sfx("select"); }
}

/* ---------- first steps, island goals, news ---------- */
struct Step { const char* text; std::function<bool(Park&)> done; };
static const std::vector<Step>& STEPS() {
  static const std::vector<Step> s = {
    {"Lay paths from the entrance", [](Park& p) { int n = 0; for (size_t k = 0; k < p.path.size(); k++) if (p.path[k] && !p.fixed[k]) n++; return n >= 16; }},
    {"Close a ring of fences", [](Park& p) { for (auto& r : p.regions) if (r.encl && !r.fenceAdj.empty()) return true; return false; }},
    {"Give the enclosure water and a feeder", [](Park& p) { for (auto& r : p.regions) if (r.encl && !r.fenceAdj.empty() && r.water && (!r.feedH.empty() || !r.feedC.empty())) return true; return false; }},
    {"Build a hatchery", [](Park&) { return hasBuilding("hatchery"); }},
    {"Hatch a dinosaur inside", [](Park& p) { return !p.dinos.empty(); }},
    {"Food, drinks and restrooms at a path", [](Park&) { return hasBuilding("food") && hasBuilding("drinks") && hasBuilding("toilet"); }},
    {"Ranger station + rangers for the feeders", [](Park& p) { for (auto& st : p.staff) if (st.role == "ranger") return true; return false; }},
  };
  return s;
}
static bool drawSteps(Canvas& c) {
  Park& s = *S();
  if (s.stepsDone || (s.campaign && s.level > 0)) return false;
  std::vector<bool> done;
  bool all = true;
  for (auto& st : STEPS()) { done.push_back(st.done(s)); all &= done.back(); }
  if (all) { s.stepsDone = true; speak("Great start! Now keep your guests and dinosaurs happy."); return false; }
  float x = 10, h = 34 + STEPS().size() * 20.f, y = H - BAR - h - 10;
  c.fillStyle("rgba(14,22,14,0.84)"); c.beginPath(); c.roundRect(x, y, 312, h, 8); c.fill();
  txt(c, "FIRST STEPS", x + 12, y + 17, 16, GOLD, Align::Left);
  for (size_t n = 0; n < STEPS().size(); n++) {
    bodyText(c, done[n] ? "✔" : "•", x + 14, y + 40 + n * 20.f, 14, done[n] ? "#90e070" : GOLD, Align::Left);
    bodyText(c, STEPS()[n].text, x + 32, y + 40 + n * 20.f, 13, done[n] ? "#8a9a80" : "#fff", Align::Left);
  }
  return true;
}
static std::string upper(std::string s) { for (auto& ch : s) ch = (char)std::toupper((unsigned char)ch); return s; }
static void drawGoals(Canvas& c) {
  Park& s = *S();
  if (!s.campaign) return;
  std::vector<GoalState> gs = s.hasGoalState ? s.goalState : goals();
  const Level& L = LEVELS[s.level];
  float x = 10, h = 52 + gs.size() * 20.f, y = H - BAR - h - 10;
  c.fillStyle("rgba(14,22,14,0.84)"); c.beginPath(); c.roundRect(x, y, 312, h, 8); c.fill();
  txt(c, "ISLAND " + std::to_string(s.level + 1) + ": " + upper(L.name), x + 12, y + 17, 15, GOLD, Align::Left);
  bodyText(c, std::to_string(std::max(0, s.monthsLimit - s.month)) + " months left", x + 300, y + 17, 12, SOFT, Align::Right);
  for (size_t n = 0; n < gs.size(); n++) {
    float yy = y + 42 + n * 20.f;
    bodyText(c, gs[n].done ? "✔" : "•", x + 14, yy, 14, gs[n].done ? "#90e070" : GOLD, Align::Left);
    bodyText(c, gs[n].text, x + 32, yy, 13, gs[n].done ? "#8a9a80" : "#fff", Align::Left);
    bodyText(c, gs[n].cur, x + 300, yy, 13, gs[n].done ? "#90e070" : SOFT, Align::Right);
  }
}
static void drawNews(Canvas& c) {
  Park& s = *S();
  float y = 58;
  for (size_t i = 0; i < s.news.size() && i < 4; i++) {
    News& n = s.news[i];
    if (n.t > 14) continue;
    double a = std::min(1.0, (14 - n.t) / 2);
    c.globalAlpha(a);
    c.font(700, 15, Family::Body);
    float w = (float)c.measureText(n.text) + 26;
    c.fillStyle(n.kind == "alarm" ? "rgba(120,24,16,0.88)" : n.kind == "warn" ? "rgba(110,70,10,0.88)" : "rgba(14,24,14,0.82)");
    c.beginPath(); c.roundRect(10, y, w, 26, 6); c.fill();
    bodyText(c, n.text, 22, y + 13, 15, "#fff", Align::Left);
    n.rect[0] = 10; n.rect[1] = y; n.rect[2] = w; n.rect[3] = 26; n.hasRect = true;
    c.globalAlpha(1); y += 31;
  }
}

/* ---------- side panel ---------- */
static const float PY = 54;
static float PX = W - 316, PW = 306;  // the DNA lab needs a wider panel
struct PanelBtn { float x, y, w, h; std::function<void()> act; };
static std::vector<PanelBtn> panelButtons;
static float panelH = 0;
static void bar(Canvas& c, float x, float y, float w, double v, const char* col, const std::string& label) {
  bodyText(c, label, x, y, 14, SOFT, Align::Left);
  c.fillStyle("rgba(255,255,255,0.12)"); c.fillRect(x + 96, y - 6, w - 96, 12);
  c.fillStyle(col); c.fillRect(x + 96, y - 6, (w - 96) * U::clamp((float)(v / 100), 0, 1), 12);
}
static void btn(Canvas& c, float x, float y, float w, const std::string& label, std::function<void()> act, const char* col = "rgba(196,120,40,0.85)", float h = 28) {
  bool hov = inRect(x, y, w, h);
  c.fillStyle(hov ? "rgba(230,150,60,0.95)" : col); c.beginPath(); c.roundRect(x, y, w, h, 6); c.fill();
  txt(c, label, x + w / 2, y + h / 2 + 1, 14, "#fff");
  panelButtons.push_back({x, y, w, h, std::move(act)});
}
static const char* checkMark(bool ok) { return ok ? "✔" : "✘"; }
static void runCheck(const Check& r, const char* okSfx = "menuOk") { if (r.ok) A::sfx(okSfx); else { A::sfx("deny"); if (!r.why.empty()) flash(r.why); } }
static int lineCount(Canvas& c, const std::string& s, float w, float size) {
  c.font(600, size, Family::Body);
  int n = 1; std::string line, word; std::istringstream in(s);
  while (in >> word) { std::string l = line.empty() ? word : line + " " + word; if (c.measureText(l) > w && !line.empty()) { n++; line = word; } else line = l; }
  return n;
}
static void frame(Canvas& c, float h, float w = 306) {
  panelH = h; PW = w; PX = W - 10 - w;
  c.fillStyle("rgba(14,22,14,0.92)"); c.beginPath(); c.roundRect(PX, PY, PW, h, 10); c.fill(); c.strokeStyle("rgba(200,190,140,0.6)"); c.lineWidth(1); c.stroke();
  float cx = PX + PW - 26, cy = PY + 8;
  bodyText(c, "✕", cx + 9, cy + 10, 16, inRect(cx, cy, 20, 20) ? GOLD : "#aaa");
  panelButtons.push_back({cx, cy, 20, 20, [] { sel = Sel(); panelMode.clear(); }});
}
static std::string pct(double v) { return std::to_string((int)std::lround(v)) + "%"; }
static void drawPanel(Canvas& c) {
  panelButtons.clear(); panelH = 0; PW = 306; PX = W - 316;
  Park& s = *S();
  if (!sel.any() && panelMode.empty()) return;
  float x = PX + 14, w = PW - 28, y = PY + 22;
  char b[160];
  if (panelMode == "park") {
    frame(c, 500);
    txt(c, "YOUR PARK", x, y, 22, GOLD, Align::Left); y += 32;
    for (int i = 0; i < 5; i++) star(c, x + 10 + i * 24, y, 10, U::clamp((float)(s.stars - i), 0, 1));
    std::snprintf(b, sizeof b, "%.1f stars", s.stars);
    bodyText(c, b, x + 130, y, 15, "#fff", Align::Left); y += 24;
    bodyText(c, "Animal appeal " + std::to_string((long)std::lround(s.dinoScore)) + "  ·  Happiness " + std::to_string((long)std::lround(s.sat)) + "%", x, y, 13, SOFT, Align::Left); y += 19;
    bodyText(c, std::string("Safety ") + (s.incidents > 0.3 ? "– recent incidents" : "good") + "  ·  Guests " + std::to_string(s.guests.size()) + " (" + std::to_string(s.guestsTotal) + " total)", x, y, 13, s.incidents > 0.3 ? "#ff9080" : SOFT, Align::Left); y += 19;
    bodyText(c, "Park value $" + U::fmt(s.value), x, y, 13, SOFT, Align::Left); y += 26;
    txt(c, "THIS MONTH", x, y, 16, GOLD, Align::Left); y += 22;
    const Fin& f = s.fin;
    const std::tuple<const char*, const char*, int> rows[8] = {{"entry", "Entry fees", 1}, {"shops", "Shops & food", 1}, {"rides", "Attractions", 1}, {"build", "Building", -1}, {"upkeep", "Upkeep", -1}, {"staff", "Wages", -1}, {"food", "Animal food", -1}, {"other", "Other", 0}};
    for (auto& [k, l, sg] : rows) {
      double v = const_cast<Fin&>(f).at(k);
      bodyText(c, l, x, y, 13, SOFT, Align::Left);
      bodyText(c, std::string(sg < 0 ? "-" : "") + "$" + U::fmt(v), PX + PW - 14, y, 13, sg > 0 ? "#a8e090" : sg < 0 ? "#ffb0a0" : "#fff", Align::Right); y += 18;
    }
    y += 8; txt(c, "GUESTS THINK", x, y, 16, GOLD, Align::Left); y += 22;
    auto th = s.thoughts;
    std::stable_sort(th.begin(), th.end(), [](auto& a, auto& b) { return a.second > b.second; });
    if (th.empty()) bodyText(c, "–", x, y, 13, SOFT, Align::Left);
    for (size_t i = 0; i < th.size() && i < 4; i++) { bodyText(c, "“" + th[i].first + "”", x, y, 13, "#fff", Align::Left); y += 18; }
    y += 8;
    if (s.storm > 0) { bodyText(c, "Storm – steel fences have no power", x, y, 13, "#ffb070", Align::Left); y += 18; }
    if (s.vip) bodyText(c, "A travel writer is visiting the park", x, y, 13, GOLD, Align::Left);
    return;
  }
  if (panelMode == "staff") {
    frame(c, 384);
    txt(c, "STAFF", x, y, 22, GOLD, Align::Left); y += 30;
    for (auto& st : STAFF) {
      int n = 0; for (auto& p : s.staff) if (p.role == st.key) n++;
      bool has = hasBuilding(st.at);
      R::icon(c, st.spr + "_f0", x + 12, y + 14, 30);
      txt(c, upper(st.name), x + 34, y + 4, 15, has ? "#fff" : "#888", Align::Left);
      bodyText(c, "$" + std::to_string((int)st.wage) + "/month · " + std::to_string(n) + " hired", x + 34, y + 23, 12, SOFT, Align::Left);
      std::string role = st.key;
      btn(c, x + w - 64, y + 2, 28, "–", [role] { fire(role); A::sfx("menuBack"); }, "rgba(110,60,40,0.85)");
      btn(c, x + w - 30, y + 2, 28, "+", [role] { runCheck(hire(role)); });
      y += 40;
      bodyText(c, has ? st.info : "Needs a " + item(st.at).name + ".", x + 34, y - 2, 12, has ? "#aab4a0" : "#ff9a80", Align::Left);
      y += 24;
    }
    double wages = 0; for (auto& p : s.staff) wages += staff(p.role).wage;
    bodyText(c, "Wages: $" + U::fmt(wages) + " per month", x, y + 4, 14, "#fff", Align::Left);
    return;
  }
  if (panelMode == "lab") {
    std::vector<std::string> cols[2];
    size_t n = 0;
    for (auto& p : SPECIES) if (avail(p.key)) { cols[p.diet == 'c' ? 1 : 0].push_back(p.key); n++; }
    // many species: herbivores and carnivores side by side
    const bool two = n > 14;
    if (!two) { cols[0].clear(); for (auto& p : SPECIES) if (avail(p.key)) cols[0].push_back(p.key); }
    frame(c, 96 + (two ? 20 : 0) + std::max(cols[0].size(), two ? cols[1].size() : 0) * 30.f, two ? 28 + 278 * 2 + 22 : 306);
    const float x0 = PX + 14;
    txt(c, "DNA LAB", x0, y, 22, GOLD, Align::Left);
    btn(c, PX + PW - 134, y - 12, 96, "ALMANAC", [] { Arg a; a.back = "play"; a.run = true; Main::setState("almanac", a); }, "rgba(40,90,120,0.9)", 24); y += 24;
    bool labs = hasBuilding("lab");
    if (s.exped) bodyText(c, "Expedition: " + sp(s.exped->sp).name + ", " + std::to_string((int)std::ceil(s.exped->t / DAY)) + " days left", x0, y, 13, "#7fd0ff", Align::Left);
    else bodyText(c, labs ? "Expeditions find fossils: +16–30% DNA" : "Build a research lab for expeditions", x0, y, 13, labs ? SOFT : "#ff9a80", Align::Left);
    y += 20;
    for (int q = 0; q < (two ? 2 : 1); q++) {
      const float x = x0 + q * 300;
      float yy = y;
      if (two) { txt(c, q ? "CARNIVORES" : "HERBIVORES", x, yy + 4, 14, GOLD, Align::Left); yy += 20; }
      for (auto& k : cols[q]) {
        double d = s.dna[k];
        R::icon(c, k + "_w0", x + 14, yy + 10, 26);
        bodyText(c, sp(k).name, x + 32, yy + 4, 13, "#fff", Align::Left);
        c.fillStyle("rgba(255,255,255,0.12)"); c.fillRect(x + 32, yy + 14, 110, 6);
        c.fillStyle(d >= 50 ? "#70c060" : "#7fd0ff"); c.fillRect(x + 32, yy + 14, (110 * d) / 100, 6);
        c.fillStyle("#fff"); c.fillRect(x + 32 + 55, yy + 12, 1, 10);
        bodyText(c, std::to_string((int)std::floor(d)) + "%", x + 150, yy + 17, 12, d >= 50 ? "#90e070" : "#7fd0ff", Align::Left);
        if (d < 100 && labs && !s.exped) btn(c, x + w - 92, yy - 2, 92, "$" + U::fmt(expCost(k)), [k] { runCheck(expedition(k)); }, "rgba(40,90,120,0.9)", 24);
        yy += 30;
      }
    }
    return;
  }
  if (!sel.any()) return;
  if (sel.dino) {
    DP d = sel.dino;
    const Species& p = sp(d->sp);
    if (d->dead || d->state == "crate") { sel = Sel(); return; }
    frame(c, 392);
    txt(c, upper(p.name), x, y, 22, GOLD, Align::Left); y += 28;
    std::string st = d->escaped ? "ESCAPED!" : d->sick ? "Sick – needs a vet" : d->state == "sleep" ? "Sleeping" : d->state == "attack" ? "Attacking the fence!" : d->state == "eat" ? "Eating" : d->state == "hunt" ? "Hunting" : d->hunger < 30 ? "Hungry" : d->stress > 60 ? "Stressed" : "Content";
    bodyText(c, st, x, y, 15, d->escaped || d->state == "attack" || d->sick ? "#ff8070" : "#fff", Align::Left);
    bodyText(c, "DNA " + std::to_string((int)std::floor(s.dna[d->sp])) + "%", x + w, y, 13, "#7fd0ff", Align::Right); y += 24;
    bar(c, x, y, w, d->hunger, "#d8b040", "Food"); y += 19;
    bar(c, x, y, w, d->health, d->sick ? "#e05a40" : "#60b0e0", "Health"); y += 19;
    bar(c, x, y, w, d->comfort, "#70c060", "Comfort"); y += 19;
    bar(c, x, y, w, d->stress, "#e05a40", "Stress"); y += 26;
    Comfort cf = d->hasCf ? d->cf : Comfort{0, 0, 0, 0, 0, 0, 0};
    Region* r = d->region >= 0 && d->region < (int)s.regions.size() ? &s.regions[d->region] : nullptr;
    int n = r ? r->countOf(d->sp) : 0;
    std::string herd = std::to_string(p.group[0]) + (p.group[1] > p.group[0] ? "–" + std::to_string(p.group[1]) : "");
    const std::pair<bool, std::string> rows[6] = {
      {cf.food > 0, p.diet == 'c' ? "Meat feeder" : "Plant feeder"},
      {cf.space >= 0.99, "Space " + pct(cf.space * 100)},
      {cf.water >= 0.99, p.water ? "Lots of water (" + std::to_string(r ? std::min(10, r->water) : 0) + "/10)" : "Water"},
      {cf.forest > 0.7, "Cover " + pct((r ? r->forest : 0) * 100) + " (likes " + pct(p.forest * 100) + ")"},
      {cf.social > 0.99, "Herd " + std::to_string(n) + " (likes " + herd + ")"},
      {cf.danger >= 1, p.diet == 'h' ? "No predators" : "Safe"},
    };
    for (auto& [ok, l] : rows) { bodyText(c, checkMark(ok), x, y, 14, ok ? "#90e070" : "#ff8070", Align::Left); bodyText(c, l, x + 22, y, 13, SOFT, Align::Left); y += 18; }
    y += 10;
    btn(c, x, y, 130, "TRANQUILIZE", [d] { if (dart(*d)) { A::sfx("dart"); if (d->state == "sleep") A::sfx("sleep"); } else A::sfx("deny"); });
    btn(c, x + 140, y, w - 140, "SELL $" + U::fmt(p.price * 0.3), [d] { sellDino(*d); A::sfx("cash"); sel = Sel(); }, "rgba(110,60,40,0.85)");
    btn(c, x, y + 38, w, "ALMANAC", [d] { Arg a; a.back = "play"; a.run = true; a.species = d->sp; Main::setState("almanac", a); }, "rgba(40,90,120,0.9)");
  } else if (sel.guest) {
    GP g = sel.guest;
    if (g->st == "gone") { sel = Sel(); return; }
    std::string seen;
    for (auto& k : g->seen) seen += (seen.empty() ? "" : ", ") + sp(k).name;
    seen = "Seen: " + (seen.empty() ? std::string("no dinosaurs yet") : seen);
    frame(c, std::max(260, 188 + 18 * lineCount(c, seen, w, 13)));
    txt(c, "GUEST", x, y, 22, GOLD, Align::Left); y += 30;
    bodyText(c, !g->thought.empty() ? "“" + g->thought + "”" : "“What a lovely day.”", x, y, 14, "#fff", Align::Left); y += 26;
    bar(c, x, y, w, g->joy, "#70c060", "Happiness"); y += 20;
    bar(c, x, y, w, 100 - g->hunger, "#d8b040", "Not hungry"); y += 20;
    bar(c, x, y, w, 100 - g->thirst, "#50a8e0", "Not thirsty"); y += 20;
    bar(c, x, y, w, 100 - g->bladder, "#b080d0", "Comfort"); y += 26;
    bodyText(c, "Cash $" + std::to_string((long)std::lround(g->money)) + "  ·  " + (g->st == "leave" || g->st == "wait" ? "going home" : g->st == "flee" ? "running away!" : "visiting"), x, y, 14, SOFT, Align::Left); y += 20;
    wrap(c, seen, x, y, w, 18, 13, SOFT);
  } else if (sel.b) {
    BP bb = sel.b;
    bool alive = false; for (auto& o : s.buildings) if (o == bb) alive = true;
    if (!alive) { sel = Sel(); return; }
    bool ent = bb->type == "entrance";
    const Item* it = ent ? nullptr : &item(bb->type);
    frame(c, it && it->feeder ? 230 : 200);
    txt(c, ent ? "PARK ENTRANCE" : upper(it->name), x, y, 22, GOLD, Align::Left); y += 30;
    if (it && it->price) { bodyText(c, "Price $" + U::fmt(it->price) + "  ·  Visitors " + std::to_string(bb->served) + "  ·  Earned $" + U::fmt(bb->income), x, y, 13, "#fff", Align::Left); y += 22; }
    if (ent) { bodyText(c, "Entry fee $" + std::to_string(s.fee) + " – change it in the top bar.", x, y, 13, "#fff", Align::Left); y += 22; }
    if (it && it->feeder) {
      bar(c, x, y, w, (bb->stock / 12.0) * 100, bb->stock > 3 ? "#d8b040" : "#e05a40", "Meals " + std::to_string(bb->stock) + "/12"); y += 22;
      if (bb->stock < 12) btn(c, x, y, 160, "REFILL $" + std::to_string((12 - bb->stock) * (it->feeder == 'c' ? 35 : 15)), [bb] { runCheck(refill(*bb), "build"); });
      y += 34;
    }
    if (it && it->upkeep) { bodyText(c, "Upkeep $" + U::fmt(it->upkeep) + " per month", x, y, 13, SOFT, Align::Left); y += 20; }
    if (it && !it->info.empty()) y = wrap(c, it->info, x, y, w, 17, 13, SOFT);
    if (!bb->fixed) btn(c, x, PY + panelH - 40, 170, "DEMOLISH +$" + U::fmt((it ? it->cost : 0) * 0.5), [bb] { apply("demolish", bb->i, bb->j); A::sfx("demolish"); R::puff(bb->i + bb->n / 2.0, bb->j + bb->n / 2.0); sel = Sel(); }, "rgba(110,60,40,0.85)");
  } else if (sel.fence >= 0) {
    int k = sel.fence, ft = s.fence[k];
    if (!ft) { sel = Sel(); return; }
    const Item& it = ft == 2 ? item("fence_s") : item("fence_w");
    frame(c, 150);
    txt(c, upper(it.name), x, y, 22, GOLD, Align::Left); y += 32;
    bar(c, x, y, w, (s.fhp[k] / it.hp) * 100, s.fhp[k] / it.hp < 0.4 ? "#e05a40" : "#70c060", "Condition"); y += 30;
    if (s.fhp[k] < it.hp) btn(c, x, y, 150, "REPAIR $" + U::fmt(std::ceil(it.cost * 0.5)), [k, ft] { Check r = apply(ft == 2 ? "fence_s" : "fence_w", k % Sim::N, k / Sim::N); A::sfx(r.ok ? "fence" : "deny"); });
    else bodyText(c, ft == 2 && !s.power ? "No power during the storm!" : "In perfect shape.", x, y + 10, 13, ft == 2 && !s.power ? "#ff9a80" : SOFT, Align::Left);
  } else if (sel.region >= 0) {
    if (sel.region >= (int)s.regions.size() || !s.regions[sel.region].encl) { sel = Sel(); return; }
    Region& r = s.regions[sel.region];
    std::string animals;
    for (auto& [k, v] : r.count) animals += (animals.empty() ? "" : ", ") + std::to_string(v) + " " + sp(k).name;
    if (animals.empty()) animals = "No animals yet – pick one in the toolbar and click inside.";
    frame(c, std::max(220, 142 + 18 * lineCount(c, animals, w, 13)));
    txt(c, "ENCLOSURE", x, y, 22, GOLD, Align::Left); y += 30;
    bodyText(c, std::to_string(r.walk.size()) + " tiles · cover " + pct(r.forest * 100) + " · water " + std::to_string(r.water), x, y, 14, "#fff", Align::Left); y += 22;
    bodyText(c, std::string(checkMark(r.water > 0)) + " Water", x, y, 13, r.water > 0 ? "#90e070" : "#ff8070", Align::Left); y += 19;
    int mh = 0, mc = 0; for (auto& f : r.feedH) mh += f->stock; for (auto& f : r.feedC) mc += f->stock;
    bodyText(c, std::string(checkMark(!r.feedH.empty())) + " Plant feeder" + (!r.feedH.empty() ? " (" + std::to_string(mh) + " meals)" : ""), x, y, 13, !r.feedH.empty() ? "#90e070" : "#c0c0c0", Align::Left); y += 19;
    bodyText(c, std::string(checkMark(!r.feedC.empty())) + " Meat feeder" + (!r.feedC.empty() ? " (" + std::to_string(mc) + " meals)" : ""), x, y, 13, !r.feedC.empty() ? "#90e070" : "#c0c0c0", Align::Left); y += 26;
    wrap(c, animals, x, y, w, 18, 13, SOFT);
  }
}

/* ---------- world input ---------- */
static bool overUI(float mx, float my) {
  if (my < 46 || my > H - BAR) return true;
  if (panelH && inRectP(mx, my, PX, PY, PW, panelH)) return true;
  if (toast && inRectP(mx, my, W / 2 - 200, 60, 400, 200)) return true;
  return false;
}
static std::vector<std::array<int, 2>> lineTiles(const int a[2], const std::array<int, 2>& b) {
  std::vector<std::array<int, 2>> out;
  int di = b[0] - a[0], dj = b[1] - a[1];
  auto sg = [](int v) { return v > 0 ? 1 : v < 0 ? -1 : 0; };
  if (std::abs(di) >= std::abs(dj)) for (int s = 0; s <= std::abs(di); s++) out.push_back({a[0] + s * sg(di), a[1]});
  else for (int s = 0; s <= std::abs(dj); s++) out.push_back({a[0], a[1] + s * sg(dj)});
  return out;
}
static const char* sfxOf(const std::string& kind) { return kind == "path" ? "path" : kind == "fence" ? "fence" : kind == "deco" ? "plant" : kind == "terra" ? "water" : kind == "demolish" ? "demolish" : "build"; }
static void applyTiles(const std::vector<std::array<int, 2>>& tiles) {
  const Item& it = item(tool);
  double spent = 0; int n = 0; std::string why;
  for (auto& t : tiles) {
    Check r = apply(tool, t[0], t[1], flipB);
    if (r.ok) { spent += r.cost; n++; if (n % 3 == 1) R::puff(t[0] + 0.5, t[1] + 0.5); }
    else if (!r.why.empty()) why = r.why;
  }
  if (n) { A::sfx(sfxOf(it.kind)); if (spent) R::text(tiles.back()[0] + 0.5, tiles.back()[1] + 0.5, "-$" + U::fmt(spent), "rgba(255,190,170,A)"); }
  else if (!why.empty()) { A::sfx("deny"); flash(why); }
}
static void flash(const std::string& s) { lastMsg = Msg{s, 0}; }
static void clickWorld(float mx, float my, int ti, int tj) {
  Park& s = *S();
  const Item& it = item(tool);
  if (it.kind == "dart") {
    R::Pick p = R::pick(mx, my);
    if (p.dino) {
      if (dart(*p.dino)) { A::sfx("dart"); R::text(p.dino->x, p.dino->y, "-$100", "rgba(255,190,170,A)"); if (p.dino->state == "sleep") A::sfx("sleep"); }
      else { A::sfx("deny"); flash("Not enough money"); }
    } else { A::sfx("dart"); flash("Missed – click on a dinosaur"); }
    return;
  }
  if (it.kind == "select") {
    R::Pick p = R::pick(mx, my);
    panelMode.clear();
    if (p.dino || p.guest) {
      sel = Sel(); if (p.dino) sel.dino = p.dino; else sel.guest = p.guest;
      A::sfx("select");
      if (p.dino && Sim::onEvent) { EventArg a; a.d = p.dino.get(); Sim::onEvent("roar", a); }
      return;
    }
    if (!inMap(ti, tj)) { sel = Sel(); return; }
    int k = idx(ti, tj);
    sel = Sel();
    if (s.occ[k]) { sel.b = byId(s.occ[k]); A::sfx("select"); return; }
    if (s.fence[k]) { sel.fence = k; A::sfx("select"); return; }
    int ri = s.region[k];
    if (ri >= 0 && s.regions[ri].encl) { sel.region = ri; A::sfx("select"); return; }
    return;
  }
  if (it.kind == "obj" || it.kind == "dino") {
    Check r = apply(tool, ti, tj, flipB);
    if (r.ok) {
      A::sfx(it.kind == "dino" ? "hatch" : "build");
      Foot f = it.kind == "obj" ? footprint(it, ti, tj) : Foot{ti, tj, 1};
      R::puff(f.i + f.n / 2.0, f.j + f.n / 2.0); R::text(f.i + f.n / 2.0, f.j + f.n / 2.0, "-$" + U::fmt(r.cost), "rgba(255,190,170,A)");
      if (it.kind == "dino" && countDinos(it.sp) == 1) speak("Your first " + sp(it.sp).name + " has hatched!");
    } else { A::sfx("deny"); if (!r.why.empty()) flash(r.why); }
    return;
  }
  if (lineKind(it.kind)) drag = Drag{{ti, tj}};
}
void setTool(const std::string& k);
void setTool(const std::string& k) {
  if (locked(k)) { A::sfx("deny"); flash("Becomes available on island " + std::to_string(item(k).lv)); return; }
  tool = tool == k && k != "select" ? "select" : k; drag.reset(); A::sfx("tool");
  if (tool != "select") { sel = Sel(); if (panelMode != "lab") panelMode.clear(); }
}
static void setCat(const std::string& k) {
  if (k == "select") { cat = "select"; tool = "select"; drag.reset(); A::sfx("tool"); return; }
  cat = cat == k ? "select" : k; A::sfx("tool");
}
static void playInput(float dt) {
  auto& m = I::mouse;
  Park& s = *S();
  auto& cam = R::cam;
  double pan = (720 / cam.z) * dt;
  if (I::keys.count("ArrowLeft") || I::keys.count("KeyA")) cam.x -= pan;
  if (I::keys.count("ArrowRight") || I::keys.count("KeyD")) cam.x += pan;
  if (I::keys.count("ArrowUp") || I::keys.count("KeyW")) cam.y -= pan;
  if (I::keys.count("ArrowDown") || I::keys.count("KeyS")) cam.y += pan;
  if (m.rclicked || m.mclicked) rdown = RDown{m.x, m.y, 0};
  if ((m.buttons & 6) && rdown) { float dx = m.x - lastMouse[0], dy = m.y - lastMouse[1]; cam.x -= dx / cam.z; cam.y -= dy / cam.z; rdown->moved += std::fabs(dx) + std::fabs(dy); }
  if (rdown && !(m.buttons & 6)) {
    if (rdown->moved < 6) { if (drag) drag.reset(); else if (tool != "select") { tool = "select"; A::sfx("tool"); } else { sel = Sel(); panelMode.clear(); } }
    rdown.reset();
  }
  auto zoomBy = [&](double f, double sx, double sy) {
    double nz = U::clamp((float)(cam.z * f), U::clamp(1500.f / (Sim::N * 64), 0.22f, 0.5f), 2.f);
    double wx = (sx - W / 2) / cam.z + cam.x, wy = (sy - H / 2) / cam.z + cam.y;
    cam.z = nz; cam.x = wx - (sx - W / 2) / nz; cam.y = wy - (sy - H / 2) / nz;
  };
  if (m.wheel && !overUI(m.x, m.y)) zoomBy(std::pow(0.88, m.wheel), m.x, m.y);
  if (I::rep.count("KeyQ")) zoomBy(1 / 1.12, W / 2, H / 2);
  if (I::rep.count("KeyE")) zoomBy(1.12, W / 2, H / 2);
  R::clampCam();
  lastMouse[0] = m.x; lastMouse[1] = m.y;
  if (I::pressed.count("Space")) speed = speed ? 0 : 1;
  if (I::pressed.count("Digit1")) speed = 1;
  if (I::pressed.count("Digit2")) speed = 2;
  if (I::pressed.count("Digit3")) speed = 4;
  if (I::pressed.count("KeyR")) { flipB = !flipB; A::sfx("tool"); }
  if (I::pressed.count("KeyT")) { cat = "tools"; setTool("dart"); }
  if (I::pressed.count("KeyX") || I::pressed.count("Delete")) { cat = "tools"; setTool("demolish"); }
  if (I::pressed.count("KeyV")) { view = (view + 1) % 4; A::sfx("tool"); }
  if (I::pressed.count("F5")) saveGame(false);
  auto ft = R::toTile(m.x, m.y);
  int ti = (int)std::floor(ft[0]), tj = (int)std::floor(ft[1]);
  if (overUI(m.x, m.y)) hover.reset(); else hover = std::array<int, 2>{ti, tj};
  if (m.clicked) {
    if (m.y < 46) topClick(m.x, m.y);
    else if (m.y > H - BAR) {
      bool hit = false;
      for (size_t n = 0; n < CATS.size(); n++) { Btn b = catBtn(n); if (inRectP(m.x, m.y, b.x, b.y, b.w, b.h)) { setCat(CATS[n].k); hit = true; break; } }
      if (!hit) for (auto& ib : itemButtons()) if (inRectP(m.x, m.y, ib.b.x, ib.b.y, ib.b.w, ib.b.h)) { setTool(ib.k); break; }
    } else if (toast && inRectP(m.x, m.y, W / 2 - 200, 60, 400, 200)) toast.reset();
    else if (panelH && inRectP(m.x, m.y, PX, PY, PW, panelH)) {
      auto btns = panelButtons;
      for (auto& b : btns) if (inRectP(m.x, m.y, b.x, b.y, b.w, b.h)) { A::sfx("menuOk"); b.act(); break; }
    } else {
      const News* hit = nullptr;
      for (auto& n : s.news) if (n.hasRect && n.t < 14 && inRectP(m.x, m.y, n.rect[0], n.rect[1], n.rect[2], n.rect[3])) { hit = &n; break; }
      if (hit && !std::isnan(hit->i)) { R::centerOn(hit->i, hit->j); A::sfx("select"); }
      else clickWorld(m.x, m.y, ti, tj);
    }
  }
  if (drag && !(m.buttons & 1)) { applyTiles(lineTiles(drag->a, {ti, tj})); drag.reset(); }
}

/* ---------- preview of the tool, overlays ---------- */
static void underlay(Canvas& c, double) {
  Park& s = *S();
  const Item& it = item(tool);
  bool showEncl = it.kind == "fence" || it.kind == "dino" || it.kind == "obj" || it.kind == "terra" || sel.region >= 0 || view == 2;
  if (showEncl) {
    c.globalAlpha(view == 2 ? 0.28 : 0.16);
    for (auto& r : s.regions) {
      if (!r.encl) continue;
      const char* col = sel.region == r.id ? "#ffe070" : "#80ff70";
      if (view == 2) {
        double sum = 0; int n = 0;
        for (auto& d : s.dinos) if (d->region == r.id && !d->dead) { sum += d->comfort; n++; }
        if (n) { double cf = sum / n; col = cf > 70 ? "#60e060" : cf > 45 ? "#f0c040" : "#f05040"; }
      }
      c.fillStyle(col);
      for (int k : r.tiles) { R::tileDiamond(c, k % Sim::N, k / Sim::N); c.fill(); }
    }
    c.globalAlpha(1);
  }
  if (view == 1) {
    for (size_t k = 0; k < s.fence.size(); k++) if (s.fence[k]) {
      double max = s.fence[k] == 2 ? item("fence_s").hp : item("fence_w").hp, f = U::clamp((float)(s.fhp[k] / max), 0, 1);
      c.fillStyle(rgba((int)std::lround(255 * (1 - f)), (int)std::lround(220 * f), 40, 0.6f));
      R::tileDiamond(c, (int)k % Sim::N, (int)k / Sim::N); c.fill();
    }
  }
  hoverInfo.reset();
  if (!hover || it.kind == "select" || it.kind == "dart") return;
  std::vector<std::array<int, 2>> tiles;
  auto hv = *hover;
  if (drag) tiles = lineTiles(drag->a, hv);
  else if (it.kind == "obj") { Foot f = footprint(it, hv[0], hv[1]); for (int j = f.j; j < f.j + f.n; j++) for (int i = f.i; i < f.i + f.n; i++) tiles.push_back({i, j}); }
  else tiles = {hv};
  c.strokeStyle("rgba(255,255,255,0.12)"); c.lineWidth(1);
  for (int j = hv[1] - 4; j <= hv[1] + 4; j++) for (int i = hv[0] - 4; i <= hv[0] + 4; i++) if (inMap(i, j)) { R::tileDiamond(c, i, j); c.stroke(); }
  bool ok = true; double cost = 0; std::string why;
  if (it.kind == "obj" || it.kind == "dino") { Check r = check(tool, hv[0], hv[1]); ok = r.ok && r.cost <= s.money; cost = r.cost; why = r.ok ? (r.cost > s.money ? "Not enough money" : "") : r.why; }
  else for (auto& t : tiles) { Check r = check(tool, t[0], t[1]); if (r.ok) cost += r.cost; }
  for (auto& t : tiles) {
    if (!inMap(t[0], t[1])) continue;
    Check r;
    if (it.kind == "obj" || it.kind == "dino") r.ok = ok; else r = check(tool, t[0], t[1]);
    c.fillStyle(r.ok ? (tool == "demolish" ? "rgba(255,90,60,0.45)" : "rgba(120,255,120,0.35)") : r.skip ? "rgba(255,255,255,0.1)" : "rgba(255,70,50,0.45)");
    R::tileDiamond(c, t[0], t[1]); c.fill();
  }
  hoverInfo = HoverInfo{cost, why, tiles.size()};
}
static std::optional<R::Ghost> ghost() {
  const Item& it = item(tool);
  if (!hover || drag || (it.kind != "obj" && it.kind != "dino")) return std::nullopt;
  auto hv = *hover;
  if (it.kind == "dino") {
    std::string key = it.sp + "_w0";
    return R::Ghost{hv[0] + hv[1] + 1.0, [hv, key](Canvas& c) { auto p = R::toScreen(hv[0] + 0.5, hv[1] + 0.5); R::spr(c, key, p[0], p[1], R::cam.z * 0.6, false, 0.6); }};
  }
  Foot f = footprint(it, hv[0], hv[1]);
  std::string key = it.spr;
  bool fl = flipB;
  return R::Ghost{f.i + f.j + f.n + 0.5, [f, key, fl](Canvas& c) { auto p = f.n == 1 ? R::toScreen(f.i + 0.88, f.j + 0.88) : R::toScreen(f.i + f.n, f.j + f.n); R::spr(c, key, p[0], p[1], R::cam.z, fl, 0.65); }};
}

/* ---------- the month toast ---------- */
static void drawToast(Canvas& c) {
  if (!toast) return;
  toast->t += Main::drawTime;
  if (toast->t > 9) { toast.reset(); return; }
  const Fin& f = toast->f;
  double inc = f.entry + f.shops + f.rides, exp = f.build + f.upkeep + f.food + f.other + f.staff;
  float x = W / 2 - 200, y = 60;
  c.globalAlpha(std::min(1.0, (9 - toast->t) * 2));
  c.fillStyle("rgba(14,22,14,0.93)"); c.beginPath(); c.roundRect(x, y, 400, 200, 10); c.fill(); c.strokeStyle("rgba(200,190,140,0.7)"); c.stroke();
  txt(c, "MONTH " + std::to_string(f.month + 1) + " REPORT", W / 2, y + 24, 22, GOLD);
  const std::pair<const char*, double> rows[8] = {{"Entry fees", f.entry}, {"Shops", f.shops}, {"Attractions", f.rides}, {"Building", -f.build}, {"Upkeep", -f.upkeep}, {"Wages", -f.staff}, {"Animal food", -f.food}, {"Other", -f.other}};
  for (int n = 0; n < 8; n++) {
    float xx = x + 24 + (n % 2) * 190, yy = y + 56 + (n / 2) * 22;
    double v = rows[n].second;
    bodyText(c, rows[n].first, xx, yy, 14, SOFT, Align::Left);
    bodyText(c, std::string(v < 0 ? "-$" : "$") + U::fmt(std::fabs(v)), xx + 166, yy, 14, v >= 0 ? "#a8e090" : "#ffb0a0", Align::Right);
  }
  txt(c, std::string("RESULT ") + (inc - exp >= 0 ? "+" : "-") + "$" + U::fmt(std::fabs(inc - exp)), W / 2, y + 170, 22, inc - exp >= 0 ? "#a8e090" : "#ff9080");
  c.globalAlpha(1);
}

/* ---------- play state ---------- */
static void goTitle() { saveGame(true); inGame = false; Main::setState("title"); }
struct Play : State {
  double t = 0;
  bool isPaused = false;
  Menu pauseMenu;
  Play() {
    auto fixed = [](const char* s) { return [s] { return std::string(s); }; };
    pauseMenu.items = {
      {fixed("RESUME"), [this] { isPaused = false; }, nullptr, nullptr},
      {fixed("SAVE GAME"), [] { saveGame(false); }, nullptr, nullptr},
      {fixed("ALMANAC"), [] { Arg a; a.back = "play"; Main::setState("almanac", a); }, nullptr, nullptr},
      {fixed("HOW TO PLAY"), [] { Arg a; a.back = "play"; Main::setState("controls", a); }, nullptr, nullptr},
      {fixed("OPTIONS"), [] { Arg a; a.back = "play"; Main::setState("options", a); }, nullptr, nullptr},
      {fixed("GIVE UP THIS ISLAND"), [this] { isPaused = false; S()->over = "failed"; }, nullptr, [] { return !S() || !S()->campaign; }},
      {fixed("SAVE AND QUIT"), [this] { isPaused = false; goTitle(); }, nullptr, nullptr},
    };
    pauseMenu.y = 230;
  }
  void enter(const Arg& a) override { Main::setCursor(true); if (a.resume) { isPaused = !a.run; return; } isPaused = false; }
  void pause() { drag.reset(); if (!isPaused) { isPaused = true; pauseMenu.sel = 0; A::sfx("menuBack"); } }
  void input(float dt) override {
    if (isPaused) { if (I::hit("pause") && t > 0) { isPaused = false; return; } menuInput(pauseMenu); return; }
    if (I::hit("pause")) {
      if (drag) drag.reset(); else if (tool != "select") { tool = "select"; A::sfx("tool"); } else if (sel.any() || !panelMode.empty()) { sel = Sel(); panelMode.clear(); } else pause();
      return;
    }
    playInput(dt);
  }
  void update(float dt) override {
    if (isPaused) return;
    t += dt;
    Park& s = *S();
    for (int n = 0; n < speed; n++) { Sim::update(dt); if (!s.over.empty()) break; }
    if (lastMsg) lastMsg->t += dt;
    if (s.stars != lastStars) {
      if (s.stars > lastStars && s.stars >= 1 && std::floor(s.stars) > std::floor(lastStars)) {
        int n = (int)std::floor(s.stars);
        std::string word = std::to_string(n) + " star" + (s.stars >= 2 ? "s" : "");
        A::sfx("star"); speak("Your park now has " + word + "!");
        News nw; nw.text = "Your park is rated " + word + "!"; nw.kind = "info"; s.news.insert(s.news.begin(), nw);
      }
      lastStars = s.stars;
    }
    if (s.storm > 0 && speed && U::random() < dt * 0.25) { R::flash = 1; A::sfx("thunder"); }
    bool loose = false;
    for (auto& d : s.dinos) if (d->escaped && d->state != "crate" && d->state != "sleep") loose = true;
    A::playSong(loose ? "escape" : s.storm > 0 ? "storm" : "park");
    if (!s.over.empty()) { inGame = false; Main::setState("islandover"); }
  }
  void draw(Canvas& ctx) override {
    Park& s = *S();
    R::Opt o;
    o.under = underlay; o.ghost = ghost(); o.sel = sel.dino ? (const void*)sel.dino.get() : sel.guest ? (const void*)sel.guest.get() : nullptr; o.selB = sel.b.get(); o.view = view;
    { PROF("draw.world"); R::draw(ctx, t, o); }
    R::weather(ctx, t);
    PROF("draw.ui");
    drawTop(ctx);
    drawNews(ctx);
    if (!drawSteps(ctx)) drawGoals(ctx);
    drawPanel(ctx);
    drawToast(ctx);
    drawToolbar(ctx, t);
    auto& m = I::mouse;
    const Item& it = item(tool);
    if (hover && it.kind != "select" && hoverInfo) {
      std::string str = it.kind == "dart" ? "Click an escaped dinosaur" : !hoverInfo->why.empty() ? hoverInfo->why : hoverInfo->cost ? "$" + U::fmt(hoverInfo->cost) : "";
      if (!str.empty()) {
        ctx.font(700, 14, Family::Body);
        float w = (float)ctx.measureText(str) + 16;
        ctx.fillStyle("rgba(10,16,10,0.85)"); ctx.beginPath(); ctx.roundRect(m.x + 16, m.y + 14, w, 22, 5); ctx.fill();
        bodyText(ctx, str, m.x + 24, m.y + 25, 14, !hoverInfo->why.empty() ? "#ff9a80" : "#fff", Align::Left);
      }
    }
    if (lastMsg && lastMsg->t < 2.5) { ctx.globalAlpha(std::min(1.0, (2.5 - lastMsg->t) * 2)); bodyText(ctx, lastMsg->s, W / 2, H - BAR - 28, 20, "#ffd0a0"); ctx.globalAlpha(1); }
    tooltip(ctx);
    if (speed == 0 && !isPaused && PW < 400) txt(ctx, "PAUSED", W / 2, toast ? 282 : 76, 26, GOLD);
    if (s.broke && !s.sandbox) bodyText(ctx, "In debt! The island closes if you are still in debt at the end of the month.", W / 2, H - BAR - 52, 17, "#ff8070");
    if (isPaused) { ctx.fillStyle("rgba(8,14,8,0.7)"); ctx.fillRect(0, 0, W, H); txt(ctx, "PAUSED", W / 2, 150, 72, GOLD); menuDraw(ctx, pauseMenu, (float)Main::clock()); }
  }
};
static Play* playState = nullptr;
void pausePlay() { if (playState && Main::state == "play") playState->pause(); }
bool paused() { return (Main::state == "play" && playState && playState->isPaused) || UI::fromPlay(); }

/* ---------- end of an island ---------- */
static std::string unlockText(int level) {
  int isl = level + 1;
  std::string out;
  auto add = [&](const std::string& s) { out += (out.empty() ? "" : ", ") + s; };
  for (auto& p : SPECIES) if (p.lv == isl) add(p.name);
  for (auto& k : ITEM_ORDER) { const Item& it = item(k); if (it.lv == isl && it.kind != "dino" && k != "select") add(it.name); }
  return out;
}
struct IslandOver : State {
  double t = 0; bool won = false; long long score = 0;
  void enter(const Arg&) override {
    t = 0;
    Park& s = *S();
    won = s.over == "won";
    score = Sim::score();
    run->score = run->cheated || cheat || s.sandbox ? 0 : score;
    if (s.campaign) {
      SDL_RemovePath(saveFile("campaign").c_str());
      if (won && s.level + 1 > progress()) Store::set("campaign", (double)(s.level + 1));
    }
    A::playSong(won ? "won" : "lost");
    if (won) { A::sfx("star"); speak(s.level == (int)LEVELS.size() - 1 ? "Incredible! You built the greatest dinosaur park in the world!" : "Island complete! " + LEVELS[s.level + 1].name + " is now open.", true); }
    else speak("The island had to close. Try again!", true);
  }
  void input(float) override {
    if (t > 1.5 && (I::mouse.clicked || I::hit("confirm") || I::hit("back"))) { A::sfx("menuOk"); if (run->score > 0) UI::finishRun(); else Main::setState("islands"); }
  }
  void update(float dt) override { t += dt; }
  void draw(Canvas& ctx) override {
    Park& s = *S();
    R::draw(ctx, t);
    ctx.fillStyle("rgba(8,14,8,0.74)"); ctx.fillRect(0, 0, W, H);
    const Level* L = s.campaign ? &LEVELS[s.level] : nullptr;
    txt(ctx, won ? "ISLAND COMPLETE!" : "ISLAND CLOSED", W / 2, 96, 64, won ? GOLD : "#ff9070");
    if (L) bodyText(ctx, "Island " + std::to_string(s.level + 1) + ": " + L->name, W / 2, 148, 22, SOFT);
    for (int i = 0; i < 5; i++) star(ctx, W / 2 - 104 + i * 52, 200, 22, U::clamp((float)(s.stars - i), 0, 1));
    panel(ctx, W / 2 - 300, 248, 600, 310);
    int left = won ? std::max(0, s.monthsLimit - s.month) : 0;
    char st[64]; std::snprintf(st, sizeof st, "%.1f stars × 10,000", s.stars);
    const std::pair<std::string, std::string> rows[5] = {{"Money", "$" + money(s.money)}, {"Park value (half)", "$" + U::fmt(s.value * 0.5)}, {"Rating", st},
                                                         {"Guests", std::to_string(s.guestsTotal) + " × 10"}, {"Months to spare", std::to_string(left) + " × 5,000"}};
    for (int n = 0; n < 5; n++) { bodyText(ctx, rows[n].first, W / 2 - 270, 286 + n * 40.f, 22, SOFT, Align::Left); bodyText(ctx, rows[n].second, W / 2 + 270, 286 + n * 40.f, 22, "#fff", Align::Right); }
    txt(ctx, "SCORE " + U::fmt((double)score), W / 2, 520, 40, GOLD);
    if (won && L && s.level < (int)LEVELS.size() - 1) wrap(ctx, "New on the next island: " + unlockText(s.level + 1), W / 2, 590, 1000, 22, 17, "#a8e090", Align::Center);
    if (t > 1.5) bodyText(ctx, "Click to continue", W / 2, 660, 22, SOFT);
  }
};

/* ---------- campaign: choose an island ---------- */
static void paintedBack(Canvas& c, double t, double dark = 0.55) {
  const Img& st = Gfx::start();
  if (st.ok()) { double z = 1.04 + std::sin(t * 0.2) * 0.02; c.save(); c.translate(W / 2, H / 2); c.scale(z, z); c.drawImage(st, -W / 2, -H / 2, W, H); c.restore(); }
  else { c.fillStyle("#183020"); c.fillRect(0, 0, W, H); }
  c.fillStyle(rgba(8, 14, 8, (float)dark)); c.fillRect(0, 0, W, H);
}
static std::string goalText(const std::string& t, const std::string& v) {
  double n = std::atof(v.c_str());
  return t == "stars" ? "Rating of " + v + " stars" : t == "species" ? v + " different species" : t == "guests" ? v + " guests in the park at once" : t == "has" ? "Show a " + sp(v).name : t == "value" ? "Park value $" + U::fmt(n) : t == "money" ? "$" + U::fmt(n) + " in the bank" : "Monthly income $" + U::fmt(n);
}
struct IslandItem { std::string kind, label; int n = -1; bool open = false; };
struct Islands : State {
  double t = 0; int sel = 0;
  std::vector<Btn> rows;
  void enter(const Arg&) override { t = 0; sel = std::min(progress(), (int)LEVELS.size() - 1) + (saveInfo("campaign") ? 1 : 0); Main::setCursor(true); }
  std::vector<IslandItem> items() {
    int p = progress();
    auto save = saveInfo("campaign");
    std::vector<IslandItem> out;
    if (save) out.push_back({"load", "CONTINUE ISLAND " + std::to_string(save->level + 1)});
    for (size_t n = 0; n < LEVELS.size(); n++) out.push_back({"level", std::to_string(n + 1) + ". " + upper(LEVELS[n].name), (int)n, (int)n <= p});
    out.push_back({"back", "BACK"});
    return out;
  }
  void pick(const IslandItem& it) {
    if (it.kind == "back") { A::sfx("menuBack"); Main::setState("title"); return; }
    if (it.kind == "load") { A::sfx("menuOk"); if (!loadGame("campaign")) A::sfx("deny"); return; }
    if (!it.open) { A::sfx("deny"); return; }
    A::sfx("menuOk");
    Opts o; o.level = it.n;
    newGame(o);
  }
  void input(float) override {
    auto list = items();
    int n = (int)list.size();
    if (I::hit("back")) { A::sfx("menuBack"); Main::setState("title"); return; }
    if (I::hit("up")) { sel = (sel + n - 1) % n; A::sfx("menuMove"); }
    if (I::hit("down")) { sel = (sel + 1) % n; A::sfx("menuMove"); }
    sel = std::max(0, std::min(n - 1, sel));
    if (I::hit("confirm")) { pick(list[sel]); return; }
    auto& m = I::mouse;
    for (size_t i = 0; i < rows.size() && i < list.size(); i++) {
      if (inRectP(m.x, m.y, rows[i].x, rows[i].y, rows[i].w, rows[i].h)) {
        if (sel != (int)i && m.moved) sel = (int)i;
        if (m.clicked) { sel = (int)i; pick(list[i]); return; }
      }
    }
  }
  void update(float dt) override { t += dt; }
  void draw(Canvas& ctx) override {
    paintedBack(ctx, t);
    txt(ctx, "CAMPAIGN", W / 2, 58, 50, GOLD);
    auto list = items();
    int done = progress();
    rows.clear();
    float y = 100;
    for (size_t n = 0; n < list.size(); n++) {
      Btn r{60, y, 430, 44}; rows.push_back(r);
      bool on = (int)n == sel;
      ctx.fillStyle(on ? "rgba(196,120,40,0.9)" : "rgba(14,22,14,0.74)"); ctx.beginPath(); ctx.roundRect(r.x, r.y, r.w, r.h, 8); ctx.fill();
      const IslandItem& it = list[n];
      const char* col = it.kind == "level" && !it.open ? "#7a8270" : "#fff";
      txt(ctx, it.label, r.x + 18, r.y + 23, 20, col, Align::Left);
      if (it.kind == "level") bodyText(ctx, it.open ? (it.n < done ? "✔ done" : "open") : "locked", r.x + r.w - 16, r.y + 23, 14, it.open ? (it.n < done ? "#a8e090" : GOLD) : "#7a8270", Align::Right);
      y += 50;
    }
    const IslandItem& it = list[std::max(0, std::min((int)list.size() - 1, sel))];
    int n = it.kind == "level" ? it.n : it.kind == "load" ? saveInfo("campaign")->level : -1;
    if (n >= 0) {
      const Level& L = LEVELS[n];
      float x = 520, w = 700;
      ctx.fillStyle("rgba(14,22,14,0.88)"); ctx.beginPath(); ctx.roundRect(x, 100, w, 540, 10); ctx.fill(); ctx.strokeStyle("rgba(200,190,140,0.6)"); ctx.stroke();
      txt(ctx, "ISLAND " + std::to_string(n + 1) + ": " + upper(L.name), x + 24, 132, 28, GOLD, Align::Left);
      float yy = wrap(ctx, L.text, x + 24, 174, w - 48, 24, 18, SOFT);
      yy += 10; txt(ctx, "GOALS", x + 24, yy, 18, GOLD, Align::Left); yy += 28;
      for (auto& [t2, v] : L.goals) { bodyText(ctx, "•  " + goalText(t2, v), x + 30, yy, 17, "#fff", Align::Left); yy += 26; }
      yy += 6;
      bodyText(ctx, std::to_string(L.months) + " months  ·  Start money $" + U::fmt(L.money) + "  ·  Island " + std::to_string(L.size) + " × " + std::to_string(L.size), x + 24, yy, 15, SOFT, Align::Left); yy += 34;
      txt(ctx, n == 0 ? "YOU START WITH" : "NEW ON THIS ISLAND", x + 24, yy, 18, GOLD, Align::Left); yy += 26;
      wrap(ctx, unlockText(n), x + 24, yy, w - 48, 22, 16, "#a8e090");
      if (it.kind == "load") { auto s = saveInfo("campaign"); bodyText(ctx, "Saved game: day " + std::to_string(s->day + 1) + " · " + dateOf(s->saved), x + 24, 616, 14, "#7fd0ff", Align::Left); }
    }
    bodyText(ctx, "Complete an island to open the next one · Enter / click starts · Esc goes back", W / 2, 690, 17, SOFT);
  }
};

/* ---------- sandbox: a big island, free building, own rules ---------- */
static const int SIZES[3] = {80, 112, 144};
static const double MONEY[5] = {30000, 100000, 250000, 1000000, INFINITY};
struct SB { int size = 1, money = 2; bool escapes = true, hunt = true, unlock = true, upkeep = true; };
static SB sb;
static void sbLoad() {
  std::istringstream in(Store::getStr("sandbox", ""));
  SB d;
  if (in >> d.size >> d.money >> d.escapes >> d.hunt >> d.unlock >> d.upkeep) sb = d;
}
static void sbSave() { std::ostringstream o; o << sb.size << " " << sb.money << " " << sb.escapes << " " << sb.hunt << " " << sb.unlock << " " << sb.upkeep; Store::set("sandbox", o.str()); }
static const char* onOff(bool v) { return v ? "ON" : "OFF"; }
struct Sandbox : State {
  double t = 0;
  Menu menu;
  Sandbox() {
    auto fixed = [](const char* s) { return [s] { return std::string(s); }; };
    auto toggle = [](bool SB::*f) { return [f](int) { sb.*f = !(sb.*f); sbSave(); A::sfx("menuMove"); }; };
    static const char* SZ[3] = {"NORMAL", "LARGE", "HUGE"};
    menu.items = {
      {fixed("LOAD SAVED SANDBOX"), [] { if (!loadGame("sandbox")) A::sfx("deny"); }, nullptr, [] { return !saveInfo("sandbox"); }},
      {[] { return std::string("ISLAND  ◂ ") + SZ[sb.size] + " ▸"; }, nullptr, [](int d) { sb.size = (sb.size + d + 3) % 3; sbSave(); A::sfx("menuMove"); }, nullptr},
      {[] { return std::string("MONEY  ◂ ") + (std::isinf(MONEY[sb.money]) ? std::string("UNLIMITED") : "$" + U::fmt(MONEY[sb.money])) + " ▸"; }, nullptr, [](int d) { sb.money = (sb.money + d + 5) % 5; sbSave(); A::sfx("menuMove"); }, nullptr},
      {[] { return std::string("DINOSAURS BREAK OUT  ◂ ") + onOff(sb.escapes) + " ▸"; }, nullptr, toggle(&SB::escapes), nullptr},
      {[] { return std::string("CARNIVORES HUNT  ◂ ") + onOff(sb.hunt) + " ▸"; }, nullptr, toggle(&SB::hunt), nullptr},
      {[] { return std::string("FULL DNA FOR ALL SPECIES  ◂ ") + onOff(sb.unlock) + " ▸"; }, nullptr, toggle(&SB::unlock), nullptr},
      {[] { return std::string("MONTHLY COSTS  ◂ ") + onOff(sb.upkeep) + " ▸"; }, nullptr, toggle(&SB::upkeep), nullptr},
      {fixed("START NEW SANDBOX"), [] { Opts o; o.sandbox = true; o.size = SIZES[sb.size]; o.money = MONEY[sb.money]; o.escapes = sb.escapes; o.hunt = sb.hunt; o.unlock = sb.unlock; o.upkeep = sb.upkeep; newGame(o); }, nullptr, nullptr},
      {fixed("BACK"), [] { Main::setState("title"); }, nullptr, nullptr},
    };
    menu.y = 160; menu.w = 660; menu.h = 46; menu.gap = 7;
  }
  void enter(const Arg&) override { t = 0; menu.sel = 0; Main::setCursor(true); }
  void input(float) override { if (I::hit("back")) { A::sfx("menuBack"); Main::setState("title"); return; } menuInput(menu); }
  void update(float dt) override { t += dt; }
  void draw(Canvas& ctx) override {
    paintedBack(ctx, t, 0.62);
    txt(ctx, "SANDBOX", W / 2, 80, 60, GOLD);
    bodyText(ctx, "Every animal and building, a big island, no time limit – your own rules.", W / 2, 124, 20, SOFT);
    menuDraw(ctx, menu, (float)t);
    auto s = saveInfo("sandbox");
    if (s) bodyText(ctx, "Saved sandbox: island " + std::to_string(s->N) + " × " + std::to_string(s->N) + ", day " + std::to_string(s->day + 1) + ", " + dateOf(s->saved), W / 2, 662, 15, "#7fd0ff");
    bodyText(ctx, "Left / right changes a setting · Enter starts · Esc goes back", W / 2, 692, 17, SOFT);
  }
};

// title menu: continue, campaign, sandbox (and QUIT in the native version)
static std::string lastSave() {
  auto a = saveInfo("campaign"), b = saveInfo("sandbox");
  if (!a && !b) return "";
  return !b || (a && a->saved > b->saved) ? "campaign" : "sandbox";
}
void titleEnter() { inGame = false; }
void windowClosed() { if (inGame) saveGame(true); }

void initGame() {
  initData();
  CATS = {
    {"select", "Select", "select", {}},
    {"build", "Enclosures", "fence_w", {"path", "fence_w", "fence_s", "feed_h", "feed_c", "dig", "fill"}},
    {"herbs", "Herbivores", "trike", {}},
    {"carns", "Carnivores", "rex", {}},
    {"guests", "Guests", "food", {"food", "drinks", "icecream", "restaurant", "toilet", "bench", "platform", "playground", "souvenir", "museum", "petting", "adventure", "fountain", "statue"}},
    {"park", "Services", "hatchery", {"hatchery", "lab", "ranger_st", "vet"}},
    {"nature", "Nature", "palm", {"palm", "jungle", "araucaria", "fern", "bush", "rock"}},
    {"tools", "Tools", "demolish", {"demolish", "dart"}},
  };
  for (auto& p : SPECIES) CATS[p.diet == 'c' ? 3 : 2].items.push_back(p.key);
  sbLoad();
  registerState("play", playState = new Play());
  registerState("islandover", new IslandOver());
  registerState("islands", new Islands());
  registerState("sandbox", new Sandbox());
  initAlmanac();
}
// called after UI::init (the title state exists then)
void initTitleMenu() {
  auto fixed = [](const char* s) { return [s] { return std::string(s); }; };
  UI::titleMenu().items = {
    {[] { return lastSave() == "sandbox" ? std::string("CONTINUE SANDBOX") : std::string("CONTINUE"); }, [] { if (!loadGame(lastSave())) A::sfx("deny"); }, nullptr, [] { return lastSave().empty(); }},
    {fixed("CAMPAIGN"), [] { Main::setState("islands"); }, nullptr, nullptr},
    {fixed("SANDBOX"), [] { Main::setState("sandbox"); }, nullptr, nullptr},
    {fixed("ALMANAC"), [] { Main::setState("almanac"); }, nullptr, nullptr},
    {fixed("HOW TO PLAY"), [] { Main::setState("controls"); }, nullptr, nullptr},
    {fixed("OPTIONS"), [] { Main::setState("options"); }, nullptr, nullptr},
    {fixed("HIGHSCORES"), [] { Main::setState("highscores"); }, nullptr, nullptr},
    {fixed("QUIT"), [] { Main::quit(); }, nullptr, nullptr},
  };
}

/* ---------- the large mouse pointer in the colours of the park: cream with a gold stripe ---------- */
namespace Ptr {
void pointer(Canvas& c, double x, double y) {
  c.save(); c.translate(x, y);
  auto shape = [&] { c.beginPath(); c.moveTo(0, 0); c.lineTo(0, 27); c.lineTo(7, 21); c.lineTo(12.5, 32); c.lineTo(18.5, 29.5); c.lineTo(13, 18.5); c.lineTo(22, 18.5); c.closePath(); };
  c.save(); c.translate(2.5, 3); shape(); c.fillStyle("rgba(0,0,0,0.35)"); c.fill(); c.restore();
  shape(); c.fillStyle("#f6efd8"); c.fill();
  c.beginPath(); c.moveTo(4.6, 9); c.lineTo(4.6, 19.5); c.lineCap(BL_STROKE_CAP_ROUND); c.lineWidth(3); c.strokeStyle(GOLD); c.stroke();
  shape(); c.lineJoin(BL_STROKE_JOIN_ROUND); c.lineWidth(3.2); c.strokeStyle(OUT); c.stroke();
  c.restore();
}
}  // namespace Ptr

/* ---------- test hooks (main.cpp) ---------- */
namespace Test {
std::string info() {
  Park* s = S();
  if (!s || s->demo) return "demo";
  char b[200];
  std::snprintf(b, sizeof b, "day %d money %s guests %zu dinos %zu stars %.1f%s", s->day, money(s->money).c_str(), s->guests.size(), s->dinos.size(), s->stars, s->over.empty() ? "" : (" over " + s->over).c_str());
  return b;
}
void startLevel(int level, bool sandbox) {
  Opts o;
  if (sandbox) { const char* sz = SDL_getenv("DH_SANDBOX_SIZE"); o.sandbox = true; o.size = sz ? std::atoi(sz) : SIZES[1]; o.money = 1000000; o.unlock = true; }
  else o.level = level;
  newGame(o);
}
void setSpeed(int s) { speed = s; }
// --select dino|<species>|guest|<building type>|fence|region: select it and centre the view on it; panel:lab|park|staff opens a panel
void select(const std::string& what) {
  Park& p = *S();
  sel = Sel();
  if (what.rfind("panel:", 0) == 0) { panelMode = what.substr(6); return; }
  double ci = -1, cj = -1;
  for (auto& d : p.dinos) if (d->sp == what) { sel.dino = d; return; }
  if (what == "dino" && !p.dinos.empty()) { sel.dino = p.dinos[0]; ci = sel.dino->x; cj = sel.dino->y; }
  else if (what == "guest" && !p.guests.empty()) { sel.guest = p.guests[0]; ci = sel.guest->x; cj = sel.guest->y; }
  else if (what == "fence") { for (size_t k = 0; k < p.fence.size(); k++) if (p.fence[k]) { sel.fence = (int)k; ci = k % Sim::N; cj = k / Sim::N; break; } }
  else if (what == "region") { for (auto& r : p.regions) if (r.encl) { sel.region = r.id; ci = r.tiles[0] % Sim::N; cj = r.tiles[0] / Sim::N; break; } }
  else for (auto& b : p.buildings) if (b->type == what) { sel.b = b; ci = b->i + b->n / 2.0; cj = b->j + b->n / 2.0; break; }
  if (ci >= 0) R::centerOn(ci, cj);
}
void setTool(const std::string& k) { for (auto& c : CATS) for (auto& it : c.items) if (it == k) cat = c.k; DH::setTool(k); }
void setView(int v) { view = v; }
void center(const std::string& what, double z) { select(what); sel = Sel(); panelMode.clear(); R::cam.z = z; }
void dayTime(double ph) { S()->dayT = ph * DAY; }
void storm() { S()->storm = DAY * 1.5 - 5; }
void over(const std::string& how) { if (how == "won") S()->won = true; S()->over = how; }
}  // namespace Test
}  // namespace DH
