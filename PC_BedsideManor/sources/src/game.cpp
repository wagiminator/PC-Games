// BEDSIDE MANOR (native): interface, building tools, panels, theme, saving and the play state (counterpart of js/game.js)
#include <cmath>
#include <fstream>
#include <set>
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

namespace BM {
const char* OUT = "#1c2233";
bool cheat = false;
std::unique_ptr<Run> run;
using namespace Sim;
using UI::txt; using UI::panel; using UI::wrap;
static const char* TEAL = "#3bb3a8";
static const char* GOLD = "#ffd36b";
static const char* SOFT = "#e6eef4";
static const char* PINK = "#ff8fb1";
static bool inRect(float x, float y, float w, float h) { return UI::inRect(I::mouse.x, I::mouse.y, x, y, w, h); }
static std::string fmt(double v) { return U::fmt(v); }
static std::string money(double v) { return v < 0 ? "-$" + U::fmt(-v) : "$" + U::fmt(v); }

// text that must stay inside its box: a little smaller first, then shortened with an ellipsis
static void bodyText(Canvas& c, std::string s, float x, float y, float size, const std::string& color, Align align = Align::Center, float maxW = 0) {
  if (maxW > 0) {
    float sz = size; c.font(700, sz, Family::Body);
    while (c.measureText(s) > maxW && sz > size * 0.78f) { sz -= 0.5f; c.font(700, sz, Family::Body); }
    if (c.measureText(s) > maxW) {
      auto pop = [&] { do { s.pop_back(); } while (!s.empty() && ((unsigned char)s.back() & 0xC0) == 0x80); };
      while (s.size() > 2 && c.measureText(s + "…") > maxW) pop();
      while (!s.empty() && s.back() == ' ') s.pop_back();
      s += "…";
    }
    size = sz;
  }
  UI::bodyText(c, s, x, y, size, color.c_str(), align);
}

/* ---------- theme ---------- */
std::string stageLabel() { return "1"; }
void onCheat(bool on) { if (on && S) S->money += 100000; }
void back(Canvas& ctx, float t, const std::string& kind) {
  const Img& ti = Gfx::title();
  if (ti.ok()) {
    double z = 1.03 + std::sin(t * 0.2) * 0.015;
    ctx.save(); ctx.translate(W / 2, H / 2); ctx.scale(z, z); ctx.drawImage(ti, -W / 2, -H / 2, W, H); ctx.restore();
  } else { ctx.fillStyle("#7cc6e8"); ctx.fillRect(0, 0, W, H); }
  ctx.fillStyle(kind == "menu" ? "rgba(14,26,40,0.66)" : "rgba(14,26,40,0.18)"); ctx.fillRect(0, 0, W, H);
}
void logo(Canvas& ctx, float t, float y) {
  ctx.save(); ctx.translate(W / 2, y); ctx.rotate(std::sin(t * 0.8) * 0.01);
  Grad g = linear(0, -50, 0, 40); g.stop(0, "#ffffff"); g.stop(1, "#bff2ea");
  UI::txtGrad(ctx, "BEDSIDE MANOR", 0, 0, 92, g);
  ctx.restore();
  bodyText(ctx, "A HOSPITAL FOR THE STRANGELY AILING", W / 2, y + 64, 22, "#fff7e0");
}

/* ---------- saving: one save file in the data folder (the browser version keeps it in localStorage) ---------- */
static std::string saveFile() { return Store::folder() + "save.txt"; }
static std::string readSave() {
  std::ifstream f(osPath(saveFile()), std::ios::binary);
  if (!f) return "";
  std::stringstream ss; ss << f.rdbuf();
  return ss.str();
}
static bool hasSave() { std::ifstream f(osPath(saveFile())); return (bool)f; }
static void toast(const std::string& s);
static void saveGame(bool quiet) {
  std::string tmp = saveFile() + ".tmp";
  bool ok = false;
  { std::ofstream f(osPath(tmp), std::ios::binary); if (f) { f << serialize(); ok = (bool)f; } }
  if (ok) ok = SDL_RenamePath(tmp.c_str(), saveFile().c_str());
  if (!quiet) toast(ok ? "Game saved" : "Could not save");
}
static void dropSave() { SDL_RemovePath(saveFile().c_str()); }
static bool loadGame() {
  std::string d = readSave();
  if (d.empty() || !Sim::load(d)) return false;
  R::invalidate();
  return true;
}

/* ---------- state of the interface ---------- */
struct Tool {
  std::string kind, type, phase; bool turn = false; int room = 0;
  std::optional<Rect> rc; std::optional<Door> door;
};
struct Sel { PP p; RP r; OP o; bool any() const { return p || r || o; } };
struct Modal { std::string kind; double t = 0; std::string tab = "overview"; int level = 0; std::string diff = "normal"; SandboxOpts o; int page = 0; };
struct Toast { std::string s; double t; };
struct Tick { std::string s; double t; bool pa; };
struct Tile { int i, j; double fi, fj; };
struct Drag { int ai, aj, bi, bj; };
struct Pan { float x, y; double cx, cy; bool moved; };
struct Btn { float x, y, w, h; std::function<void()> act; };
static std::optional<Tool> tool;
static std::string cat;
static Sel sel;
static int speed = 1;
static bool timePaused = false;
static std::optional<Modal> modal;
static std::optional<Toast> toastMsg;
static std::optional<Tile> hoverTile;
static double quakeT = 0;
static std::optional<Drag> drag;
static std::optional<Pan> pan;
static std::string hireRole = "doctor";
static std::vector<Tick> tick;
static std::vector<Btn> buttons;
static void toast(const std::string& s) { toastMsg = Toast{s, 0}; }
static void ticker(const std::string& s, bool pa = false) { tick.push_back({s, 0, pa}); if (tick.size() > 4) tick.erase(tick.begin()); }
// the loudspeaker: a chime, then the recorded announcement (or the voice), and the words in the ticker
static void say(const std::string& key) {
  std::string s = paText(key); if (s.empty()) return;
  A::sfx("chime");
  Main::later(0.9f, [key, s] { if (!A::paClip(key)) { A::SayOpt o; o.rate = 0.98f; o.pitch = 1.05f; A::say(s, o); } });
  ticker(s, true);
}
static double sum(const std::map<std::string, double>& m) { double s = 0; for (auto& [k, v] : m) s += v; return s; }
static double get(const std::map<std::string, double>& m, const char* k) { auto it = m.find(k); return it == m.end() ? 0 : it->second; }
static long long score() { return (long long)std::max(0.0, std::round(S->money + S->rep * 60 + S->stats.cured * 800 - date().m * 2000)); }
static void unlock(int n);

/* ---------- layout ---------- */
static const float TOP = 44, BAR = 86;
struct CatDef { const char* k; const char* label; };
static const CatDef CATS[] = {{"rooms", "ROOMS"}, {"corridor", "FURNISH"}, {"equip", "EQUIP ROOMS"}, {"hire", "HIRE STAFF"}, {"sell", "SELL"}};
static const float CATW = 128;
struct Rc { float x, y, w, h; };
static Rc catRect(int n) { return {10 + n * (CATW + 6), H - BAR + 8, CATW, 30}; }
// the room the player is furnishing right now (only one at a time)
static RP building() { for (auto& r : S->rooms) if (r->building) return r; return nullptr; }
static const std::vector<std::string> DECOR = {"plant", "radiator", "bin", "magazines", "extinguisher", "cooler", "bench"};
struct ItemB { std::string k, kind; bool need = false; int left = 0; std::string label; double cost = 0; std::string icon; bool locked = false; };
static std::vector<ItemB> allItems() {
  std::vector<ItemB> out;
  RP br = building();
  if (br) {
    auto need = needs(*br);
    for (auto& n : need) { ItemB it; it.k = n.type; it.kind = "obj"; it.need = true; it.left = n.want - n.have; it.label = OBJ.at(n.type).name; it.icon = OBJ.at(n.type).spr; out.push_back(it); }
    std::vector<std::string> extra;
    for (auto& k : EQUIP) {
      auto& rs = OBJ.at(k).rooms; bool fits = std::find(rs.begin(), rs.end(), br->type) != rs.end();
      bool isNeed = false; for (auto& n : need) if (n.type == k) isNeed = true;
      if (fits && !isNeed) extra.push_back(k);
    }
    for (auto& k : DECOR) extra.push_back(k);
    for (auto& k : extra) { ItemB it; it.k = k; it.kind = "obj"; it.label = OBJ.at(k).name; it.cost = OBJ.at(k).cost; it.icon = OBJ.at(k).spr; out.push_back(it); }
    return out;
  }
  if (cat == "rooms") for (auto& k : ROOM_ORDER) if (roomOffered(k)) { ItemB it; it.k = k; it.kind = "room"; it.label = ROOMS.at(k).shortName; it.cost = ROOMS.at(k).cost; it.icon = OBJ.at(ROOMS.at(k).main).spr; it.locked = roomLocked(k); out.push_back(it); }
  if (cat == "corridor") for (auto& k : CORRIDOR) { ItemB it; it.k = k; it.kind = "obj"; it.label = OBJ.at(k).name; it.cost = OBJ.at(k).cost; it.icon = OBJ.at(k).spr; out.push_back(it); }
  if (cat == "equip") for (auto& k : EQUIP) { ItemB it; it.k = k; it.kind = "obj"; it.label = OBJ.at(k).name; it.cost = OBJ.at(k).cost; it.icon = OBJ.at(k).spr; out.push_back(it); }
  return out;
}
// the row shows eleven pieces at a time
static const size_t PER = 11;
static size_t page = 0;
static size_t pages() { return std::max<size_t>(1, (allItems().size() + PER - 1) / PER); }
static std::vector<ItemB> items() {
  auto a = allItems(); size_t n = std::max<size_t>(1, (a.size() + PER - 1) / PER); page = std::min(page, n - 1);
  return std::vector<ItemB>(a.begin() + std::min(a.size(), page * PER), a.begin() + std::min(a.size(), page * PER + PER));
}
static void turnPage(int d) { size_t n = pages(); if (n > 1) { page = (page + d + n) % n; A::sfx("tool"); } }
static Rc itemRect(int n) { return {10 + n * 112.f, H - BAR - 96, 106, 92}; }

/* ---------- drawing the interface ---------- */
static void rr(Canvas& c, float x, float y, float w, float h, float r) { c.beginPath(); c.roundRect(x, y, w, h, r); }
static void btn(Canvas& c, float x, float y, float w, const std::string& label, std::function<void()> act, const char* col = "rgba(59,179,168,0.9)", float h = 28, float size = 15) {
  bool hov = inRect(x, y, w, h);
  c.fillStyle(hov ? "#5fd0c4" : col); rr(c, x, y, w, h, 7); c.fill();
  if (label == "‹" || label == "›") {   // the page arrows are drawn: the built-in fonts have no such letters
    float d = label == "‹" ? -1.f : 1.f, mx = x + w / 2, my = y + h / 2; c.strokeStyle("#ffffff"); c.lineWidth(3); c.lineCap(BL_STROKE_CAP_ROUND); c.lineJoin(BL_STROKE_JOIN_ROUND);
    c.beginPath(); c.moveTo(mx - d * 3, my - 6); c.lineTo(mx + d * 3, my); c.lineTo(mx - d * 3, my + 6); c.stroke(); c.lineCap(BL_STROKE_CAP_BUTT);
  } else
    bodyText(c, label, x + w / 2, y + h / 2 + 1, size, "#ffffff", Align::Center, w - 4);
  buttons.push_back({x, y, w, h, std::move(act)});
}
struct SpeedBtn { int s; float x, y, w, h; };
static const SpeedBtn SPEEDBTN[4] = {{0, W - 168, 7, 36, 30}, {1, W - 128, 7, 36, 30}, {2, W - 88, 7, 36, 30}, {3, W - 48, 7, 36, 30}};
struct TopBtn { const char* k; const char* label; float x, w, y, h; };
static const TopBtn TOPBTN[3] = {{"hospital", "HOSPITAL", 850, 96, 7, 30}, {"staff", "STAFF", 952, 70, 7, 30}, {"menu", "MENU", 1028, 70, 7, 30}};
static void topButton(Canvas& c, const TopBtn& b, bool on) {
  bool hov = inRect(b.x, b.y, b.w, b.h);
  c.fillStyle(on ? TEAL : hov ? "rgba(255,255,255,0.26)" : "rgba(255,255,255,0.14)"); rr(c, b.x, b.y, b.w, b.h, 6); c.fill();
  bodyText(c, b.label, b.x + b.w / 2, b.y + 16, 15, "#ffffff");
}
static int patientsIn() { int n = 0; for (auto& p : S->people) if (p->kind == "patient" && p->state != "home") n++; return n; }
static void drawTop(Canvas& c) {
  Date d = date();
  c.fillStyle(linear(0, 0, 0, TOP).stop(0, "rgba(22,38,56,0.95)").stop(1, "rgba(30,52,72,0.92)")); c.fillRect(0, 0, W, TOP);
  c.fillStyle("rgba(160,220,215,0.5)"); c.fillRect(0, TOP - 2, W, 2);
  bodyText(c, "$" + fmt(S->money), 16, 22, 24, S->money < 0 ? "#ff8a80" : GOLD, Align::Left);
  bodyText(c, std::to_string(d.day) + " " + MONTHS[d.month] + " · Year " + std::to_string(d.year), 190, 22, 19, SOFT, Align::Left);
  // reputation bar
  bodyText(c, "Reputation", 390, 22, 17, SOFT, Align::Left);
  c.fillStyle("rgba(0,0,0,0.4)"); rr(c, 488, 13, 150, 18, 9); c.fill();
  double rp = S->rep / 1000; c.fillStyle(rp > 0.4 ? TEAL : rp > 0.2 ? "#f2b84b" : "#e85d5d"); rr(c, 488, 13, (float)(150 * rp), 18, 9); c.fill();
  bodyText(c, std::to_string((int)std::lround(S->rep)), 563, 22, 15, "#ffffff");
  bodyText(c, "Cured " + std::to_string(S->stats.cured), 660, 22, 18, SOFT, Align::Left);
  bodyText(c, "In: " + std::to_string(patientsIn()), 770, 22, 18, SOFT, Align::Left);
  for (auto& b : TOPBTN) topButton(c, b, (std::string(b.k) == "hospital" && modal && modal->kind == "hospital") || (std::string(b.k) == "staff" && modal && modal->kind == "staff"));
  for (auto& b : SPEEDBTN) {
    bool on = (speed == b.s && !timePaused) || (b.s == 0 && timePaused);
    c.fillStyle(on ? TEAL : "rgba(255,255,255,0.14)"); rr(c, b.x, b.y, b.w, b.h, 6); c.fill();
    c.fillStyle("#fff");
    if (b.s == 0) { c.fillRect(b.x + 12, b.y + 8, 4, 14); c.fillRect(b.x + 20, b.y + 8, 4, 14); }
    else for (int n = 0; n < b.s; n++) { float x0 = b.x + 18 - b.s * 4 + n * 8; c.beginPath(); c.moveTo(x0, b.y + 8); c.lineTo(x0 + 8, b.y + 15); c.lineTo(x0, b.y + 22); c.fill(); }
  }
}
static void setTool(std::optional<Tool> t);
static RP selRoom() { return sel.r; }
// a little loudspeaker in front of an announcement (the browser version writes the emoji 📢)
static void speaker(Canvas& c, float x, float y, float s) {
  c.save(); c.translate(x, y); c.scale(s, s);
  c.strokeStyle(OUT); c.lineWidth(2.6); c.lineJoin(BL_STROKE_JOIN_ROUND);
  auto horn = [&] { c.beginPath(); c.moveTo(-7, -3); c.lineTo(-3, -3); c.lineTo(4, -8); c.lineTo(4, 8); c.lineTo(-3, 3); c.lineTo(-7, 3); c.closePath(); };
  horn(); c.stroke(); c.fillStyle("#ff6b5b"); horn(); c.fill();
  c.restore();
}
static void drawBar(Canvas& c) {
  c.fillStyle(linear(0, H - BAR, 0, H).stop(0, "rgba(30,52,72,0.93)").stop(1, "rgba(18,30,46,0.97)")); c.fillRect(0, H - BAR, W, BAR);
  c.fillStyle("rgba(160,220,215,0.5)"); c.fillRect(0, H - BAR, W, 2);
  for (int n = 0; n < 5; n++) {
    Rc r = catRect(n); std::string k = CATS[n].k;
    bool on = cat == k || (k == "sell" && tool && tool->kind == "sell") || (k == "hire" && modal && modal->kind == "hire");
    bool hov = inRect(r.x, r.y, r.w, r.h);
    c.fillStyle(on ? TEAL : hov ? "rgba(255,255,255,0.24)" : "rgba(255,255,255,0.12)"); rr(c, r.x, r.y, r.w, r.h, 8); c.fill();
    bodyText(c, CATS[n].label, r.x + r.w / 2, r.y + 16, 16, "#fff");
  }
  // what the tool does / hints
  std::string hint = "Click people, rooms and things to look at them · right drag moves the view · wheel zooms";
  if (tool && tool->kind == "room") hint = tool->phase == "door" ? "Click a wall of the new room for its door · right click goes back" : "Drag a rectangle for the " + ROOMS.at(tool->type).name + " (at least " + std::to_string(ROOMS.at(tool->type).w) + " x " + std::to_string(ROOMS.at(tool->type).h) + ") · right click cancels";
  if (tool && tool->kind == "obj") hint = "Click to place the " + OBJ.at(tool->type).name + " (" + (tool->room && needLeft(roomById(tool->room), tool->type) ? std::string("included") : "$" + fmt(OBJ.at(tool->type).cost)) + ") · R turns it · right click stops";
  else if (building()) hint = "Pick a piece below and put it into the new room · click a placed piece to move it · Done opens the room";
  if (tool && tool->kind == "sell") hint = "Click furniture you bought to sell it for half its price · rooms are sold in their window";
  bodyText(c, hint, 10, H - 24, 16, SOFT, Align::Left, 680);
  // the latest messages
  for (auto& m : tick) m.t += Main::drawTime;
  tick.erase(std::remove_if(tick.begin(), tick.end(), [](const Tick& m) { return m.t >= 14; }), tick.end());
  size_t from = tick.size() > 2 ? tick.size() - 2 : 0;
  for (size_t n = from; n < tick.size(); n++) {
    auto& m = tick[n]; size_t row = n - from; bool last = n == tick.size() - 1;
    double a = std::min(1.0, (14 - m.t) / 2); double ga = c.globalAlpha(); c.globalAlpha(a);
    float y = H - BAR + 22 + row * 24.f, maxW = W - 712 - (m.pa ? 26 : 0);
    bodyText(c, m.s, W - 12, y, 16, last ? "#ffffff" : "#b9c8d4", Align::Right, maxW);
    if (m.pa) { c.font(700, 16, Family::Body); float w = (float)std::min<double>(maxW, c.measureText(m.s)); speaker(c, W - 12 - w - 14, y, 1); }
    c.globalAlpha(ga);
  }
  // furnishing a new room: what is missing, and the buttons to finish
  RP br = building();
  if (br) {
    float bx = 10, by = H - BAR - 96 - 70, bw = 620;
    panel(c, bx - 4, by - 4, bw, 60);
    std::vector<Need> miss; for (auto& n : needs(*br)) if (n.have < n.want) miss.push_back(n);
    std::string nm = ROOMS.at(br->type).name; for (auto& ch : nm) ch = (char)std::toupper((unsigned char)ch);
    bodyText(c, "FURNISHING THE " + nm, bx + 10, by + 14, 16, GOLD, Align::Left, 330);
    std::string ms;
    for (auto& n : miss) ms += (ms.empty() ? "" : ", ") + std::to_string(n.want - n.have) + " × " + OBJ.at(n.type).name;
    bodyText(c, !miss.empty() ? "Place: " + ms : "All set – open the room!", bx + 10, by + 38, 14, !miss.empty() ? "#ffffff" : "#8fd8a8", Align::Left, 330);
    btn(c, bx + 344, by + 8, 84, "Auto", [br] { Check res = autoFurnish(br); if (res.ok) { A::sfx("build"); setTool(std::nullopt); } else { A::sfx("deny"); toast(res.why); } }, "rgba(255,255,255,0.16)", 36);
    btn(c, bx + 434, by + 8, 84, "Done", [br] { Check res = finishRoom(br); if (res.ok) { A::sfx("room"); setTool(std::nullopt); sel = Sel(); sel.r = br; } else { A::sfx("deny"); toast(res.why); } }, !miss.empty() ? "rgba(255,255,255,0.16)" : "rgba(59,179,168,0.95)", 36);
    btn(c, bx + 524, by + 8, 84, "Cancel", [br] { cancelRoom(br); R::invalidate(); setTool(std::nullopt); A::sfx("demolish"); toast("Room given up – money back"); }, "rgba(200,80,80,0.85)", 36);
  }
  // item row of the open category
  auto its = items();
  if (!its.empty()) {
    Rc r0 = itemRect(0), r1 = itemRect((int)its.size() - 1);
    c.fillStyle("rgba(18,30,46,0.88)"); rr(c, r0.x - 6, r0.y - 6, r1.x + r1.w - r0.x + 12, r0.h + 12, 12); c.fill();
    if (size_t pn = pages(); pn > 1) {
      float px = itemRect((int)PER - 1).x + 110;
      btn(c, px, r0.y, 30, "›", [] { turnPage(1); }, "rgba(59,179,168,0.9)", 44); btn(c, px, r0.y + 48, 30, "‹", [] { turnPage(-1); }, "rgba(40,66,88,0.95)", 44);
      bodyText(c, "Page " + std::to_string(page + 1) + " of " + std::to_string(pn), px + 26, r0.y - 14, 13, "#ffffff", Align::Right);
    }
    for (size_t n = 0; n < its.size(); n++) {
      const ItemB& it = its[n]; Rc r = itemRect((int)n);
      bool on = tool && tool->type == it.k, hov = inRect(r.x, r.y, r.w, r.h);
      bool afford = !it.locked && (it.need || S->money >= it.cost || cheat);
      c.fillStyle(on ? "rgba(59,179,168,0.9)" : hov ? "rgba(255,255,255,0.2)" : "rgba(255,255,255,0.08)"); rr(c, r.x, r.y, r.w, r.h, 10); c.fill();
      R::icon(c, it.icon, r.x + r.w / 2, r.y + 36, 58);
      c.globalAlpha(afford ? 1 : 0.5);
      std::string lb = it.label;
      if (lb.size() > 14) { lb = lb.substr(0, 13); while (!lb.empty() && ((unsigned char)lb.back() & 0xC0) == 0x80) lb.pop_back(); lb += "…"; }
      bodyText(c, lb, r.x + r.w / 2, r.y + 70, 13, "#ffffff");
      if (it.need) bodyText(c, it.left ? std::to_string(it.left) + " to place" : "✔ placed", r.x + r.w / 2, r.y + 84, 13, it.left ? "#ffd27a" : "#8fd8a8");
      else if (it.locked) bodyText(c, "Research first", r.x + r.w / 2, r.y + 84, 13, "#ff9a8a");
      else bodyText(c, "$" + fmt(it.cost), r.x + r.w / 2, r.y + 84, 13, GOLD);
      c.globalAlpha(1);
      if (it.need && it.left) { c.strokeStyle("#ffd27a"); c.lineWidth(2); rr(c, r.x + 1, r.y + 1, r.w - 2, r.h - 2, 10); c.stroke(); }
    }
    // tooltip
    for (size_t n = 0; n < its.size(); n++) {
      const ItemB& it = its[n]; Rc r = itemRect((int)n);
      if (!inRect(r.x, r.y, r.w, r.h)) continue;
      std::string info;
      if (it.kind == "room") {
        const RoomDef& rd = ROOMS.at(it.k);
        info = (it.locked ? "Not invented yet – build a Research Lab and let a doctor work on it. " : "") + rd.info;
        if (!rd.staff.empty() && !rd.surgeon && !rd.teacher && it.k != "canteen") { std::string sn = STAFF.at(rd.staff).name; for (auto& ch : sn) ch = (char)std::tolower((unsigned char)ch); info += " Needs a " + sn + (rd.psych ? " with psychiatry training" : "") + "."; }
      } else {
        const ObjDef& od = OBJ.at(it.k);
        if (it.need) info = "Needed in the " + ROOMS.at(building()->type).name + " – included in its price." + (od.info.empty() ? "" : " " + od.info);
        else {
          info = od.info;
          if (!od.rooms.empty()) { std::string l; for (auto& k : od.rooms) l += (l.empty() ? "" : ", ") + ROOMS.at(k).shortName; info += " For: " + l + "."; }
          else if (od.inRooms) info += " Fits in the hall and in rooms.";
        }
      }
      float tw = 380, tx = std::min(W - tw - 10, r.x), ty = r.y - 122;
      panel(c, tx, ty, tw, 114);
      bodyText(c, it.kind == "room" ? ROOMS.at(it.k).name : OBJ.at(it.k).name, tx + 12, ty + 18, 17, GOLD, Align::Left);
      wrap(c, info, tx + 12, ty + 40, tw - 24, 18, 14, "#ffffff");
    }
  }
}

// the advisor: first steps on the way to a working hospital
struct Step { const char* s; std::function<bool()> f; };
static const std::vector<Step>& STEPS() {
  static const std::vector<Step> v = {
    {"Put a Reception Desk in the hall", [] { for (auto& o : S->objs) if (o->type == "reception") return true; return false; }},
    {"Hire a receptionist", [] { for (auto& p : S->people) if (p->role == "receptionist") return true; return false; }},
    {"Build a GP's Office", [] { for (auto& r : S->rooms) if (r->type == "gp" && !r->building) return true; return false; }},
    {"Hire a doctor", [] { for (auto& p : S->people) if (p->role == "doctor") return true; return false; }},
    {"Benches for the waiting patients", [] { int n = 0; for (auto& o : S->objs) if (o->type == "bench") n++; return n >= 2; }},
    {"Build a Pharmacy and hire a nurse", [] { bool a = false, b = false; for (auto& r : S->rooms) if (r->type == "pharmacy") a = true; for (auto& p : S->people) if (p->role == "nurse") b = true; return a && b; }},
    {"An Examination Room helps diagnosis", [] { for (auto& r : S->rooms) if (r->type == "exam" || r->type == "scope") return true; return false; }},
    {"Toilets, drinks and a handyman", [] {
       bool a = false, b = false, c = false;
       for (auto& r : S->rooms) if (r->type == "toilets") a = true;
       for (auto& o : S->objs) if (o->type == "drinks" || o->type == "cooler") b = true;
       for (auto& p : S->people) if (p->role == "handyman") c = true;
       return a && b && c; }},
  };
  return v;
}
static void drawSteps(Canvas& c) {
  if (S->stepsDone) return;
  std::vector<bool> done; bool all = true;
  for (auto& s : STEPS()) { done.push_back(s.f()); all = all && done.back(); }
  if (all) { S->stepsDone = true; ticker("Well done – the hospital is up and running!"); return; }
  float x = 10, y = TOP + 10, w = 290;
  c.fillStyle("rgba(20,34,50,0.82)"); rr(c, x, y, w, 30 + STEPS().size() * 21.f, 10); c.fill();
  bodyText(c, "FIRST STEPS", x + 12, y + 16, 15, GOLD, Align::Left);
  for (size_t n = 0; n < STEPS().size(); n++) bodyText(c, std::string(done[n] ? "✔ " : "• ") + STEPS()[n].s, x + 12, y + 38 + n * 21.f, 13, done[n] ? "#8fd8a8" : "#ffffff", Align::Left);
}
static int nEvents() { return (S->emerg ? 1 : 0) + (S->epi ? 1 : 0) + (S->vip ? 1 : 0) + (winter() ? 1 : 0); }
static void drawGoals(Canvas& c) {
  float x = W - 280, y = TOP + 10;
  c.fillStyle("rgba(20,34,50,0.82)"); rr(c, x, y, 270, 98, 10); c.fill();
  // what is going on right now: emergency, epidemic, visitor
  struct Ev { std::string a, b, col; };
  std::vector<Ev> ev;
  if (S->emerg) ev.push_back({"EMERGENCY " + std::to_string(S->emerg->cured) + "/" + std::to_string(S->emerg->n) + " " + DIS.at(S->emerg->dis).name, std::to_string((int)std::max(0.0, std::ceil(S->emerg->until - S->day))) + " days left", "#ff8a80"});
  if (S->epi) ev.push_back({"EPIDEMIC: " + std::to_string(infected().size()) + " infected", S->epi->declared ? "declared" : "inspector in " + std::to_string((int)std::max(0.0, std::ceil(S->epi->until - S->day))) + " days", "#9fe08a"});
  if (S->vip) ev.push_back({"VISITOR: " + S->vip->name, "is looking round", GOLD});
  if (winter()) ev.push_back({"Winter", "radiators keep people happy", "#a9d4ff"});
  // shown side by side at the top of the view
  for (size_t n = 0; n < ev.size(); n++) {
    float xx = std::max(S->stepsDone ? 10.f : 310.f, W / 2 - (ev.size() * 236) / 2.f) + n * 236, yy = TOP + 8;
    c.fillStyle("rgba(20,34,50,0.82)"); rr(c, xx, yy, 228, 40, 10); c.fill();
    bodyText(c, ev[n].a, xx + 10, yy + 13, 13, ev[n].col, Align::Left, 210); bodyText(c, ev[n].b, xx + 10, yy + 29, 12, SOFT, Align::Left, 210);
  }
  Date d = date(); const Level& L = level();
  if (L.sandbox) {
    bodyText(c, "SANDBOX · month " + std::to_string(d.m + 1), x + 12, y + 16, 14, GOLD, Align::Left);
    std::pair<const char*, std::string> rows[3] = {{"Patients cured", fmt(S->stats.cured)}, {"Reputation", fmt(S->rep)}, {"Patients in", fmt(patientsIn())}};
    for (int n = 0; n < 3; n++) { bodyText(c, rows[n].first, x + 12, y + 38 + n * 21.f, 13, "#ffffff", Align::Left, 140); bodyText(c, rows[n].second, x + 258, y + 38 + n * 21.f, 13, SOFT, Align::Right, 100); }
    return;
  }
  bodyText(c, "GOALS · month " + std::to_string(d.m + 1) + " of " + std::to_string(L.months), x + 12, y + 16, 14, GOLD, Align::Left);
  auto gs = goals();
  for (size_t n = 0; n < gs.size(); n++) {
    auto& g = gs[n]; bool ok = g.have >= g.want; float yy = y + 38 + n * 21.f; bool m = g.label == "Bank balance";
    bodyText(c, g.label, x + 12, yy, 13, ok ? "#8fd8a8" : "#ffffff", Align::Left, 100);
    bodyText(c, (m ? "$" : "") + fmt(g.have) + " / " + (m ? "$" : "") + fmt(g.want), x + 258, yy, 13, ok ? "#8fd8a8" : SOFT, Align::Right, 140);
  }
}

/* ---------- the info window of the selected thing ---------- */
static const float PX = W - 316, PY = TOP + 118, PW = 306;
static void bar(Canvas& c, float x, float y, float w, double v, const char* col, const std::string& label) {
  bodyText(c, label, x, y + 7, 14, SOFT, Align::Left);
  c.fillStyle("rgba(0,0,0,0.4)"); rr(c, x + 96, y, w - 96, 14, 7); c.fill();
  c.fillStyle(col); rr(c, x + 96, y, std::max(6.f, (float)((w - 96) * std::max(0.0, std::min(1.0, v)))), 14, 7); c.fill();
}
static std::string stars(int n) { std::string s; for (int i = 0; i < 5; i++) s += i < n ? "★" : "☆"; return s; }
static std::string patientStatus(const Person& p) {
  if (p.state == "toReception" || p.state == "regWait") return "Waiting to register";
  if (p.state == "queue") {
    RP r = roomById(p.queueRoom); if (!r) return "Waiting";
    auto it = std::find(r->queue.begin(), r->queue.end(), p.id);
    return p.errand == "drink" ? "Getting a drink" : p.errand == "snack" ? "Getting a snack" : "Waiting for the " + r->def().name + (it != r->queue.end() ? " (" + std::to_string(it - r->queue.begin() + 1) + ". in line)" : "");
  }
  if (p.state == "eating") return p.sitting ? "Enjoying a meal" : "Carrying a tray";
  if (p.state == "inRoom") { RP r = roomById(p.room); return r ? r->type == "ward" ? "Resting on the Ward · " + std::to_string(std::min(99, (int)std::lround(p.t / ROOMS.at("ward").time * 100))) + " %" : "In the " + r->def().name : "In a room"; }
  if (p.state == "leaving") { RP r = roomById(p.room); return r ? "Leaving the " + r->def().name : "Leaving"; }
  if (p.state == "needRoom") return "Needs a " + ROOMS.at(p.need).name;
  if (p.state == "home") return p.cured ? "Cured – going home" : "Going home";
  return "…";
}
template <class V, class T> static bool contains(const V& v, const T& x) { return std::find(v.begin(), v.end(), x) != v.end(); }
static void drawPanel(Canvas& c) {
  if (!sel.any()) return;
  float h = 200;
  if (sel.p) {
    PP p = sel.p; if (!contains(S->people, p)) { sel = Sel(); return; }
    h = p->kind == "patient" ? 276 : p->kind == "vip" ? 160 : p->role == "doctor" || p->role == "nurse" ? 330 : 268;
    panel(c, PX, PY, PW, h);
    R::icon(c, p->spr + "_fi", PX + 34, PY + 44, 64);
    bodyText(c, p->name, PX + 70, PY + 22, 19, "#ffffff", Align::Left, PW - 114);
    if (p->kind == "vip") {
      bodyText(c, "Very important visitor", PX + 70, PY + 46, 15, GOLD, Align::Left, PW - 84);
      wrap(c, "Looks round the hospital and gives it marks: clean floors, watered plants, working machines, short queues and happy patients count.", PX + 14, PY + 92, PW - 28, 18, 14, "#dfe8ee");
    } else if (p->kind == "patient") {
      const Disease& dd = DIS.at(p->disease);
      bool tag = p->emergency || p->infected;
      bodyText(c, p->known || p->cured ? dd.name : "Not diagnosed yet · " + std::to_string((int)std::lround(p->cert * 100)) + "% sure", PX + 70, PY + 46, 15, p->known ? PINK : SOFT, Align::Left, PW - (tag ? 170 : 84));
      bodyText(c, patientStatus(*p), PX + 70, PY + 68, 14, GOLD, Align::Left, PW - 84);
      bar(c, PX + 14, PY + 92, PW - 28, p->health, p->health > 0.4 ? "#6ad08a" : "#e85d5d", "Health");
      bar(c, PX + 14, PY + 114, PW - 28, p->happy, p->happy > 0.4 ? "#ffd36b" : "#e85d5d", "Mood");
      bar(c, PX + 14, PY + 136, PW - 28, 1 - p->thirst, "#6ab8ff", "Thirst");
      bar(c, PX + 14, PY + 158, PW - 28, 1 - p->bladder, "#b48cff", "Toilet");
      bar(c, PX + 14, PY + 180, PW - 28, 1 - p->hunger, "#f0a45c", "Food");
      if (tag) bodyText(c, p->emergency ? "EMERGENCY" : "CONTAGIOUS", PX + PW - 14, PY + 46, 13, p->emergency ? "#ff8a80" : "#9fe08a", Align::Right);
      if (p->known || p->cured) wrap(c, dd.text, PX + 14, PY + 206, PW - 28, 15, 12.5, "#dfe8ee");
      if (p->state == "queue" && !p->called) btn(c, PX + 14, PY + h - 38, 116, "Treat first", [p] { if (treatFirst(*p)) toast(p->name + " goes to the front of the queue"); });
      if (p->state != "home") btn(c, PX + PW - 130, PY + h - 38, 116, "Send home", [p] {
        repAdd(-2); p->state = "home"; p->path = false;
        if (p->queueRoom) { RP r = roomById(p->queueRoom); if (r) r->queue.erase(std::remove(r->queue.begin(), r->queue.end(), p->id), r->queue.end()); }
        sel = Sel();
      });
    } else {
      bodyText(c, rank(*p) + (p->psych ? " · Psychiatrist" : "") + (p->surgeon ? " · Surgeon" : ""), PX + 70, PY + 46, 15, PINK, Align::Left, PW - 84);
      bodyText(c, p->role == "doctor" || p->role == "nurse" ? stars(p->skill) : "Skill " + stars(p->skill), PX + 70, PY + 68, 15, GOLD, Align::Left, PW - 84);
      std::string job;
      if (p->state == "class") job = std::string("In class: ") + (p->course == "psych" ? "psychiatry" : p->course == "surgeon" ? "surgery" : "medicine") + " – " + std::to_string((int)std::lround(p->learn * 100)) + " %";
      else if (p->state == "course") job = "On a course – back in " + std::to_string((int)std::max(1.0, std::ceil(p->courseUntil - S->day))) + " days";
      else if (p->job) job = p->role == "receptionist" ? "At the reception" : roomById(p->job) ? "Works in the " + roomById(p->job)->def().name : "";
      else if (p->state == "rest") job = "Having a break";
      else if (p->task) job = p->task->kind == "fix" ? "Repairing a machine" : p->task->kind == "water" ? "Watering a plant" : "Cleaning up";
      else job = "Looking for work";
      bodyText(c, job, PX + 14, PY + 96, 15, "#ffffff", Align::Left, PW - 28);
      bar(c, PX + 14, PY + 118, PW - 28, 1 - p->fatigue, p->fatigue < 0.7 ? "#6ad08a" : "#e85d5d", "Energy");
      bar(c, PX + 14, PY + 140, PW - 28, p->morale, p->morale > 0.4 ? "#ffd36b" : "#e85d5d", "Morale");
      bodyText(c, "Wage $" + fmt(p->wage) + " a month", PX + 14, PY + 170, 15, SOFT, Align::Left, PW - 28);
      if (p->role == "doctor" || p->role == "nurse") {
        // learning: away on a course for money, or in the hospital's own training room for free
        std::vector<std::pair<std::string, std::string>> kinds;
        for (auto& k : {std::pair<std::string, std::string>{"skill", "Skill"}, {"psych", "Psychiatry"}, {"surgeon", "Surgery"}}) if (canCourse(*p, k.first)) kinds.push_back(k);
        if (p->state == "class") btn(c, PX + 14, PY + 192, 130, "Leave the class", [p] { leaveClass(*p); }, "rgba(255,255,255,0.18)", 26);
        else if (!kinds.empty()) {
          bodyText(c, "Course (8 – 12 days away)", PX + 14, PY + 192, 13, SOFT, Align::Left);
          for (size_t n = 0; n < kinds.size(); n++) {
            std::string k = kinds[n].first; char b[16]; std::snprintf(b, sizeof b, " $%.1fk", courseCost(*p, k) / 1000);
            btn(c, PX + 14 + n * 94, PY + 202, 90, (k == "psych" ? "Psych." : kinds[n].second) + b, [p, k] {
              if (S->money < courseCost(*p, k) && !cheat) { A::sfx("deny"); toast("Not enough money"); return; }
              sendCourse(*p, k); toast(p->name + " is off on a course for " + (k == "skill" ? "8" : "12") + " days");
            }, "rgba(59,179,168,0.9)", 26, 12.5f);
          }
          if (roomOffered("training")) {
            bool hasT = !roomsOf("training").empty(); int fr = hasT ? freeDesks() : 0;
            bodyText(c, hasT ? fr ? "Class in the Training Room (free)" : "The Training Room is full" : "Class: build a Training Room", PX + 14, PY + 240, 13, SOFT, Align::Left);
            if (fr) for (size_t n = 0; n < kinds.size(); n++) {
              std::string k = kinds[n].first;
              btn(c, PX + 14 + n * 94, PY + 250, 90, kinds[n].second, [p, k] {
                if (!sendClass(*p, k)) { A::sfx("deny"); return; }
                toast(p->name + " goes to class"); bool any = false;
                for (auto& q : S->people) if (q->role == "doctor" && q->skill >= 5 && q != p && q->state != "leave") any = true;
                if (!any) ticker("The class needs a consultant (five stars) as a teacher.");
              }, "rgba(120,110,200,0.9)", 26);
            }
          }
        }
      }
      if (p->role == "handyman") {
        std::string f = p->focus.empty() ? "all" : p->focus;
        bodyText(c, "Priority", PX + 14, PY + 203, 14, SOFT, Align::Left);
        btn(c, PX + 100, PY + 190, PW - 114, f == "fix" ? "Repairs first" : f == "litter" ? "Cleaning first" : f == "water" ? "Plants first" : "Everything", [p, f] { p->focus = f == "all" ? "fix" : f == "fix" ? "litter" : f == "litter" ? "water" : "all"; }, "rgba(59,179,168,0.9)", 26);
      }
      if (p->job && p->role != "handyman" && p->state != "course" && p->state != "class") btn(c, PX + 14, PY + h - 38, 130, "Free to move", [p] { unassign(*p); p->state = "idle"; });
      btn(c, PX + PW - 100, PY + h - 38, 86, "Fire", [p] { fire(*p); sel = Sel(); A::sfx("demolish"); }, "rgba(200,80,80,0.9)");
    }
  } else if (sel.r) {
    RP r = sel.r; if (!contains(S->rooms, r)) { sel = Sel(); return; }
    const RoomDef& def = r->def(); OP m = mainObj(*r);
    h = def.machine ? 262 : 196;
    panel(c, PX, PY, PW, h);
    R::icon(c, OBJ.at(def.main).spr, PX + 40, PY + 44, 62);
    bodyText(c, def.name, PX + 80, PY + 24, 19, "#ffffff", Align::Left, PW - 124);
    PP st = r->staff ? personById(r->staff) : nullptr;
    std::string sn = def.staff.empty() ? "" : STAFF.at(def.staff).name; for (auto& ch : sn) ch = (char)std::tolower((unsigned char)ch);
    PP st2 = r->staff2 ? personById(r->staff2) : nullptr; auto last = [](const std::string& n) { size_t q = n.rfind(' '); return q == std::string::npos ? n : n.substr(q + 1); };
    bool classOn = false; for (auto& q : S->people) if (q->state == "class") classOn = true;
    if (def.staffN == 2) { int n = (st ? 1 : 0) + (st2 ? 1 : 0); bool need = !r->queue.empty() || r->patient; bodyText(c, n == 2 ? last(st->name) + " & " + last(st2->name) : need ? std::to_string(n) + " of 2 surgeons!" : "Surgeons come when needed", PX + 80, PY + 48, 15, n == 2 || !need ? GOLD : "#ff9a8a", Align::Left, PW - 94); }
    else if (def.teacher && !st) bodyText(c, classOn ? "No consultant to teach!" : "No students at the moment", PX + 80, PY + 48, 15, classOn ? "#ff9a8a" : GOLD, Align::Left, PW - 94);
    else bodyText(c, !def.staff.empty() ? (st ? st->name + (st->state == "duty" ? "" : " (on the way)") : "No " + sn + (def.psych ? " (psychiatrist)" : "") + "!") : "No staff needed", PX + 80, PY + 48, 15, !def.staff.empty() && !st ? "#ff9a8a" : GOLD, Align::Left, PW - 94);
    std::string beds;
    if (r->type == "ward") { int a = 0, b = 0; for (auto& q : S->people) if (q->room == r->id && q->pose == "lie") a++; for (auto& o : roomObjs(*r)) if (o->type == "bed") b++; beds = std::to_string(a) + " of " + std::to_string(b) + " beds taken · "; }
    bodyText(c, beds + std::to_string(r->queue.size()) + " waiting · " + std::to_string(r->w) + " x " + std::to_string(r->h), PX + 80, PY + 70, 15, SOFT, Align::Left, PW - 94);
    wrap(c, def.info, PX + 14, PY + 100, PW - 28, 17, 13, "#dfe8ee");
    if (def.machine && m) bar(c, PX + 14, PY + 148, PW - 28, 1 - m->wear, m->wear < 0.6 ? "#6ad08a" : "#e85d5d", m->broken ? "BROKEN" : "Condition");
    if (def.machine && m && !r->building) {
      btn(c, PX + 14, PY + 174, 134, m->call ? "Handyman called" : "Call handyman", [r] { if (callHandyman(*r)) toast("The handyman is on the way"); else { A::sfx("deny"); toast("There is no handyman"); } }, m->call ? "rgba(255,255,255,0.18)" : "rgba(59,179,168,0.9)", 28);
      btn(c, PX + 158, PY + 174, 134, "Replace $" + fmt(replaceCost(*r)), [r] { if (S->money < replaceCost(*r) && !cheat) { A::sfx("deny"); toast("Not enough money"); return; } replaceMachine(*r); A::sfx("build"); toast("A brand new machine"); }, "rgba(120,110,200,0.9)", 28);
    }
    if (r->building) {
      bodyText(c, "Under construction", PX + 14, PY + h - 24, 15, "#ffd27a", Align::Left, 120);
      btn(c, PX + PW - 166, PY + h - 38, 152, "Furnish it", [r] {
        std::optional<Need> nx; for (auto& n : needs(*r)) if (n.have < n.want) { nx = n; break; }
        sel = Sel();
        if (nx) { Tool t; t.kind = "obj"; t.type = nx->type; t.room = r->id; setTool(t); } else setTool(std::nullopt);
      });
    } else btn(c, PX + PW - 150, PY + h - 38, 136, "Sell ($" + fmt(r->cost * 0.5) + ")", [r] { sellRoom(r); sel = Sel(); A::sfx("demolish"); R::invalidate(); }, "rgba(200,80,80,0.9)");
  } else if (sel.o) {
    OP o = sel.o; if (!contains(S->objs, o)) { sel = Sel(); return; }
    const ObjDef& d = o->def();
    h = 150;
    panel(c, PX, PY, PW, h);
    R::icon(c, d.spr, PX + 40, PY + 44, 62);
    bodyText(c, d.name, PX + 80, PY + 24, 19, "#ffffff", Align::Left, PW - 124);
    wrap(c, d.info, PX + 80, PY + 50, PW - 94, 17, 13, "#dfe8ee");
    if (o->type == "plant") bar(c, PX + 14, PY + 92, PW - 28, o->water, "#6ab8ff", "Water");
    if (o->type == "reception") { PP st = o->staff ? personById(o->staff) : nullptr; bodyText(c, st ? st->name : "No receptionist!", PX + 14, PY + 98, 15, st ? GOLD : "#ff9a8a", Align::Left, PW - 28); }
    if (canSell(*o)) btn(c, PX + PW - 150, PY + h - 38, 136, "Sell ($" + fmt(d.cost * 0.5) + ")", [o] { sellObj(o); sel = Sel(); A::sfx("demolish"); }, "rgba(200,80,80,0.9)");
  }
  if (sel.any()) btn(c, PX + PW - 34, PY + 8, 26, "✕", [] { sel = Sel(); }, "rgba(255,255,255,0.15)", 24);
}

/* ---------- levels: the highest one the player may start, and starting one ---------- */
static int unlocked() { return std::min((int)LEVELS.size() - 1, (int)Store::getNum("levels", 0)); }
static void unlock(int n) { if (n > unlocked()) Store::set("levels", (double)std::min((int)LEVELS.size() - 1, n)); }
// the sandbox settings are remembered between games
static SandboxOpts sandboxOpts() {
  SandboxOpts o; std::istringstream in(Store::getStr("sandbox", ""));
  int v[13];
  for (int k = 0; k < 13; k++) if (!(in >> v[k])) return o;
  int* f[13] = {&o.size, &o.money, &o.rep, &o.patients, &o.ailments, &o.research, &o.emergency, &o.vip, &o.epidemic, &o.quake, &o.demands, &o.winter, &o.bankrupt};
  const int lim[13] = {(int)SB_SIZES.size(), 5, 4, 4, 2, 2, 4, 4, 4, 4, 2, 2, 2};
  for (int k = 0; k < 13; k++) *f[k] = std::max(0, std::min(lim[k] - 1, v[k]));
  return o;
}
static void saveSandbox(const SandboxOpts& o) {
  std::ostringstream s;
  s << o.size << ' ' << o.money << ' ' << o.rep << ' ' << o.patients << ' ' << o.ailments << ' ' << o.research << ' ' << o.emergency << ' ' << o.vip << ' ' << o.epidemic << ' ' << o.quake << ' ' << o.demands << ' ' << o.winter << ' ' << o.bankrupt;
  Store::set("sandbox", s.str());
}
static void centre() { R::cam.z = 1; R::centerOn(S->cam.i, S->cam.j); }
static void startLevel(int lv, const std::string& diff, const Level* custom = nullptr) {
  newGame(lv, diff, custom); R::invalidate(); R::clearFx(); centre();
  modal = Modal{"intro"}; tool.reset(); cat = "corridor"; sel = Sel(); speed = 1; timePaused = false; tick.clear();
  run = std::make_unique<Run>(); run->cheated = cheat;
}
static void goTitle() { modal.reset(); Main::setState("title"); }

/* ---------- big windows: hire, staff list, hospital ---------- */
static void drawModal(Canvas& c) {
  if (!modal) return;
  modal->t += Main::drawTime;
  c.fillStyle("rgba(10,18,28,0.45)"); c.fillRect(0, 0, W, H);
  auto close = [&](float x, float y) { btn(c, x, y, 30, "✕", [] { modal.reset(); }, "rgba(255,255,255,0.16)", 28); };
  const std::string kind = modal->kind;
  if (kind == "hire") {
    float x = W / 2 - 430, y = 90, w = 860, h = 500;
    panel(c, x, y, w, h);
    txt(c, "HIRE STAFF", W / 2, y + 34, 34, GOLD);
    const char* roles[5] = {"doctor", "nurse", "handyman", "cook", "receptionist"};
    for (int n = 0; n < 5; n++) {
      std::string role = roles[n], lb = role == "handyman" ? "HANDYMEN" : STAFF.at(role).name + "S"; for (auto& ch : lb) ch = (char)std::toupper((unsigned char)ch);
      btn(c, x + 34 + n * 160, y + 64, 152, lb, [role] { hireRole = role; }, hireRole == role ? "rgba(59,179,168,0.95)" : "rgba(255,255,255,0.14)", 32);
    }
    auto& list = S->cands[hireRole];
    for (size_t n = 0; n < list.size(); n++) {
      Cand cd = list[n]; float cx = x + 40 + n * 266, cy = y + 120;
      c.fillStyle("rgba(255,255,255,0.08)"); rr(c, cx, cy, 250, 300, 12); c.fill();
      R::icon(c, cd.spr + "_fi", cx + 125, cy + 62, 104);
      bodyText(c, cd.name, cx + 125, cy + 150, 18, "#ffffff", Align::Center, 230);
      if (cd.role == "doctor") { Person tmp; tmp.role = cd.role; tmp.skill = cd.skill; bodyText(c, rank(tmp), cx + 125, cy + 128, 14, PINK); }
      bodyText(c, stars(cd.skill), cx + 125, cy + 176, 20, GOLD);
      if (cd.psych || cd.surgeon) bodyText(c, cd.psych && cd.surgeon ? "Psychiatrist · Surgeon" : cd.psych ? "Psychiatrist" : "Surgeon", cx + 125, cy + 200, 15, PINK);
      bodyText(c, "$" + fmt(cd.wage) + " a month", cx + 125, cy + 226, 16, SOFT);
      btn(c, cx + 45, cy + 252, 160, "Hire", [cd] { hire(cd); A::sfx("hire"); toast(cd.name + " joins the team"); }, "rgba(59,179,168,0.95)", 34);
    }
    if (list.empty()) bodyText(c, "No more applicants at the moment – new ones come every ten days.", W / 2, y + 260, 18, SOFT);
    bodyText(c, "New applicants arrive every ten days. Wages are paid daily.", W / 2, y + h - 26, 15, SOFT);
    close(x + w - 44, y + 12);
  } else if (kind == "staff") {
    float x = W / 2 - 420, y = 80, w = 840, h = 540;
    panel(c, x, y, w, h);
    txt(c, "YOUR STAFF", W / 2, y + 32, 32, GOLD);
    std::vector<PP> st; for (auto& p : S->people) if (p->kind == "staff" && !p->fired) st.push_back(p);
    if (st.empty()) bodyText(c, "Nobody works here yet. Hire staff with HIRE STAFF.", W / 2, y + 120, 18, SOFT);
    int sp = std::max(1, ((int)st.size() + 13) / 14), pg = std::min(modal->page, sp - 1);
    if (sp > 1) { btn(c, x + 30, y + 14, 34, "‹", [pg, sp] { modal->page = (pg - 1 + sp) % sp; }, "rgba(255,255,255,0.16)", 28); bodyText(c, std::to_string(pg + 1) + " / " + std::to_string(sp), x + 92, y + 28, 15, SOFT); btn(c, x + 120, y + 14, 34, "›", [pg, sp] { modal->page = (pg + 1) % sp; }, "rgba(255,255,255,0.16)", 28); }
    for (size_t n = 0; n < 14 && pg * 14 + n < st.size(); n++) {
      PP p = st[pg * 14 + n]; float yy = y + 70 + n * 30;
      if (n % 2 == 0) { c.fillStyle("rgba(255,255,255,0.05)"); c.fillRect(x + 16, yy - 13, w - 32, 28); }
      bodyText(c, p->name, x + 30, yy, 15, "#ffffff", Align::Left, 190);
      bodyText(c, rank(*p) + (p->psych ? " · psy" : "") + (p->surgeon ? " · surg" : ""), x + 230, yy, 15, PINK, Align::Left, 150);
      bodyText(c, stars(p->skill), x + 390, yy, 15, GOLD, Align::Left);
      std::string where = p->state == "course" ? "Course" : p->state == "class" ? "In class" : p->state == "rest" ? "Break" : p->job ? (p->role == "receptionist" ? "Reception" : roomById(p->job) ? roomById(p->job)->def().shortName : "") : p->role == "handyman" ? (p->task ? "Working" : "Idle") : "Free";
      bodyText(c, where, x + 500, yy, 15, SOFT, Align::Left, 132);
      bodyText(c, std::to_string((int)std::lround((1 - p->fatigue) * 100)) + "%", x + 612, yy, 15, p->fatigue > 0.7 ? "#ff9a8a" : "#8fd8a8", Align::Left);
      bodyText(c, p->morale < 0.4 ? "☹" : p->morale > 0.7 ? "☺" : "–", x + 668, yy, 17, p->morale < 0.4 ? "#ff9a8a" : "#8fd8a8", Align::Left);
      bodyText(c, "$" + fmt(p->wage), x + 700, yy, 15, SOFT, Align::Left);
      btn(c, x + w - 80, yy - 12, 56, "Find", [p] { sel = Sel(); sel.p = p; R::centerOn(p->x, p->y); modal.reset(); }, "rgba(255,255,255,0.16)", 24);
    }
    close(x + w - 44, y + 12);
  } else if (kind == "hospital") {
    float x = W / 2 - 430, y = 62, w = 860, h = 580; const Level& L = level();
    panel(c, x, y, w, h);
    txt(c, "BEDSIDE MANOR", W / 2, y + 30, 30, GOLD);
    bodyText(c, L.name + " · " + diffSet().name + " · " + (L.months ? std::to_string(S->history.size()) + " of " + std::to_string(L.months) + " months" : "month " + std::to_string(S->history.size() + 1)), W / 2, y + 58, 16, SOFT);
    const char* TABS[5][2] = {{"overview", "OVERVIEW"}, {"money", "BANK & PRICES"}, {"policy", "POLICY"}, {"casebook", "CASEBOOK"}, {"research", "RESEARCH"}};
    for (int n = 0; n < 5; n++) { std::string k = TABS[n][0]; btn(c, x + 34 + n * 160, y + 76, 152, TABS[n][1], [k] { modal->tab = k; }, modal->tab == k ? "rgba(59,179,168,0.95)" : "rgba(255,255,255,0.14)", 30); }
    float ty = y + 126;
    if (modal->tab == "overview") {
      bodyText(c, "GOALS", x + 40, ty, 18, GOLD, Align::Left);
      auto gs = goals();
      for (size_t n = 0; n < gs.size(); n++) {
        float yy = ty + 28 + n * 26; bool ok = gs[n].have >= gs[n].want, m = gs[n].label == "Bank balance";
        bodyText(c, (ok ? "✔ " : "• ") + gs[n].label, x + 40, yy, 16, ok ? "#8fd8a8" : "#ffffff", Align::Left);
        bodyText(c, (m ? "$" : "") + fmt(gs[n].have) + " / " + (m ? "$" : "") + fmt(gs[n].want), x + 380, yy, 16, SOFT, Align::Right);
      }
      if (L.sandbox) wrap(c, std::string("Sandbox: no goals and no time limit. ") + (L.bankrupt ? "Bankruptcy still closes the hospital." : "The bank never closes the hospital."), x + 40, ty + 30, 360, 22, 16, SOFT);
      else bodyText(c, "Lost if more than " + std::to_string((int)L.maxCollapse) + " patients collapse (" + std::to_string(S->stats.collapsed) + " so far)", x + 40, ty + 112, 14, S->stats.collapsed > L.maxCollapse * 0.7 ? "#ff9a8a" : SOFT, Align::Left, 360);
      auto& st = S->stats;
      bodyText(c, "PATIENTS", x + 40, ty + 150, 18, GOLD, Align::Left);
      std::pair<const char*, int> pr[5] = {{"Arrived", st.arrived}, {"Cured", st.cured}, {"Treatment failed", st.failed}, {"Gave up and left", st.left}, {"Collapsed", st.collapsed}};
      for (int n = 0; n < 5; n++) { bodyText(c, pr[n].first, x + 40, ty + 178 + n * 25.f, 16, "#ffffff", Align::Left); bodyText(c, fmt(pr[n].second), x + 380, ty + 178 + n * 25.f, 16, SOFT, Align::Right); }
      bodyText(c, "MONEY THIS MONTH", x + 470, ty, 18, GOLD, Align::Left);
      auto& mi = S->month.in; auto& mo = S->month.out;
      std::pair<const char*, double> rows[9] = {{"Treatments", get(mi, "treatment")}, {"Food & drinks", get(mi, "drinks") + get(mi, "food")}, {"Bonuses", get(mi, "bonus")}, {"Building", -get(mo, "build")}, {"Wages", -get(mo, "wages")}, {"Upkeep", -get(mo, "upkeep")},
                                                {"Heating", -get(mo, "heating")}, {"Courses", -get(mo, "training")}, {"Interest & fines", -(get(mo, "interest") + get(mo, "fines"))}};
      double net = 0;
      for (int n = 0; n < 9; n++) {
        double v = rows[n].second; net += v;
        bodyText(c, rows[n].first, x + 470, ty + 28 + n * 24.f, 15, "#ffffff", Align::Left);
        bodyText(c, std::string(v < 0 ? "-" : "+") + "$" + fmt(std::fabs(v)), x + 820, ty + 28 + n * 24.f, 15, v < 0 ? "#ff9a8a" : "#8fd8a8", Align::Right);
      }
      bodyText(c, "Balance", x + 470, ty + 28 + 9 * 24, 16, GOLD, Align::Left); bodyText(c, std::string(net < 0 ? "-" : "+") + "$" + fmt(std::fabs(net)), x + 820, ty + 28 + 9 * 24, 16, net < 0 ? "#ff9a8a" : "#8fd8a8", Align::Right);
      if (!S->history.empty()) { auto& hm = S->history.back(); double nt = sum(hm.b.in) - sum(hm.b.out); bodyText(c, "Last month: " + std::to_string(hm.b.cured) + " cured, " + (nt >= 0 ? "+" : "-") + "$" + fmt(std::fabs(nt)), x + 470, ty + 296, 15, SOFT, Align::Left); }
      auto kd = knownDiseases(); std::vector<std::string> miss; auto add = [&](const std::string& q) { if (roomsOf(q).empty() && !contains(miss, ROOMS.at(q).name)) miss.push_back(ROOMS.at(q).name); };
      for (auto& k : kd) { if (DIS.at(k).op) add("ward"); add(DIS.at(k).cure); }
      std::string ms; for (auto& m : miss) ms += (ms.empty() ? "" : ", ") + m;
      bodyText(c, "AILMENTS SO FAR: " + std::to_string(kd.size()) + " of " + std::to_string(L.diseases.size()), x + 40, ty + 344, 18, GOLD, Align::Left);
      wrap(c, !ms.empty() ? "Still without a cure here – build: " + ms + "." : "Every ailment that has turned up so far can be cured here. The CASEBOOK has the details.", x + 40, ty + 370, w - 80, 20, 15, !ms.empty() ? "#ffb0a4" : "#8fd8a8");
    } else if (modal->tab == "money") {
      bodyText(c, "THE BANK", x + 40, ty, 18, GOLD, Align::Left);
      wrap(c, "The bank lends up to $" + fmt(L.loanMax) + " at 1.2 % interest a month. Interest is paid every day.", x + 40, ty + 30, 360, 20, 15, "#ffffff");
      bodyText(c, "Loan: $" + fmt(S->loan) + " of $" + fmt(L.loanMax), x + 40, ty + 100, 18, S->loan ? "#ffd27a" : SOFT, Align::Left);
      btn(c, x + 40, ty + 124, 170, "Borrow $5,000", [] { double v = borrow(5000); if (v) { A::sfx("coin"); toast("Borrowed $" + fmt(v)); } else { A::sfx("deny"); toast("The bank says no more"); } }, "rgba(59,179,168,0.9)", 34);
      btn(c, x + 220, ty + 124, 170, "Repay $5,000", [] { double v = repay(5000); if (v) { A::sfx("tool"); toast("Repaid $" + fmt(v)); } else { A::sfx("deny"); toast("Nothing to repay"); } }, "rgba(255,255,255,0.16)", 34);
      bodyText(c, "PRICES", x + 470, ty, 18, GOLD, Align::Left);
      wrap(c, "What patients pay for every visit and treatment. Higher prices bring in more money but fewer patients, and cured patients praise the hospital less.", x + 470, ty + 30, 350, 20, 15, "#ffffff");
      bodyText(c, std::to_string((int)std::lround(S->charge * 100)) + " % of the usual price", x + 645, ty + 130, 22, S->charge > 1.25 ? "#ff9a8a" : S->charge < 0.85 ? "#8fd8a8" : GOLD);
      btn(c, x + 470, ty + 116, 50, "–", [] { S->charge = std::max(0.5, std::round((S->charge - 0.1) * 10) / 10); }, "rgba(255,255,255,0.16)", 30);
      btn(c, x + 770, ty + 116, 50, "+", [] { S->charge = std::min(2.0, std::round((S->charge + 0.1) * 10) / 10); }, "rgba(255,255,255,0.16)", 30);
      bodyText(c, "SOME PRICES AT THIS LEVEL", x + 470, ty + 190, 16, GOLD, Align::Left);
      auto kd = knownDiseases();
      for (size_t n = 0; n < kd.size() && n < 10; n++) { bodyText(c, DIS.at(kd[n]).name, x + 470, ty + 218 + n * 21.f, 14, "#ffffff", Align::Left, 220); bodyText(c, "$" + fmt(cureFee(kd[n])), x + 820, ty + 218 + n * 21.f, 14, GOLD, Align::Right); }
      bodyText(c, "GP $" + fmt(fee(80)) + " · Examination $" + fmt(fee(120)) + " · Heart $" + fmt(fee(160)) + " · Bones $" + fmt(fee(220)) + " · Brain $" + fmt(fee(300)), x + 40, ty + 200, 14, SOFT, Align::Left, 390);
      bodyText(c, "Prices for single ailments are set in the CASEBOOK.", x + 40, ty + 226, 14, SOFT, Align::Left, 390);
    } else if (modal->tab == "casebook") {
      auto kn = knownDiseases(); const int RP_ = 12; int n0 = std::max(1, ((int)kn.size() + RP_ - 1) / RP_), pg = std::min(modal->page, n0 - 1);
      const float X[6] = {40, 280, 452, 506, 560, 640}; const char* HD[5] = {"Ailment", "Treatment", "Cured", "Lost", "Price"};
      for (int n = 0; n < 5; n++) bodyText(c, HD[n], x + X[n], ty, 14, GOLD, Align::Left);
      const Disease* tip = nullptr;
      for (int n = 0; n < RP_ && pg * RP_ + n < (int)kn.size(); n++) {
        std::string k = kn[pg * RP_ + n]; float yy = ty + 26 + n * 27; const Disease& dd = DIS.at(k); auto bk = S->book.count(k) ? S->book[k] : std::array<int, 2>{0, 0}; double pr = price(k);
        bool hasR = !roomsOf(dd.cure).empty() && (!dd.op || !roomsOf("ward").empty());
        if (n % 2 == 0) { c.fillStyle("rgba(255,255,255,0.05)"); c.fillRect(x + 28, yy - 13, w - 56, 26); }
        if (inRect(x + 28, yy - 13, w - 56, 26)) tip = &dd;
        bodyText(c, dd.name, x + X[0], yy, 15, "#ffffff", Align::Left, 232); bodyText(c, (dd.op ? "Ward + " : "") + ROOMS.at(dd.cure).shortName, x + X[1], yy, 14, hasR ? SOFT : "#ff9a8a", Align::Left, 165);
        bodyText(c, std::to_string(bk[0]), x + X[2] + 34, yy, 15, "#8fd8a8", Align::Right); bodyText(c, std::to_string(bk[1]), x + X[3] + 28, yy, 15, bk[1] ? "#ff9a8a" : SOFT, Align::Right); bodyText(c, "$" + fmt(cureFee(k)), x + X[4], yy, 15, GOLD, Align::Left);
        btn(c, x + X[5], yy - 11, 30, "–", [k, pr] { S->prices[k] = std::max(0.5, std::round((pr - 0.1) * 10) / 10); }, "rgba(255,255,255,0.16)", 22);
        bodyText(c, std::to_string((int)std::lround(pr * 100)) + " %", x + X[5] + 64, yy, 14, pr > 1.25 ? "#ff9a8a" : pr < 0.85 ? "#8fd8a8" : "#ffffff");
        btn(c, x + X[5] + 98, yy - 11, 30, "+", [k, pr] { S->prices[k] = std::min(2.0, std::round((pr + 0.1) * 10) / 10); }, "rgba(255,255,255,0.16)", 22);
      }
      if (n0 > 1) { btn(c, x + w - 82, ty + 8, 30, "‹", [pg, n0] { modal->page = (pg - 1 + n0) % n0; }, "rgba(255,255,255,0.16)", 26); btn(c, x + w - 48, ty + 8, 30, "›", [pg, n0] { modal->page = (pg + 1) % n0; }, "rgba(59,179,168,0.9)", 26); bodyText(c, std::to_string(pg + 1) + " / " + std::to_string(n0), x + w - 50, ty + 46, 13, SOFT); }
      wrap(c, tip ? tip->text : "Point at an ailment to read about it. Patients grumble about high prices, and some refuse to pay a bill far above the usual.", x + 40, ty + 372, w - 80, 20, 15, tip ? "#ffffff" : SOFT);
    } else if (modal->tab == "policy") {
      bodyText(c, "GUESSING THE CURE", x + 40, ty, 18, GOLD, Align::Left);
      wrap(c, "When there is nothing left to examine, the doctors guess the cure if they are at least this sure. Below that the patient is sent home.", x + 40, ty + 30, 380, 20, 15, "#ffffff");
      bodyText(c, std::to_string((int)std::lround(S->policy.guess * 100)) + " % sure", x + 230, ty + 130, 22, GOLD);
      btn(c, x + 40, ty + 116, 50, "–", [] { S->policy.guess = std::max(0.3, std::round((S->policy.guess - 0.05) * 100) / 100); }, "rgba(255,255,255,0.16)", 30);
      btn(c, x + 370, ty + 116, 50, "+", [] { S->policy.guess = std::min(0.95, std::round((S->policy.guess + 0.05) * 100) / 100); }, "rgba(255,255,255,0.16)", 30);
      bodyText(c, "BREAKS", x + 470, ty, 18, GOLD, Align::Left);
      wrap(c, "Staff go to the staff room when their energy falls below this. Earlier breaks keep them fresh and happy, later ones keep the rooms open.", x + 470, ty + 30, 350, 20, 15, "#ffffff");
      bodyText(c, "below " + std::to_string((int)std::lround(S->policy.rest * 100)) + " % energy", x + 645, ty + 130, 22, GOLD);
      btn(c, x + 470, ty + 116, 50, "–", [] { S->policy.rest = std::max(0.1, std::round((S->policy.rest - 0.05) * 100) / 100); }, "rgba(255,255,255,0.16)", 30);
      btn(c, x + 770, ty + 116, 50, "+", [] { S->policy.rest = std::min(0.6, std::round((S->policy.rest + 0.05) * 100) / 100); }, "rgba(255,255,255,0.16)", 30);
      wrap(c, "Tip: patients in a queue can be moved to the front with \"Treat first\" in their window – handy in an emergency or an epidemic.", x + 40, ty + 220, w - 80, 22, 16, SOFT);
    } else if (modal->tab == "research") {
      auto g = researchGoal(); auto& rs = S->research;
      bodyText(c, "RESEARCH LAB", x + 40, ty, 18, GOLD, Align::Left);
      if (!roomOffered("research")) wrap(c, "There is no research at this hospital – everything it needs is already known.", x + 40, ty + 34, w - 80, 22, 17, "#ffffff");
      else {
        bool hasLab = !roomsOf("research").empty();
        wrap(c, hasLab ? "A doctor in the Research Lab works through the list below. Skilled doctors and a bookshelf in the lab speed things up." : "Build a Research Lab and send a doctor there. Rooms that are not invented yet are worked out first, then the treatments get better.", x + 40, ty + 34, w - 80, 22, 16, "#ffffff");
        bodyText(c, g ? (g->kind == "room" ? "Now: inventing the " + ROOMS.at(g->type).name : g->kind == "cure" ? "Now: better treatments (+4 %)" : "Now: quicker diagnosis (+4 %)") : "Everything has been researched.", x + 40, ty + 96, 18, GOLD, Align::Left);
        if (g) bar(c, x + 40, ty + 116, 400, std::min(1.0, rs.pts / g->need), "#6ab8ff", std::to_string((int)std::floor(rs.pts)) + " / " + fmt(g->need));
        bodyText(c, "INVENTED", x + 40, ty + 170, 16, GOLD, Align::Left);
        for (size_t n = 0; n < L.locked.size(); n++) { const std::string& t = L.locked[n]; bool dn = rs.done.count(t) > 0; bodyText(c, (dn ? "✔ " : "• ") + ROOMS.at(t).name, x + 40 + (n % 2) * 220, ty + 198 + (n / 2) * 24.f, 15, dn ? "#8fd8a8" : "#ffffff", Align::Left); }
        bodyText(c, "Treatments: +" + std::to_string((int)std::lround(rs.cure * 100)) + " % · Diagnosis: +" + std::to_string((int)std::lround(rs.diag * 100)) + " %", x + 470, ty + 198, 16, SOFT, Align::Left);
      }
    }
    close(x + w - 44, y + 12);
  } else if (kind == "menu") {
    float x = W / 2 - 180, y = 200, w = 360, h = 300;
    panel(c, x, y, w, h);
    txt(c, "PAUSED", W / 2, y + 36, 34, GOLD);
    btn(c, x + 40, y + 76, w - 80, "Continue", [] { modal.reset(); }, "rgba(59,179,168,0.9)", 38);
    btn(c, x + 40, y + 124, w - 80, "Save the game", [] { saveGame(false); modal.reset(); }, "rgba(59,179,168,0.9)", 38);
    btn(c, x + 40, y + 172, w - 80, "Options", [] { modal.reset(); Arg a; a.back = "play"; Main::setState("options", a); }, "rgba(59,179,168,0.9)", 38);
    btn(c, x + 40, y + 220, w - 80, "Save and quit", [] { saveGame(true); goTitle(); }, "rgba(200,80,80,0.9)", 38);
  } else if (kind == "won" || kind == "lost") {
    float x = W / 2 - 360, y = 140, w = 720, h = 420; bool won = kind == "won"; const Level& L = level();
    const Level* next = !S->custom && S->level + 1 < (int)LEVELS.size() ? &LEVELS[S->level + 1] : nullptr;
    panel(c, x, y, w, h);
    txt(c, won ? "LEVEL COMPLETE!" : "THE HOSPITAL IS CLOSED", W / 2, y + 50, 42, won ? GOLD : "#ff9a8a");
    wrap(c, won ? "The people of " + L.name + " are healthier than they have been for years. The board of trustees is delighted." + (next ? " They have bought a bigger place in " + next->name + "." : " You have run every hospital in the county – a legend!") : S->lostWhy, x + 40, y + 104, w - 80, 26, 20, "#ffffff");
    std::pair<const char*, std::string> rows[4] = {{"Patients cured", std::to_string(S->stats.cured)}, {"Reputation", std::to_string((int)std::lround(S->rep))}, {"Bank balance", "$" + fmt(S->money)}, {"Score", fmt((double)score())}};
    for (int n = 0; n < 4; n++) { bodyText(c, rows[n].first, x + 140, y + 200 + n * 32.f, 19, SOFT, Align::Left); bodyText(c, rows[n].second, x + w - 140, y + 200 + n * 32.f, 19, "#ffffff", Align::Right); }
    if (won) {
      btn(c, x + 30, y + h - 64, 210, "Keep playing", [] { modal.reset(); S->won = false; S->endless = true; }, "rgba(255,255,255,0.18)", 40);
      if (next) btn(c, x + 255, y + h - 64, 210, "On to " + next->name, [] { startLevel(S->level + 1, S->diff); }, "rgba(59,179,168,0.9)", 40);
      btn(c, x + w - 240, y + h - 64, 210, "Highscore", [] { modal.reset(); dropSave(); if (run) UI::finishRun(); else Main::setState("title"); }, "rgba(255,255,255,0.18)", 40);
    } else {
      btn(c, x + 60, y + h - 64, 260, "Try again", [] { std::optional<Level> cu = S->custom; startLevel(S->level, S->diff, cu ? &*cu : nullptr); }, "rgba(59,179,168,0.9)", 40);
      btn(c, x + w - 320, y + h - 64, 260, "Back to the title", [] { modal.reset(); dropSave(); Main::setState("title"); }, "rgba(255,255,255,0.18)", 40);
    }
  } else if (kind == "intro") {
    const Level& L = level(); float x = W / 2 - 400, y = 100, w = 800, h = 500;
    panel(c, x, y, w, h);
    std::string nm = L.name; for (auto& ch : nm) ch = (char)std::toupper((unsigned char)ch);
    txt(c, nm, W / 2, y + 44, 40, GOLD);
    wrap(c, L.intro, x + 40, y + 92, w - 80, 25, 18, "#ffffff");
    bodyText(c, L.sandbox ? "SANDBOX – no goals, no time limit" : "GOALS – within " + std::to_string(L.months) + " months:", x + 40, y + 258, 19, GOLD, Align::Left);
    auto gs = goals();
    for (size_t n = 0; n < gs.size(); n++) bodyText(c, "• " + gs[n].label + ": " + (gs[n].label == "Bank balance" ? "$" : "") + fmt(gs[n].want), x + 60, y + 288 + n * 27.f, 17, "#ffffff", Align::Left);
    bodyText(c, "Starting money: $" + fmt(S->money) + " · " + diffSet().name, x + 40, y + 380, 16, SOFT, Align::Left);
    const Events& ev = L.events; std::vector<std::string> on;
    if (ev.emergency) on.push_back("emergencies");
    if (ev.vip) on.push_back("visitors");
    if (ev.epidemic) on.push_back("epidemics");
    if (ev.quake) on.push_back("earthquakes");
    if (ev.demands) on.push_back("pay demands");
    if (!L.locked.empty()) on.push_back("research");
    std::string ons; for (auto& s : on) ons += (ons.empty() ? "" : ", ") + s;
    bodyText(c, L.sandbox ? "Switched on: " + (ons.empty() ? std::string("nothing – a quiet life") : ons) + "." : "Expect: " + ons + ". The hospital closes if more than " + std::to_string((int)L.maxCollapse) + " patients collapse.", x + 40, y + 406, 15, SOFT, Align::Left, w - 80);
    btn(c, W / 2 - 130, y + h - 62, 260, "Open the doors", [] { modal.reset(); say("welcome"); }, "rgba(59,179,168,0.9)", 44);
  } else if (kind == "fax") {
    if (S->fax.empty()) { modal.reset(); return; }
    const Fax& f = S->fax.front();
    float x = W / 2 - 330, y = 170, w = 660, h = 330;
    panel(c, x, y, w, h);
    c.fillStyle("rgba(255,255,255,0.06)"); c.fillRect(x + 24, y + 70, w - 48, 170);
    txt(c, f.title, W / 2, y + 40, 32, f.kind == "info" ? GOLD : "#ff9a8a");
    bool lng = f.text.size() > 330; wrap(c, f.text, x + 44, y + (lng ? 92 : 98), w - 88, lng ? 20 : 25, lng ? 14.5f : 18.f, "#ffffff");
    if (!f.no.empty()) {
      btn(c, x + 50, y + h - 66, 260, f.yes, [] { answerFax(true); modal.reset(); }, "rgba(59,179,168,0.9)", 42);
      btn(c, x + w - 310, y + h - 66, 260, f.no, [] { answerFax(false); modal.reset(); }, "rgba(255,255,255,0.18)", 42);
    } else btn(c, W / 2 - 130, y + h - 66, 260, f.yes.empty() ? "OK" : f.yes, [] { answerFax(true); modal.reset(); }, "rgba(59,179,168,0.9)", 42);
  } else if (kind == "newgame") {
    float x = W / 2 - 470, y = 70, w = 940, h = 560; int top = unlocked();
    panel(c, x, y, w, h);
    txt(c, "CHOOSE A HOSPITAL", W / 2, y + 40, 36, GOLD);
    for (int n = 0; n < (int)LEVELS.size(); n++) {
      const float cw = 214, ch = 158;
      const Level& L = LEVELS[n]; float cx = x + 24 + (n % 4) * (cw + 12), cy = y + 72 + (n / 4) * (ch + 10); bool open = n <= top, on = modal->level == n;
      c.fillStyle(on ? "rgba(59,179,168,0.35)" : "rgba(255,255,255,0.07)"); rr(c, cx, cy, cw, ch, 12); c.fill();
      if (on) { c.strokeStyle(TEAL); c.lineWidth(3); c.stroke(); }
      c.globalAlpha(open ? 1 : 0.45);
      bodyText(c, std::to_string(n + 1) + ". " + L.name, cx + cw / 2, cy + 22, 18, open ? GOLD : SOFT, Align::Center, cw - 16);
      int size = L.map.b[2] * L.map.b[3];
      std::string evs = L.events.epidemic && L.events.quake ? "epidemics & earthquakes" : L.events.epidemic ? "epidemics" : L.events.quake ? "earthquakes" : "a gentle start";
      std::string lines[5] = {"Cure " + fmt(L.goalCured) + " · reputation " + fmt(L.goalRep), "$" + fmt(L.goalMoney) + " in " + std::to_string(L.months) + " months", std::to_string(L.rooms.size()) + " kinds of rooms, " + (L.locked.empty() ? "none" : std::to_string(L.locked.size())) + " to research",
                              std::to_string(L.diseases.size()) + " ailments · " + (size < 500 ? "small" : size < 1000 ? "medium" : size < 1600 ? "large" : size < 2000 ? "huge" : "enormous") + " building", evs};
      for (int k = 0; k < 5; k++) bodyText(c, lines[k], cx + cw / 2, cy + 47 + k * 19.f, 13, "#ffffff", Align::Center, cw - 14);
      c.globalAlpha(1);
      if (!open) bodyText(c, "Finish the hospital before", cx + cw / 2, cy + 144, 12.5f, "#ff9a8a");
      buttons.push_back({cx, cy, cw, ch, [n, open] { if (open) modal->level = n; else A::sfx("deny"); }});
    }
    {
      // the eighth card: the sandbox
      const float cw = 214, ch = 158, cx = x + 24 + 3 * (cw + 12), cy = y + 72 + ch + 10;
      c.fillStyle(inRect(cx, cy, cw, ch) ? "rgba(242,193,78,0.45)" : "rgba(242,193,78,0.25)"); rr(c, cx, cy, cw, ch, 12); c.fill();
      bodyText(c, "Sandbox", cx + cw / 2, cy + 22, 18, GOLD); const char* t[4] = {"Your own rules: no goals,", "no time limit, every room", "and every ailment,", "buildings up to colossal"};
      for (int k = 0; k < 4; k++) bodyText(c, t[k], cx + cw / 2, cy + 52 + k * 20.f, 13.5f, "#ffffff");
      buttons.push_back({cx, cy, cw, ch, [] { Modal m{"sandbox"}; m.o = sandboxOpts(); m.diff = modal->diff; modal = m; }});
    }
    bodyText(c, "DIFFICULTY", W / 2, y + 428, 16, GOLD);
    const char* df[3] = {"easy", "normal", "hard"};
    for (int n = 0; n < 3; n++) { std::string k = df[n]; btn(c, W / 2 - 300 + n * 205, y + 444, 190, DIFF.at(k).name, [k] { modal->diff = k; }, modal->diff == k ? "rgba(59,179,168,0.95)" : "rgba(255,255,255,0.14)", 34); }
    btn(c, x + 40, y + h - 64, 200, "Back", [] { goTitle(); }, "rgba(255,255,255,0.18)", 42);
    btn(c, x + w - 300, y + h - 64, 260, "Start", [] { startLevel(modal->level, modal->diff); }, "rgba(59,179,168,0.9)", 42);
  } else if (kind == "sandbox") {
    float x = W / 2 - 480, y = 40, w = 960, h = 640; SandboxOpts& o = modal->o;
    panel(c, x, y, w, h);
    txt(c, "SANDBOX", W / 2, y + 38, 36, GOLD);
    bodyText(c, "Your own hospital: no goals, no time limit – set it up the way you like.", W / 2, y + 72, 16, SOFT);
    std::vector<std::string> LV4 = {"Off", "Rare", "Normal", "Often"}, OFFON = {"Off", "On"};
    std::vector<std::string> money_; for (double v : SB_MONEY) money_.push_back("$" + (v >= 1e6 ? fmt(v / 1e6) + "M" : fmt(v / 1000) + "k"));
    std::vector<std::string> reps; for (double v : SB_REP) reps.push_back(fmt(v));
    struct Row { const char* label; int* v; std::vector<std::string> opts; };
    std::vector<Row> rows = {
      {"Hospital size", &o.size, SB_SIZES},
      {"Starting money", &o.money, money_}, {"Reputation", &o.rep, reps}, {"Patients", &o.patients, {"Few", "Normal", "Many", "Crowds"}},
      {"Ailments", &o.ailments, {"One by one", "All at once"}}, {"Research needed", &o.research, {"No", "Yes"}},
      {"Emergencies", &o.emergency, LV4}, {"Visitors", &o.vip, LV4}, {"Epidemics", &o.epidemic, LV4}, {"Earthquakes", &o.quake, LV4},
      {"Pay demands", &o.demands, OFFON}, {"Winter", &o.winter, OFFON}, {"Bankruptcy", &o.bankrupt, {"Never", "Can happen"}},
    };
    for (size_t n = 0; n < rows.size(); n++) {
      float yy = y + 96 + n * 33;
      bodyText(c, rows[n].label, x + 40, yy + 15, 17, "#ffffff", Align::Left, 200);
      float bw = std::min(150.f, (w - 300) / rows[n].opts.size() - 8);
      int* v = rows[n].v;
      for (size_t i = 0; i < rows[n].opts.size(); i++) btn(c, x + 250 + i * (bw + 8), yy, bw, rows[n].opts[i], [v, i] { *v = (int)i; }, *v == (int)i ? "rgba(59,179,168,0.95)" : "rgba(255,255,255,0.12)", 28);
    }
    float yd = y + 96 + rows.size() * 33 + 8;
    bodyText(c, "Difficulty", x + 40, yd + 15, 17, "#ffffff", Align::Left);
    const char* df[3] = {"easy", "normal", "hard"};
    for (int i = 0; i < 3; i++) { std::string k = df[i]; btn(c, x + 250 + i * 158, yd, 150, DIFF.at(k).name, [k] { modal->diff = k; }, modal->diff == k ? "rgba(59,179,168,0.95)" : "rgba(255,255,255,0.12)", 30); }
    btn(c, x + 40, y + h - 60, 200, "Back", [] { Modal m{"newgame"}; m.level = unlocked(); m.diff = modal->diff; modal = m; }, "rgba(255,255,255,0.18)", 42);
    btn(c, W / 2 - 110, y + h - 60, 220, "Defaults", [] { modal->o = SandboxOpts(); }, "rgba(255,255,255,0.18)", 42);
    btn(c, x + w - 300, y + h - 60, 260, "Open the sandbox", [] { SandboxOpts so = modal->o; std::string d = modal->diff; saveSandbox(so); Level L = sandboxLevel(so); startLevel(-1, d, &L); }, "rgba(59,179,168,0.9)", 42);
  }
}

/* ---------- the world: hover, ghosts, room drafts ---------- */
static Rect rectFrom(int ai, int aj, int bi, int bj) { return {std::min(ai, bi), std::min(aj, bj), std::abs(ai - bi) + 1, std::abs(aj - bj) + 1}; }
// the perimeter edge of the draft room nearest to the mouse
static std::optional<Door> doorEdge(const Rect& rc, double ti, double tj) {
  std::optional<Door> best; double bd = 1e9;
  auto consider = [&](char side, int i, int j, double mx, double my) { double d = std::hypot(mx - ti, my - tj); if (d < bd) { bd = d; best = Door{side, i, j}; } };
  for (int i = rc.i0; i < rc.i0 + rc.w; i++) { consider('n', i, rc.j0, i + 0.5, rc.j0); consider('s', i, rc.j0 + rc.h - 1, i + 0.5, rc.j0 + rc.h); }
  for (int j = rc.j0; j < rc.j0 + rc.h; j++) { consider('w', rc.i0, j, rc.i0, j + 0.5); consider('e', rc.i0 + rc.w - 1, j, rc.i0 + rc.w, j + 0.5); }
  return bd < 2.5 ? best : std::nullopt;
}
static void edgeLine(Canvas& c, char side, int i, int j, const char* col, double lw) {
  double p[2][2];
  if (side == 'n') { p[0][0] = i; p[0][1] = j; p[1][0] = i + 1; p[1][1] = j; }
  else if (side == 's') { p[0][0] = i; p[0][1] = j + 1; p[1][0] = i + 1; p[1][1] = j + 1; }
  else if (side == 'w') { p[0][0] = i; p[0][1] = j; p[1][0] = i; p[1][1] = j + 1; }
  else { p[0][0] = i + 1; p[0][1] = j; p[1][0] = i + 1; p[1][1] = j + 1; }
  auto a = R::toScreen(p[0][0], p[0][1]), b = R::toScreen(p[1][0], p[1][1]);
  c.strokeStyle(col); c.lineWidth(lw); c.lineCap(BL_STROKE_CAP_ROUND); c.beginPath(); c.moveTo(a[0], a[1]); c.lineTo(b[0], b[1]); c.stroke(); c.lineCap(BL_STROKE_CAP_BUTT);
}
static bool overUI(float mx, float my);
static RP objOptRoom() { return tool && tool->room ? roomById(tool->room) : nullptr; }
static Obj ghostObj() {
  const ObjDef& d = OBJ.at(tool->type); int fw = tool->turn ? d.fh : d.fw, fh = tool->turn ? d.fw : d.fh;
  Obj o; o.type = tool->type; o.i = hoverTile->i - (fw - 1) / 2; o.j = hoverTile->j - (fh - 1) / 2; o.turn = tool->turn;
  return o;
}
static void under(Canvas& c) {
  if (sel.r) R::tileRect(c, sel.r->i0, sel.r->j0, sel.r->w, sel.r->h, "rgba(255,230,120,0.18)");
  RP brr = building();
  if (brr && !(tool && tool->room)) R::tileOutline(c, brr->i0, brr->j0, brr->w, brr->h, "rgba(255,220,120,0.8)", 2);
  if (!tool) {
    if (hoverTile && !overUI(I::mouse.x, I::mouse.y)) { RP r = roomAt(hoverTile->i, hoverTile->j); if (r) R::tileOutline(c, r->i0, r->j0, r->w, r->h, "rgba(255,255,255,0.35)", 2); }
    return;
  }
  if (tool->kind == "room") {
    std::optional<Rect> rc;
    if (tool->phase == "door") rc = tool->rc; else if (drag) rc = rectFrom(drag->ai, drag->aj, drag->bi, drag->bj); else if (hoverTile) rc = Rect{hoverTile->i, hoverTile->j, 1, 1};
    if (!rc) return;
    Check chk = checkRoom(tool->type, rc->i0, rc->j0, rc->w, rc->h);
    bool okc = chk.ok || (!drag && tool->phase != "door");
    R::tileRect(c, rc->i0, rc->j0, rc->w, rc->h, okc ? "rgba(90,220,190,0.35)" : "rgba(240,90,90,0.38)");
    R::tileOutline(c, rc->i0, rc->j0, rc->w, rc->h, okc ? "rgba(140,255,225,0.9)" : "rgba(255,120,120,0.9)", 2);
    if (drag || tool->phase == "door") {
      auto s = R::toScreen(rc->i0 + rc->w / 2.0, rc->j0 + rc->h / 2.0);
      bodyText(c, std::to_string(rc->w) + " x " + std::to_string(rc->h) + (chk.cost ? " · $" + fmt(chk.cost) : ""), (float)s[0], (float)s[1] - 10, 16, "#ffffff");
      if (!chk.ok) bodyText(c, chk.why, (float)s[0], (float)s[1] + 12, 15, "#ffb0a8");
    }
    if (tool->phase == "door") {
      // all possible door places, the one under the mouse in bright
      for (int i = rc->i0; i < rc->i0 + rc->w; i++) for (auto [s, j] : {std::pair<char, int>{'n', rc->j0}, {'s', rc->j0 + rc->h - 1}}) if (doorOk(*rc, s, i, j)) edgeLine(c, s, i, j, "rgba(255,255,255,0.35)", 3);
      for (int j = rc->j0; j < rc->j0 + rc->h; j++) for (auto [s, i] : {std::pair<char, int>{'w', rc->i0}, {'e', rc->i0 + rc->w - 1}}) if (doorOk(*rc, s, i, j)) edgeLine(c, s, i, j, "rgba(255,255,255,0.35)", 3);
      if (tool->door) edgeLine(c, tool->door->side, tool->door->i, tool->door->j, doorOk(*rc, tool->door->side, tool->door->i, tool->door->j) ? "#ffe070" : "#ff7070", 6);
    }
  }
  if (tool->kind == "obj" && hoverTile) {
    Obj o = ghostObj();
    if (tool->room) { RP br = roomById(tool->room); if (br) R::tileOutline(c, br->i0, br->j0, br->w, br->h, "rgba(255,220,120,0.8)", 2); }
    Check chk = checkObj(o.type, o.i, o.j, o.turn, objOptRoom()); auto [fw, fh] = foot(o);
    R::tileRect(c, o.i, o.j, fw, fh, chk.ok ? "rgba(90,220,190,0.35)" : "rgba(240,90,90,0.4)");
    for (char w : {'p', 's', '2'}) if (auto sp = spot(o, w); sp && !sp->on) R::tileRect(c, std::floor(sp->x), std::floor(sp->y), 1, 1, "rgba(255,255,255,0.15)");
  }
}
static void over(Canvas& c, double t) {
  if (tool && tool->kind == "obj" && hoverTile && !overUI(I::mouse.x, I::mouse.y)) {
    Obj o = ghostObj(); Check chk = checkObj(o.type, o.i, o.j, o.turn, objOptRoom());
    c.globalAlpha(0.75); R::objDraw(c, o, t, R::cam.z); c.globalAlpha(1);
    if (!chk.ok) { auto s = R::toScreen(o.i + 0.5, o.j + 0.5); bodyText(c, chk.why, (float)s[0], (float)s[1] - 70, 15, "#ffb0a8"); }
  }
}
static bool overUI(float mx, float my) {
  if (my < TOP || my > H - BAR) return true;
  auto in = [&](float x, float y, float w, float h) { return UI::inRect(mx, my, x, y, w, h); };
  auto its = items(); if (!its.empty()) { Rc r0 = itemRect(0), r1 = itemRect((int)its.size() - 1); if (in(r0.x - 6, r0.y - 6, (pages() > 1 ? 1276 : r1.x + r1.w) - r0.x + 12, r0.h + 12)) return true; }
  if (sel.any() && in(PX, PY, PW, 334)) return true;
  if (!S->stepsDone && in(10, TOP + 10, 290, 200)) return true;
  if (in(W - 280, TOP + 10, 270, 98)) return true;
  int nev = nEvents();
  if (nev && in(std::max(S->stepsDone ? 10.f : 310.f, W / 2 - nev * 118.f), TOP + 8, nev * 236.f, 40)) return true;
  if (building() && in(6, H - BAR - 96 - 74, 620, 60)) return true;
  return false;
}

/* ---------- input ---------- */
static void setTool(std::optional<Tool> t) { tool = std::move(t); drag.reset(); if (tool) A::sfx("tool"); }
static void clickWorld(float mx, float my) {
  if (!hoverTile) return;
  // furnishing a new room: a click on one of its pieces picks it up again
  RP br = building(); OP here = objAt(hoverTile->i, hoverTile->j);
  if (br && here && here->room == br->id && (!tool || tool->kind == "obj")) {
    auto t = pickUp(here);
    if (t) { Tool nt; nt.kind = "obj"; nt.type = t->first; nt.turn = t->second; nt.room = br->id; setTool(nt); R::invalidate(); }
    return;
  }
  if (tool && tool->kind == "obj") {
    Obj o = ghostObj(); Check res = placeObj(o.type, o.i, o.j, o.turn, objOptRoom());
    if (res.ok) {
      A::sfx("build"); R::invalidate();
      if (!res.free) R::text(o.i + 0.5, o.j + 0.5, "-$" + fmt(OBJ.at(o.type).cost), "#ff9a8a");
      // a required piece: go on with the next missing one
      if (res.free && tool->room) {
        RP r = roomById(tool->room); std::optional<Need> nx; for (auto& n : needs(*r)) if (n.have < n.want) { nx = n; break; }
        if (nx) { Tool nt; nt.kind = "obj"; nt.type = nx->type; nt.room = r->id; setTool(nt); } else setTool(std::nullopt);
      }
    } else { A::sfx("deny"); toast(res.why); }
    return;
  }
  if (tool && tool->kind == "sell") {
    OP o = objAt(hoverTile->i, hoverTile->j);
    if (o && canSell(*o)) { sellObj(o); A::sfx("demolish"); R::text(o->i + 0.5, o->j + 0.5, "+$" + fmt(o->def().cost / 2), "#9fe08a"); }
    else if (roomAt(hoverTile->i, hoverTile->j)) { sel = Sel(); sel.r = roomAt(hoverTile->i, hoverTile->j); toast("Rooms are sold in their window"); }
    return;
  }
  if (tool && tool->kind == "room" && tool->phase == "door") {
    if (!tool->door) return;
    Rect rc = *tool->rc; Check res = buildRoom(tool->type, rc.i0, rc.j0, rc.w, rc.h, *tool->door, true);
    if (res.ok) {
      A::sfx("room"); R::invalidate(); R::text(rc.i0 + rc.w / 2.0, rc.j0 + rc.h / 2.0, "-$" + fmt(res.room->cost), "#ff9a8a");
      sel = Sel(); cat.clear(); page = 0;
      auto ns = needs(*res.room);
      if (!ns.empty()) { Tool nt; nt.kind = "obj"; nt.type = ns[0].type; nt.room = res.room->id; setTool(nt); } else setTool(std::nullopt);
      toast("Now put in the furniture");
    } else { A::sfx("deny"); toast(res.why); }
    return;
  }
  if (!tool) {
    if (int mouse = R::pickMouse(mx, my)) { catchMouse(mouse); A::sfx("coin"); return; }
    PP pk = R::pick(mx, my);
    if (pk) { sel = Sel(); sel.p = pk; A::sfx("select"); return; }
    OP o = objAt(hoverTile->i, hoverTile->j);
    if (o && !o->room) { sel = Sel(); sel.o = o; A::sfx("select"); return; }
    RP r = roomAt(hoverTile->i, hoverTile->j);
    if (r) { sel = Sel(); sel.r = r; A::sfx("select"); return; }
    sel = Sel();
  }
}
static void zoom(int d, double mx, double my) {
  auto& cam = R::cam; auto t = R::toTile(mx, my);
  cam.z = U::clamp((float)(cam.z * (d > 0 ? 1.18 : 1 / 1.18)), 0.45f, 2.f);
  auto s = R::toScreen(t[0], t[1]); cam.x += (s[0] - mx) / cam.z; cam.y += (s[1] - my) / cam.z;
}
static bool padStart() { return I::pad.pressed.count(9) > 0; }
static void playInput(float dt) {
  auto& m = I::mouse;
  if (I::pressed.count("F5")) saveGame(false);
  if (modal) {
    // native: the Start button of a gamepad opens and closes the pause window
    if (modal->kind == "menu" && padStart()) { modal.reset(); return; }
    static const std::set<std::string> keep = {"intro", "won", "lost", "fax", "newgame", "sandbox"};
    if (I::hit("back") && !keep.count(modal->kind)) modal.reset();
    if (m.clicked) for (auto b : std::vector<Btn>(buttons)) if (UI::inRect(m.x, m.y, b.x, b.y, b.w, b.h)) { A::sfx("menuOk"); b.act(); break; }
    return;
  }
  if (padStart()) { modal = Modal{"menu"}; A::sfx("menuBack"); return; }
  // keyboard
  if (I::pressed.count("Escape")) {
    if (tool) { if (tool->kind == "room" && tool->phase == "door") tool->phase = "rect"; else setTool(std::nullopt); }
    else if (sel.any()) sel = Sel(); else if (!cat.empty()) cat.clear(); else modal = Modal{"menu"};
  }
  if (I::pressed.count("Space")) timePaused = !timePaused;
  if (I::pressed.count("Digit1")) { speed = 1; timePaused = false; }
  if (I::pressed.count("Digit2")) { speed = 2; timePaused = false; }
  if (I::pressed.count("Digit3")) { speed = 3; timePaused = false; }
  if (I::pressed.count("KeyR") && tool && tool->kind == "obj") { tool->turn = !tool->turn; A::sfx("tool"); }
  auto& cam = R::cam; double ps = 520 * dt / cam.z;
  if (I::keys.count("KeyW") || I::keys.count("ArrowUp")) cam.y -= ps;
  if (I::keys.count("KeyS") || I::keys.count("ArrowDown")) cam.y += ps;
  if (I::keys.count("KeyA") || I::keys.count("ArrowLeft")) cam.x -= ps;
  if (I::keys.count("KeyD") || I::keys.count("ArrowRight")) cam.x += ps;
  if (I::pressed.count("KeyQ")) zoom(-1, W / 2, H / 2);
  if (I::pressed.count("KeyE")) zoom(1, W / 2, H / 2);
  if (m.wheel && m.y > H - BAR - 102 && m.y < H - BAR && pages() > 1) turnPage(m.wheel > 0 ? 1 : -1);
  if (m.wheel && !overUI(m.x, m.y)) zoom(m.wheel > 0 ? -1 : 1, m.x, m.y);
  // right mouse: drag the view or cancel
  if (m.buttons & 6) {
    if (!pan) pan = Pan{m.x, m.y, cam.x, cam.y, false};
    else { if (std::fabs(m.x - pan->x) + std::fabs(m.y - pan->y) > 6) pan->moved = true; cam.x = pan->cx - (m.x - pan->x) / cam.z; cam.y = pan->cy - (m.y - pan->y) / cam.z; }
  } else if (pan) {
    if (!pan->moved) { if (tool) { if (tool->kind == "room" && tool->phase == "door") tool->phase = "rect"; else setTool(std::nullopt); } else sel = Sel(); }
    pan.reset();
  }
  R::clampCam();
  auto t = R::toTile(m.x, m.y);
  int ti = (int)std::floor(t[0]), tj = (int)std::floor(t[1]);
  hoverTile.reset(); if (inMap(ti, tj)) hoverTile = Tile{ti, tj, t[0], t[1]};
  if (tool && tool->kind == "room" && tool->phase == "door" && hoverTile) tool->door = doorEdge(*tool->rc, t[0], t[1]);
  // clicks on the interface
  if (m.clicked) {
    for (auto b : std::vector<Btn>(buttons)) if (UI::inRect(m.x, m.y, b.x, b.y, b.w, b.h)) { A::sfx("menuOk"); b.act(); return; }
    for (auto& b : SPEEDBTN) if (UI::inRect(m.x, m.y, b.x, b.y, b.w, b.h)) { if (b.s == 0) timePaused = !timePaused; else { speed = b.s; timePaused = false; } A::sfx("tool"); return; }
    for (auto& b : TOPBTN) if (UI::inRect(m.x, m.y, b.x, b.y, b.w, b.h)) { A::sfx("menuOk"); modal = Modal{b.k}; return; }
    for (int n = 0; n < 5; n++) {
      Rc r = catRect(n);
      if (UI::inRect(m.x, m.y, r.x, r.y, r.w, r.h)) {
        std::string k = CATS[n].k; A::sfx("tool");
        if (k == "hire") { modal = Modal{"hire"}; return; }
        if (k == "sell") { cat.clear(); if (tool && tool->kind == "sell") setTool(std::nullopt); else { Tool st; st.kind = "sell"; setTool(st); } return; }
        cat = cat == k ? "" : k; page = 0; setTool(std::nullopt); return;
      }
    }
    auto its = items();
    for (size_t n = 0; n < its.size(); n++) {
      Rc r = itemRect((int)n);
      if (UI::inRect(m.x, m.y, r.x, r.y, r.w, r.h)) {
        const ItemB& it = its[n]; RP br = building();
        if (it.kind == "room" && br) { A::sfx("deny"); toast("Finish the " + br->def().name + " first"); return; }
        if (it.locked) { A::sfx("deny"); toast("The " + ROOMS.at(it.k).name + " has to be researched first"); return; }
        Tool nt; nt.kind = it.kind; nt.type = it.k;
        if (it.kind == "room") nt.phase = "rect"; else nt.room = br ? br->id : 0;
        setTool(nt); return;
      }
    }
    if (overUI(m.x, m.y)) return;
    if (tool && tool->kind == "room" && tool->phase == "rect" && hoverTile) { drag = Drag{hoverTile->i, hoverTile->j, hoverTile->i, hoverTile->j}; return; }
    clickWorld(m.x, m.y);
  }
  if (drag) {
    if (hoverTile) { drag->bi = hoverTile->i; drag->bj = hoverTile->j; }
    if (!(m.buttons & 1)) {
      Rect rc = rectFrom(drag->ai, drag->aj, drag->bi, drag->bj); drag.reset();
      Check chk = checkRoom(tool->type, rc.i0, rc.j0, rc.w, rc.h);
      if (chk.ok) { tool->phase = "door"; tool->rc = rc; tool->door.reset(); A::sfx("tool"); }
      else { A::sfx("deny"); toast(chk.why); }
    }
  }
}

/* ---------- the play state ---------- */
static const std::string WARD = "ward,ward2,ward3,ward4";
struct Play : State {
  double t = 0;
  void enter(const Arg& a) override {
    if (!a.resume) centre();
    A::playList(WARD, false); Main::setCursor(true);
  }
  void pause() { drag.reset(); if (!modal) modal = Modal{"menu"}; }
  void input(float dt) override { playInput(dt); }
  void update(float dt) override {
    t += dt;
    if (toastMsg) { toastMsg->t += dt; if (toastMsg->t > 2.6) toastMsg.reset(); }
    if (!modal && !S->fax.empty()) modal = Modal{"fax"};
    if (quakeT > 0) quakeT -= dt;
    if (modal || timePaused) return;
    for (int n = 0; n < speed; n++) Sim::update(dt);
  }
  void draw(Canvas& c) override {
    double shake = quakeT > 0 ? std::min(1.0, quakeT) * 7 : 0;
    if (shake) { c.save(); c.translate(U::rand(-(float)shake, (float)shake), U::rand(-(float)shake, (float)shake)); }
    R::Opt o; o.sel = sel.p.get(); o.under = under; double tt = t; o.over = [tt](Canvas& cc) { over(cc, tt); };
    { PROF("draw.world"); R::draw(c, t, o); }
    if (shake) c.restore();
    PROF("draw.ui");
    drawSteps(c); drawGoals(c);
    buttons.clear();
    drawTop(c); drawBar(c); drawPanel(c);
    if (timePaused && !modal) txt(c, "PAUSED", W / 2, TOP + 74, 34, "#ffffff");
    if (toastMsg) {
      double a = std::min(1.0, (2.6 - toastMsg->t) * 2); float ty = building() ? H - BAR - 230 : H - BAR - 150;
      c.globalAlpha(a); panel(c, W / 2 - 220, ty, 440, 44); bodyText(c, toastMsg->s, W / 2, ty + 22, 18, "#ffffff", Align::Center, 420); c.globalAlpha(1);
    }
    drawModal(c);
    if (cheat) { c.fillStyle("#ffd040"); c.beginPath(); c.arc(W - 8, 8, 4, 0, U::TAU); c.fill(); }
  }
};
static Play* playState = nullptr;
void pausePlay() { if (playState && Main::state == "play") playState->pause(); }
// the screen saver may run in the pause window, while the time stands still, and in options opened from the pause
bool paused() { return (Main::state == "play" && ((modal && modal->kind == "menu") || timePaused)) || UI::fromPlay(); }
// a new game opens with the choice of the hospital
struct Intro : State {
  void enter(const Arg&) override {
    newGame(0); R::invalidate(); R::clearFx();
    Modal m{"newgame"}; m.level = unlocked(); m.diff = "normal"; modal = m;
    tool.reset(); cat.clear(); sel = Sel(); speed = 1; timePaused = false; tick.clear();
    Main::setState("play");
  }
  void draw(Canvas&) override {}
};
void titleEnter() {}
void windowClosed() {
  bool playing = (Main::state == "play" || UI::fromPlay()) && !(modal && (modal->kind == "newgame" || modal->kind == "sandbox"));  // (not while a new hospital is being chosen)
  if (playing && S && !S->won && !S->lost) saveGame(true);
}

void initGame() {
  initData();
  Sim::onPA = [](const std::string& k) { say(k); };
  Sim::onNews = [](const std::string& s, const std::string& kind) { ticker(s); A::sfx(kind == "bad" ? "bad" : "news"); };
  Sim::onText = [](double i, double j, const std::string& s, const std::string& col) { R::text(i, j, s, col); };
  Sim::onCure = [](const Person&, const Room& r) { A::sfx("cure"); if (r.type == "sunlamp" || r.type == "scope") A::sfx("zap"); if (r.type == "shrinker" || r.type == "toaster" || r.type == "magnet") A::sfx("boing"); };
  Sim::onDrink = [](const Person&) { A::sfx("can"); };
  Sim::onMonth = [](const History& h) { A::sfx("month"); double net = sum(h.b.in) - sum(h.b.out); ticker("Month report: " + std::to_string(h.b.cured) + " cured, " + (net >= 0 ? "+" : "-") + "$" + fmt(std::fabs(net))); saveGame(true); };
  Sim::onEnd = [](bool won) {
    modal = Modal{won ? "won" : "lost"}; A::jingle(won ? "clear" : "gameover");
    if (won) { run = std::make_unique<Run>(); run->score = score(); run->cheated = cheat; unlock(S->level + 1); }
  };
  Sim::onFax = [] { A::sfx("news"); };
  Sim::onQuake = [] { quakeT = 2.2; A::sfx("bad"); };
  Sim::onBoom = [](const Obj&) { A::sfx("bad"); };
  Sim::onResearch = [] { A::sfx("cure"); };
  Sim::onCollapse = [](const Person&) { A::sfx("bad"); };
  registerState("play", playState = new Play());
  registerState("intro", new Intro());
}
// called after UI::init (the title state exists then)
void initTitleMenu() {
  auto fixed = [](const char* s) { return [s] { return std::string(s); }; };
  UI::titleMenu().items = {
    {fixed("CONTINUE"), [] { if (loadGame()) { modal.reset(); tool.reset(); cat.clear(); sel = Sel(); tick.clear(); timePaused = false; run = std::make_unique<Run>(); run->cheated = cheat; Main::setState("play"); } else A::sfx("deny"); }, nullptr, [] { return !hasSave(); }},
    {fixed("NEW GAME"), [] { Main::setState("intro"); }, nullptr, nullptr},
    {fixed("HOW TO PLAY"), [] { Main::setState("controls"); }, nullptr, nullptr},
    {fixed("OPTIONS"), [] { Main::setState("options"); }, nullptr, nullptr},
    {fixed("HIGHSCORES"), [] { Main::setState("highscores"); }, nullptr, nullptr},
    {fixed("QUIT"), [] { Main::quit(); }, nullptr, nullptr},
  };
}

/* ---------- the large mouse pointer in the colours of the hospital: white with a teal stripe ---------- */
namespace Ptr {
void pointer(Canvas& c, double x, double y) {
  c.save(); c.translate(x, y);
  auto shape = [&] { c.beginPath(); c.moveTo(0, 0); c.lineTo(0, 27); c.lineTo(7, 21); c.lineTo(12.5, 32); c.lineTo(18.5, 29.5); c.lineTo(13, 18.5); c.lineTo(22, 18.5); c.closePath(); };
  c.save(); c.translate(2.5, 3); shape(); c.fillStyle("rgba(0,0,0,0.35)"); c.fill(); c.restore();
  shape(); c.fillStyle("#ffffff"); c.fill();
  c.beginPath(); c.moveTo(4.6, 9); c.lineTo(4.6, 19.5); c.lineCap(BL_STROKE_CAP_ROUND); c.lineWidth(3); c.strokeStyle(TEAL); c.stroke();
  shape(); c.lineJoin(BL_STROKE_JOIN_ROUND); c.lineWidth(3.2); c.strokeStyle(OUT); c.stroke();
  c.restore();
}
}  // namespace Ptr

/* ---------- test hooks (main.cpp) ---------- */
namespace Test {
std::string info() {
  if (!S) return "-";
  char b[320];
  int staff = 0; for (auto& p : S->people) if (p->kind == "staff") staff++;
  std::snprintf(b, sizeof b, "day %.1f money %s rep %d cured %d arrived %d left %d failed %d collapsed %d in %d staff %d rooms %zu%s%s", S->day, money(S->money).c_str(), (int)std::lround(S->rep), S->stats.cured,
                S->stats.arrived, S->stats.left, S->stats.failed, S->stats.collapsed, patientsIn(), staff, S->rooms.size(), S->won ? " WON" : "", S->lost ? " LOST" : "");
  return b;
}
void startLevel(int lv, bool sandbox) {
  if (sandbox) { SandboxOpts o; const char* sz = SDL_getenv("BM_SANDBOX_SIZE"); if (sz) o.size = std::atoi(sz); Level L = sandboxLevel(o); BM::startLevel(-1, "normal", &L); }
  else BM::startLevel(lv, "normal");
  modal.reset();
  Main::setState("play");
}
void setSpeed(int s) { speed = s; timePaused = s == 0; }
void openModal(const std::string& k, const std::string& tab) { Modal m{k}; if (!tab.empty()) m.tab = tab; if (k == "newgame") m.level = unlocked(); if (k == "sandbox") m.o = sandboxOpts(); modal = m; }
void select(const std::string& what) {
  sel = Sel();
  if (what.rfind("room:", 0) == 0) { for (auto& r : S->rooms) if (r->type == what.substr(5)) { sel.r = r; break; } }
  else if (what.rfind("obj:", 0) == 0) { for (auto& o : S->objs) if (o->type == what.substr(4)) { sel.o = o; break; } }
  else for (auto& p : S->people) if (p->kind == what || p->role == what) { sel.p = p; break; }
  if (sel.p) R::centerOn(sel.p->x, sel.p->y);
}
void setCat(const std::string& c) { cat = c; }
void setTool(const std::string& kind, const std::string& type) { Tool t; t.kind = kind; t.type = type; t.phase = "rect"; tool = t; }
void quake() { quakeT = 2.2; }
void camera(double i, double j, double z) { R::cam.z = z; R::centerOn(i, j); }
}  // namespace Test
}  // namespace BM
