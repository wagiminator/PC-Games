// DINO HAVEN (native): the almanac (counterpart of js/almanac.js): a page with a painting, real data and facts for
// every species. The texts come from data/gen/almanac.txt (written by tools/export_assets.py).
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include <vector>
#include "paths.h"
#include "audio.h"
#include "game.h"
#include "input.h"
#include "render.h"
#include "sim.h"
#include "states.h"

namespace DH {
using namespace UI;
namespace I = Input;
static const char* const GOLD = "#f2c14e";
static const char* const SOFT = "#dfe8d4";

struct Page { std::string latin, meaning, period, age, length, weight, food, found, named, text, fact; double metres = 1; };
static std::map<std::string, Page> pages;
static std::string dir;
static bool openFromPlay = false;

bool loadAlmanac(const std::string& data) {
  dir = data;
  std::ifstream f(osPath(data + "/gen/almanac.txt"));
  std::string line;
  while (std::getline(f, line)) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    std::vector<std::string> v;
    std::istringstream in(line);
    std::string s;
    while (std::getline(in, s, '\t')) v.push_back(s);
    if (v.size() != 13) continue;
    Page p;
    p.latin = v[1]; p.meaning = v[2]; p.period = v[3]; p.age = v[4]; p.length = v[5]; p.weight = v[6]; p.food = v[7]; p.found = v[8]; p.named = v[9];
    p.metres = std::atof(v[10].c_str()); p.text = v[11]; p.fact = v[12];
    pages[v[0]] = p;
  }
  return !pages.empty();
}
bool almanacFromPlay() { return openFromPlay; }

struct Almanac : State {
  float t = 0;
  int sel = 0;
  std::string backTo = "title";
  bool run = false;
  static constexpr float LX = 20, LY = 62, LW = 250, RH = 25.5f, PX = 284, PY = 62, PW = 976, PH = 620;
  static constexpr float BX = 170, BY = 18, BW = 100, BH = 32;
  static int count() { return (int)Sim::SPECIES.size(); }

  void enter(const Arg& a) override {
    t = 0; backTo = a.back.empty() ? "title" : a.back; run = a.run; openFromPlay = backTo == "play";
    for (int n = 0; n < count(); n++) if (Sim::SPECIES[n].key == a.species) sel = n;
    Main::setCursor(true);
  }
  void go(int n) { n = (n + count()) % count(); if (n != sel) { sel = n; A::sfx("menuMove"); } }
  void leave() {
    A::sfx("menuBack");
    openFromPlay = false;
    Arg a;
    if (backTo == "play") { a.resume = true; a.run = run; }
    Main::setState(backTo, a);
  }
  void input(float) override {
    const I::Mouse& m = I::mouse;
    if (t > 0.15f && (I::hit("back") || (m.clicked && inRect(m.x, m.y, BX, BY, BW, BH)))) { leave(); return; }
    if (I::hit("up") || I::hit("left")) go(sel - 1);
    if (I::hit("down") || I::hit("right") || I::hit("confirm")) go(sel + 1);
    if (m.wheel) go(sel + (m.wheel > 0 ? 1 : -1));
    if (m.clicked && inRect(m.x, m.y, LX, LY, LW, RH * count())) go(std::min(count() - 1, std::max(0, (int)((m.y - LY) / RH))));
  }
  void update(float dt) override { t += dt; }
  static void box(Canvas& c, float x, float y, float w, float h) {
    c.fillStyle("rgba(14,22,14,0.9)"); c.beginPath(); c.roundRect(x, y, w, h, 10); c.fill();
    c.strokeStyle("rgba(200,190,140,0.6)"); c.lineWidth(1); c.stroke();
  }
  void draw(Canvas& c) override {
    back(c, t, "menu");
    const I::Mouse& m = I::mouse;
    txt(c, "ALMANAC", LX + 4, 35, 34, GOLD, Align::Left);
    c.fillStyle(inRect(m.x, m.y, BX, BY, BW, BH) ? "rgba(230,150,60,0.95)" : "rgba(196,120,40,0.85)"); c.beginPath(); c.roundRect(BX, BY, BW, BH, 6); c.fill();
    txt(c, "BACK", BX + BW / 2, BY + BH / 2 + 1, 17, "#fff");
    bodyText(c, "Up / down or mouse wheel: next animal  ·  Esc goes back", W - 22, 36, 15, SOFT, Align::Right);
    box(c, LX, LY - 2, LW, RH * count() + 8);
    for (int n = 0; n < count(); n++) {
      const float y = LY + 2 + n * RH;
      const bool on = n == sel;
      if (on || inRect(m.x, m.y, LX, y, LW, RH)) { c.fillStyle(on ? "rgba(196,120,40,0.9)" : "rgba(255,255,255,0.12)"); c.beginPath(); c.roundRect(LX + 4, y, LW - 8, RH - 1, 5); c.fill(); }
      R::icon(c, Sim::SPECIES[n].key + "_w0", LX + 24, y + RH / 2, 24);
      bodyText(c, Sim::SPECIES[n].name, LX + 44, y + RH / 2, 14, on ? "#fff" : SOFT, Align::Left);
    }
    page(c, Sim::SPECIES[sel]);
  }
  void page(Canvas& c, const Sim::Species& sp) {
    const Page& d = pages[sp.key];
    const float x = PX + 22;
    box(c, PX, PY - 2, PW, PH);
    std::string up = sp.name;
    for (auto& ch : up) ch = (char)std::toupper((unsigned char)ch);
    txt(c, up, x, 94, 32, GOLD, Align::Left);
    bodyText(c, d.latin, x, 124, 16, "#fff", Align::Left);
    bodyText(c, "“" + d.meaning + "”", x, 146, 15, SOFT, Align::Left);
    // painting
    const float px = 688, py = 76, pw = 556, ph = 313;
    c.fillStyle("#1a2618"); c.fillRect(px, py, pw, ph);
    Gfx::picture(c, dir + "/img/almanac/" + sp.key + ".jpg", px, py, pw, ph);
    c.strokeStyle("rgba(200,190,140,0.8)"); c.lineWidth(2); c.beginPath(); c.moveTo(px, py); c.lineTo(px + pw, py); c.lineTo(px + pw, py + ph); c.lineTo(px, py + ph); c.closePath(); c.stroke();
    // facts
    float y = 178;
    const std::pair<const char*, std::string> facts[7] = {{"Lived", d.period + ", " + d.age}, {"Length", d.length}, {"Weight", d.weight}, {"Food", d.food}, {"Found in", d.found}, {"Named by", d.named}, {"In the park", "from island " + std::to_string(sp.lv)}};
    for (auto& [l, v] : facts) { bodyText(c, l, x, y, 14, GOLD, Align::Left); y = wrap(c, v, x + 84, y, 282, 18, 14, "#fff") + 7; }
    y = std::max(y + 8, 414.f);
    y = wrap(c, d.text, x, y, 614, 22, 16, "#eef3e6") + 12;
    txt(c, "DID YOU KNOW?", x, y, 16, GOLD, Align::Left);
    wrap(c, d.fact, x, y + 24, 614, 22, 16, "#a8e090");
    size(c, sp.key, d);
  }
  // the animal next to a grown-up, both in the view of the game: a length runs along a tile edge, 45 degrees off, seen
  // from 30 degrees above
  void size(Canvas& c, const std::string& k, const Page& d) {
    const double x = 944, y = 404, w = 300, h = 262;
    const float *f = Gfx::rect(k + "_w0"), *g = Gfx::rect("g0_f0");  // left, top, width, height around the ground point
    c.fillStyle("rgba(255,255,255,0.05)"); c.beginPath(); c.roundRect(x, y, w, h, 8); c.fill();
    txt(c, "SIZE COMPARISON", (float)x + 14, (float)y + 20, 16, GOLD, Align::Left);
    if (!f || !g) return;
    const double wide = d.metres * 0.70710678, tall = wide * f[3] / f[2], man = 1.75 * 0.866;
    const double s = std::min({224 / wide, 180 / tall, 104 / man}), a = wide * s / f[2], b = man * s / g[3];
    const double left = x + (w - f[2] * a - g[2] * b - 14) / 2, base = y + h - 40;
    const double gx = left - g[0] * b, gy = base - (g[3] + g[1]) * b, ax = left + g[2] * b + 14 - f[0] * a, ay = base - (f[3] + f[1]) * a;
    auto at = [&](const std::string& key, double px, double py, double z) { c.save(); c.translate(px, py); c.scale(z, z); Gfx::spr(c, key); c.restore(); };
    R::shadow(c, ax, ay, f[2] * 0.38 * a, f[2] * 0.15 * a, -0.46);
    at(k + "_w0", ax, ay, a);
    R::shadow(c, gx, gy, 6 * b, 2.6 * b, 0);
    at("g0_f0", gx, gy, b);
    char m[64];
    std::snprintf(m, sizeof m, "%g m  ·  next to a grown-up", d.metres);
    bodyText(c, m, (float)(x + w / 2), (float)(y + h - 16), 13, SOFT);
  }
};
void initAlmanac() { registerState("almanac", new Almanac()); }
}  // namespace DH
