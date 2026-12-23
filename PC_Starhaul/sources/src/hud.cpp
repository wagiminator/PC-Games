#include "hud.h"
#include <map>
#include "input.h"
#include "states.h"

namespace SH {
namespace I = Input;
const char* const CY = "#5ad8ff";
static std::string cy2(double a) { return rgbaS(90, 216, 255, a); }
std::string rgbaS(int r, int g, int b, double a) { char s[64]; std::snprintf(s, sizeof s, "rgba(%d,%d,%d,%.4f)", r, g, b, std::max(0.0, a)); return s; }

void text(Canvas& g, const std::string& s, double x, double y, double size, const std::string& color, Align a, Family f, int weight) {
  g.font(weight, size, f); g.textAlign(a); g.textBaseline(Baseline::Middle);
  g.fillStyle(color); g.fillText(s, x, y);
}
// a cheap glow: two soft strokes under the text
void glowText(Canvas& g, const std::string& s, double x, double y, double size, const std::string& color, Align a, Family f) {
  g.save();
  g.font(700, size, f); g.textAlign(a); g.textBaseline(Baseline::Middle); g.lineJoin(BL_STROKE_JOIN_ROUND);
  g.strokeStyle(color);
  double k = g.globalAlpha();
  g.globalAlpha(k * 0.12); g.lineWidth(size * 0.55); g.strokeText(s, x, y);
  g.globalAlpha(k * 0.22); g.lineWidth(size * 0.25); g.strokeText(s, x, y);
  g.globalAlpha(k);
  g.fillStyle(color); g.fillText(s, x, y);
  g.restore();
}
static void bar(Canvas& g, double x, double y, double w, double h, double v, const char* col, const std::string& label, bool warn = false) {
  g.fillStyle("rgba(10,20,40,0.7)"); g.fillRect(x, y, w, h);
  bool blink = warn && v < 0.25 && (long long)std::floor(Main::clock() * 4) % 2;
  g.fillStyle(blink ? "#ff4040" : col); g.fillRect(x + 1, y + 1, std::max(0.0, (w - 2) * U::clamp(v, 0, 1)), h - 2);
  g.strokeStyle(cy2(0.5)); g.lineWidth(1); g.strokeRect(x + 0.5, y + 0.5, w - 1, h - 1);
  text(g, label, x - 8, y + h / 2 + 1, 13, CY, Align::Right, Family::Logo, 700);
}
static void rateBar(Canvas& g, double x, double y, double w, double h, double v, const char* label) {
  g.fillStyle("rgba(10,20,40,0.7)"); g.fillRect(x, y, w, h);
  g.strokeStyle(cy2(0.5)); g.strokeRect(x + 0.5, y + 0.5, w - 1, h - 1);
  g.fillStyle("rgba(90,216,255,0.3)"); g.fillRect(x + w / 2 - 0.5, y, 1, h);
  g.fillStyle("#ffd040"); g.fillRect(x + w / 2 + v * (w / 2 - 4) - 3, y + 1, 6, h - 2);
  text(g, label, x - 8, y + h / 2 + 1, 13, CY, Align::Right, Family::Logo, 700);
}
static const char* roleCol(const Ent& e) {
  if (e.hostile && e.role != "police") return "#ff5050";
  static const std::map<std::string, const char*> C = {{"pirate", "#ff5050"}, {"alien", "#60ff90"}, {"police", "#6aa0ff"}, {"trader", "#ffe060"}, {"hunter", "#ff9a40"}, {"rock", "#b0a090"}, {"cargo", "#ffb040"}, {"missile", "#ffffff"}};
  auto it = C.find(e.role);
  return it == C.end() ? "#ffffff" : it->second;
}
static void line(Canvas& g, double x0, double y0, double x1, double y1) { g.beginPath(); g.moveTo(x0, y0); g.lineTo(x1, y1); g.stroke(); }
static void circle(Canvas& g, double x, double y, double r) { g.beginPath(); g.arc(x, y, r, 0, U::TAU); }

void drawHUD(Canvas& g, double W, double H, Flight& F, double t) {
  if (!F.hasP) return;
  auto& p = F.p; Commander& c = G::cmdr;
  const Family LG = Family::Logo; const Align L = Align::Left, C = Align::Center, R = Align::Right;
  // damage flash and heat glow
  if (p.flash > 0) { Grad gr = radial(W / 2, H / 2, H * 0.3, W / 2, H / 2, H * 0.8); gr.stop(0, "rgba(255,0,0,0)").stop(1, rgbaS(255, 30, 10, p.flash * 0.6).c_str()); g.fillStyle(gr); g.fillRect(0, 0, W, H); }
  if (p.cabinT > 60) { g.fillStyle(rgbaS(255, 120, 30, std::min(0.35, (p.cabinT - 60) / 400))); g.fillRect(0, 0, W, H); }
  if (F.bombFlash > 0) { g.fillStyle(rgbaS(255, 255, 255, F.bombFlash)); g.fillRect(0, 0, W, H); }
  if (F.dead() || F.pod() || F.mode == "jump") { drawMessages(g, W, H); if (F.mode == "jump") glowText(g, "HYPERSPACE", W / 2, H * 0.18, 30, CY); return; }

  // target brackets on ships in view
  const Vec3 pp = F.w.player.pos;
  for (auto& e : F.ents) {
    if (!e->alive) continue;
    double d = e->pos().distanceTo(pp);
    if (d > 16000) continue;
    Vec3 v = F.w.project(e->pos());
    if (v.z > 1 || std::fabs(v.x) > 1.1 || std::fabs(v.y) > 1.1) continue;
    double x = (v.x + 1) / 2 * W, y = (1 - v.y) / 2 * H, sz = U::clamp((e->r * H) / (d * 0.9), 10, 120);
    const char* col = roleCol(*e); bool locked = p.lock == e;
    g.strokeStyle(col); g.lineWidth(locked ? 2.5 : 1.5); g.globalAlpha(locked ? 1 : 0.75);
    double k = sz * 0.35;
    const int S[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
    for (auto& s : S) { g.beginPath(); g.moveTo(x + s[0] * sz, y + s[1] * sz - s[1] * k); g.lineTo(x + s[0] * sz, y + s[1] * sz); g.lineTo(x + s[0] * sz - s[0] * k, y + s[1] * sz); g.stroke(); }
    if (locked) { g.beginPath(); g.moveTo(x, y - sz - 12); g.lineTo(x + 8, y - sz - 4); g.lineTo(x - 8, y - sz - 4); g.closePath(); g.fillStyle("#ff4040"); g.fill(); }
    if (locked || d < 4000) { text(g, e->def->name, x + sz + 6, y - 8, 14, col); text(g, fix1(d / 1000) + " km", x + sz + 6, y + 8, 13, col); }
    // shield/energy bar for the locked target
    if (locked && e->role != "cargo") { double full = e->eMax + e->def->shields, q = (e->energy + e->shields) / (full ? full : 1); g.fillStyle("rgba(0,0,0,0.5)"); g.fillRect(x - sz, y + sz + 6, sz * 2, 4); g.fillStyle(col); g.fillRect(x - sz, y + sz + 6, sz * 2 * U::clamp(q, 0, 1), 4); }
    g.globalAlpha(1);
  }
  // station marker
  const Vec3 st = F.w.S.station.pos; Vec3 v = F.w.project(st);
  if (v.z < 1 && std::fabs(v.x) < 1 && std::fabs(v.y) < 1) { double x = (v.x + 1) / 2 * W, y = (1 - v.y) / 2 * H; g.strokeStyle("#ffffff"); g.lineWidth(1.5); circle(g, x, y, 14); g.stroke(); text(g, "STATION " + fix1(st.distanceTo(pp) / 1000) + " km", x + 20, y, 14, "#ffffff"); }

  // reticle
  if (F.view != 4) {
    double cx = W / 2, cy = H / 2;
    bool laser = F.view == 1 ? !c.laserR.empty() : F.view == 0 && !c.laserF.empty();
    g.strokeStyle(laser ? std::string(CY) : cy2(0.35)); g.lineWidth(1.5);
    for (int a = 0; a < 4; a++) { double q = a * U::PI / 2; line(g, cx + std::cos(q) * 10, cy + std::sin(q) * 10, cx + std::cos(q) * 26, cy + std::sin(q) * 26); }
    circle(g, cx, cy, 2); g.fillStyle(CY); g.fill();
    const char* N[4] = {"", "REAR VIEW", "LEFT VIEW", "RIGHT VIEW"};
    if (F.view != 0) glowText(g, N[F.view], cx, 70, 18, CY);
  }
  // mouse steering indicator
  if (I::lastDevice == "mouse" && I::mouse.inside) { g.strokeStyle("rgba(255,220,120,0.8)"); g.lineWidth(1.5); circle(g, I::mouse.x, I::mouse.y, 8); g.stroke(); circle(g, W / 2, H / 2, H * 0.025); g.strokeStyle("rgba(255,220,120,0.25)"); g.stroke(); }

  // console
  double bw = std::min(W, 1280.0), bx = (W - bw) / 2, by = H - 170;
  Grad gr = linear(0, by, 0, H); gr.stop(0, "rgba(5,12,25,0)").stop(0.25, "rgba(5,12,25,0.65)").stop(1, "rgba(5,12,25,0.9)");
  g.fillStyle(gr); g.fillRect(bx, by, bw, 170);
  // gauges left
  double lx = bx + 70, gw = 170;
  bar(g, lx, by + 40, gw, 12, p.shF / p.shMax, "#40a0ff", "FS");
  bar(g, lx, by + 58, gw, 12, p.shA / p.shMax, "#40a0ff", "AS");
  bar(g, lx, by + 76, gw, 12, c.fuel / fuelMax(), "#ffd040", "FU");
  bar(g, lx, by + 94, gw, 12, (p.cabinT - 20) / 180, "#ff7040", "CT");
  bar(g, lx, by + 112, gw, 12, p.laserT / 100, p.overheat ? "#ff2020" : "#ff9040", "LT");
  bar(g, lx, by + 130, gw, 12, std::min(1.0, p.alt / (F.w.S.R * 2)), "#60ff90", "AL", true);
  for (int i = 0; i < shipDef().missiles; i++) { g.fillStyle(i < c.missiles ? (p.lock && i == c.missiles - 1 ? std::string("#ff4040") : std::string("#60ff90")) : cy2(0.15)); g.fillRect(lx + i * 22, by + 152, 16, 8); }
  // gauges right
  double rx = bx + bw - 70 - gw;
  bar(g, rx, by + 40, gw, 12, p.speed / p.max, "#60ff90", "SP");
  rateBar(g, rx, by + 58, gw, 12, p.rr, "RL");
  rateBar(g, rx, by + 76, gw, 12, p.rp, "DC");
  for (int k = 0; k < 4; k++) bar(g, rx, by + 94 + k * 18, gw, 12, U::clamp((p.energy / p.eMax) * 4 - (3 - k), 0, 1), "#40ff90", std::to_string(4 - k), k == 3);
  // scanner
  double scx = W / 2, scy = by + 98, srw = 210, srh = 64;
  g.save();
  g.fillStyle("rgba(10,40,60,0.45)"); g.beginPath(); g.ellipse(scx, scy, srw, srh, 0, 0, U::TAU); g.fill();
  g.strokeStyle(cy2(0.6)); g.lineWidth(1.5); g.stroke();
  g.strokeStyle(cy2(0.25)); g.lineWidth(1);
  g.beginPath(); g.ellipse(scx, scy, srw * 0.5, srh * 0.5, 0, 0, U::TAU); g.stroke();
  line(g, scx - srw, scy, scx + srw, scy); line(g, scx, scy - srh, scx, scy + srh);
  line(g, scx, scy, scx - srw * 0.7, scy - srh * 0.7); line(g, scx, scy, scx + srw * 0.7, scy - srh * 0.7);
  for (auto& o : F.scanner()) {
    double kx = o.x / 16000, kz = o.z / 16000;
    if (kx * kx + kz * kz > 1.2 && !o.station) continue;
    double sx = scx + U::clamp(kx, -1.1, 1.1) * srw, sy = scy + U::clamp(kz, -1.1, 1.1) * srh, hy = U::clamp(o.y / 16000, -1.4, 1.4) * srh * 1.3;
    const char* col = o.station ? "#ffffff" : roleCol(*o.e);
    g.strokeStyle(col); g.lineWidth(1.5); line(g, sx, sy, sx, sy - hy);
    g.fillStyle(col);
    if (o.station) g.fillRect(sx - 5, sy - hy - 5, 10, 10);
    else if (o.e->role == "missile") g.fillRect(sx - 1.5, sy - hy - 1.5, 3, 3);
    else { g.fillRect(sx - 4, sy - hy - 2, 8, 4); if (p.lock == o.e) { g.strokeStyle("#ff4040"); g.strokeRect(sx - 7, sy - hy - 5, 14, 10); } }
  }
  g.restore();
  // compass
  auto cp = F.compass(); double ccx = scx + srw + 52, ccy = by + 60;
  g.strokeStyle(cy2(0.7)); g.lineWidth(1.5); circle(g, ccx, ccy, 22); g.stroke();
  const char* cc = cp.station ? "#ffffff" : "#ffd040";
  circle(g, ccx + U::clamp(cp.x, -1, 1) * 18, ccy + U::clamp(-cp.y, -1, 1) * 18, 4);
  if (cp.z < 0) { g.fillStyle(cc); g.fill(); } else { g.strokeStyle(cc); g.stroke(); }
  text(g, cp.station ? "STN" : "PLN", ccx, ccy + 34, 12, CY, C, LG, 700);
  // status indicators
  double sx0 = scx - srw - 52;
  auto lbl = [&](const std::string& s, double y, bool on, const char* col) { text(g, s, sx0, y, 12, on ? std::string(col) : cy2(0.15), C, LG, 700); };
  lbl("JUMP", by + 40, p.jump, "#6aa0ff");
  lbl("ECM", by + 58, c.equip.ecm, "#60ff90");
  lbl("DOCK", by + 76, p.dcOn, "#ffd040");
  lbl("SAFE", by + 94, pp.distanceTo(st) < 30000, "#60ff90");
  lbl("BOMB", by + 112, c.equip.bomb, "#ff9040");
  std::string law = legalName(c.legal);
  for (char& ch : law) ch = (char)std::toupper((unsigned char)ch);
  lbl(law, by + 130, c.legal > 0, c.legal >= 50 ? "#ff4040" : "#ff9040");
  // top line
  const System& s = sys();
  std::string up = s.name;
  for (char& ch : up) ch = (char)std::toupper((unsigned char)ch);
  text(g, up, 20, 22, 20, "#ffffff", L, LG, 700);
  text(g, std::to_string((long)std::lround(p.jump ? p.max * 26 : p.speed)) + " m/s · " + rankOf(c.killPts), 20, 46, 15, CY);
  const System* tg = c.target >= 0 && c.target != c.si ? &galaxy(c.gi)[c.target] : nullptr;
  text(g, tg ? "→ " + tg->name + "  " + fix1(dist(s, *tg)) + " ly" : "No destination (Tab)", W - 20, 22, 16, tg ? "#ffd040" : "rgba(255,255,255,0.5)", R, LG, 700);
  text(g, "Fuel " + fix1(c.fuel) + " ly · Cargo " + std::to_string(cargoUsed()) + "/" + std::to_string(cargoCap()) + " t", W - 20, 46, 15, CY, R);
  if (G::cheat) { g.fillStyle("#ffd040"); circle(g, W - 12, H - 12, 4); g.fill(); }
  // countdowns and warnings
  if (p.hyperOn) glowText(g, std::string(p.hyper.galactic ? "GALACTIC JUMP " : "HYPERSPACE ") + std::to_string((int)std::ceil(p.hyper.t)), W / 2, H * 0.28, 40, "#ffd040");
  if (p.dcOn) glowText(g, "DOCKING COMPUTER", W / 2, H * 0.2, 22, "#60ff90");
  bool on = (long long)std::floor(t * 3) % 2;
  if (p.alt < F.w.S.R * 0.05 && on) glowText(g, "ALTITUDE WARNING", W / 2, H * 0.36, 26, "#ff4040");
  if (p.energy < p.eMax * 0.25 && on) glowText(g, "ENERGY LOW", W / 2, H * 0.4, 24, "#ff4040");
  drawMessages(g, W, H);
}
void drawMessages(Canvas& g, double W, double) {
  int i = 0;
  for (auto& m : G::msgs) {
    double a = std::min({1.0, (m.dur - m.t) * 2, m.t * 8});
    g.globalAlpha(std::max(0.0, a));
    glowText(g, m.text, W / 2, 110 + i++ * 30, 20, m.color, Align::Center, Family::Body);
    g.globalAlpha(1);
  }
}
}  // namespace SH
