// GEOSCOPE: Volcano Watch – read the instruments and warn in time
// A hidden model drives the unrest: magma rising from depth (an eruption, or one that stalls), a hydrothermal system
// building up steam pressure (a phreatic blast), or a quiet volcano that only breathes. From it follow the daily
// earthquakes and their depth, tremor, uplift, SO₂ and the CO₂/SO₂ ratio, with measuring noise and bad-weather gaps.
#include <algorithm>
#include <cmath>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "states.h"

namespace I = Input;

namespace GEO {
using namespace UI;

namespace {
enum Kind { ERUPTION = 0, FAILED, PHREATIC, CALM };
const int DAYS = 45;
struct Day { float quakes, depth, tremor, uplift, so2, ratio; bool gas; float magma; std::string note; };
const char* ALERT_EN[4] = {"GREEN", "YELLOW", "ORANGE", "RED"};
const char* ALERT_DE[4] = {"GRÜN", "GELB", "ORANGE", "ROT"};
const Rgb ALERT_COL[4] = {{80, 170, 90}, {230, 200, 60}, {240, 140, 50}, {220, 60, 50}};
float smooth(float a, float b, float x) { float t = U::clamp((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
}  // namespace

struct VolcanoWatch : GameState {
  int kind = 0;
  std::vector<Day> days;      // the whole story, made at the start
  int day = 0;                // days shown so far
  float clock = 0; bool fast = false, running = true;
  int alert = 0; bool evac = false;
  std::vector<int> alertOf, evacOf;   // per day, what the player had set
  int eventDay = -1;          // eruption or blast
  bool happened = false, over = false;
  float flash = 0, autoT = 0;
  int score = 0; std::string verdict;
  std::vector<std::pair<int, std::string>> log;

  VolcanoWatch() : GameState(WATCH, 4) {}
  std::string levelName(int i) override {
    static const char* EN[4] = {"Clear signals", "Noisy instruments", "Fast unrest", "On your own"};
    static const char* DE[4] = {"Klare Signale", "Verrauschte Messungen", "Schnelle Unruhe", "Ganz allein"};
    return L(EN[i], DE[i]);
  }
  std::string levelNote(int i) override {
    static const char* EN[4] = {"little noise, a calm pace", "noise and cloudy days without gas data", "things change within days", "noisy, fast – and anything can happen"};
    static const char* DE[4] = {"wenig Rauschen, ruhiges Tempo", "Rauschen und Wolkentage ohne Gasdaten", "alles ändert sich innerhalb von Tagen", "verrauscht, schnell – und alles ist möglich"};
    return L(EN[i], DE[i]);
  }

  /* ---------- the hidden story ---------- */
  void make(int lvl) {
    float noise = lvl == 0 ? 0.08f : lvl == 2 ? 0.15f : 0.3f;
    bool quick = lvl >= 2;
    kind = U::randi(0, 3);
    if (lvl == 0 && kind == CALM) kind = ERUPTION;
    days.assign(DAYS, Day{});
    float D0 = U::rand(8, 10);
    int te = quick ? U::randi(18, 28) : U::randi(28, 38);
    int ts = U::randi(16, 24);
    int tp = U::randi(16, 30);
    eventDay = kind == ERUPTION ? te : kind == PHREATIC ? tp : -1;
    float up = 0, prevD = D0;
    auto nz = [&](float v, float k = 1) { return v * (1 + U::rand(-1, 1) * noise * k); };
    for (int d = 0; d < DAYS; d++) {
      float t = (float)d;
      float D = D0, hyd = 0;
      switch (kind) {
        case ERUPTION: D = t >= te ? 0.2f : D0 - (D0 - 0.3f) * std::pow(t / te, quick ? 1.6f : 2.2f); break;
        case FAILED: D = D0 - (D0 - 3.2f) * smooth(0, (float)ts, t); break;
        case PHREATIC: hyd = std::pow(std::min(1.f, t / tp), 3.f); break;
        default: D = D0 - 0.4f * t / DAYS; break;
      }
      float rise = std::max(0.f, prevD - D);
      Day& o = days[d];
      o.magma = D;
      // earthquakes: from the rising magma (and its stalling: fewer, then fading), or from the steam-filled rocks
      float q = 2 + 30 * rise + (kind == FAILED && t > ts ? 6 * std::exp(-(t - ts) / 5) : 0) + 40 * hyd * hyd;
      o.quakes = std::max(0.f, std::round(nz(q, 1.5f) + U::rand(-1, 1)));
      o.depth = kind == PHREATIC ? U::clamp(nz(1.4f - hyd * 0.8f, 0.6f), 0.3f, 3) : U::clamp(nz(D + 1, 0.4f), 0.3f, 14);
      o.tremor = std::max(0.02f, nz(0.1f + (kind == ERUPTION ? 6 * std::exp(-(D - 0.3f) / 0.7f) : 0) + (kind == FAILED ? 0.6f * std::exp(-(D - 3.2f) / 0.8f) * (t < ts + 6 ? 1 : 0.3f) : 0) + 0.3f * hyd, 1));
      up += (kind == CALM ? 0.12f : 0) + 0.9f * rise * (12 - D) / 6 + 0.15f * hyd;
      o.uplift = nz(up, 0.15f) + U::rand(-0.3f, 0.3f) * noise * 3;
      float magSo2 = kind == ERUPTION || kind == FAILED ? 1800 * std::exp(-D / 1.6f) : 0;
      o.so2 = std::max(5.f, nz(40 + magSo2 + (kind == PHREATIC ? 30 : 0), 1));
      o.ratio = std::max(1.f, nz(kind == PHREATIC ? 25 + 15 * hyd : kind == CALM ? 14 : 3 + 22 * smooth(1, 6, D), 0.8f));
      o.gas = !(lvl >= 1 && U::chance(0.18f));
      if (d == eventDay) o.note = kind == ERUPTION ? L("ERUPTION! An ash column rises from the summit.", "AUSBRUCH! Eine Aschesäule steigt über dem Gipfel auf.")
                                                   : L("A steam blast throws rocks around the summit crater.", "Eine Dampfexplosion schleudert Gestein rund um den Gipfelkrater.");
      else if (o.quakes > 25 && d % 3 == 0) o.note = L("A swarm of earthquakes; some are felt in the villages.", "Ein Bebenschwarm; einige sind in den Dörfern spürbar.");
      else if (o.so2 > 400 && d % 4 == 1) o.note = L("Hikers report a smell of rotten eggs near the summit.", "Wanderer melden Geruch nach faulen Eiern nahe dem Gipfel.");
      else if (kind == PHREATIC && hyd > 0.3f && d % 4 == 2) o.note = L("The fumaroles hiss louder; the crater lake turns grey.", "Die Fumarolen zischen lauter; der Kratersee wird grau.");
      else if (!o.gas) o.note = L("Clouds over the summit: no gas measurement today.", "Wolken über dem Gipfel: heute keine Gasmessung.");
      prevD = D;
    }
  }
  void start(int lvl) override {
    make(lvl);
    day = 1; clock = 0; fast = false; running = true; alert = 0; evac = false; happened = false; over = false; flash = 0; autoT = 0;
    alertOf.assign(DAYS, 0); evacOf.assign(DAYS, 0); log.clear();
    log.push_back({0, L("Your shift begins. The volcano is quiet – for now.", "Deine Schicht beginnt. Der Vulkan ist ruhig – noch.")});
    focus(80);
  }

  /* ---------- judging ---------- */
  void judge() {
    over = true; running = false;
    int lastDay = std::min(day, DAYS) - 1;
    int evacDays = 0, firstEvac = -1, highDays = 0;
    for (int d = 0; d <= lastDay; d++) { if (evacOf[d]) { evacDays++; if (firstEvac < 0) firstEvac = d; } if (alertOf[d] >= 2) highDays++; }
    switch (kind) {
      case ERUPTION: {
        bool safe = eventDay > 0 && evacOf[eventDay - 1];
        int lead = safe ? eventDay - firstEvac : 0;
        score = !safe ? 0 : lead <= 7 ? 3 : lead <= 14 ? 2 : 1;
        verdict = safe ? (score == 3 ? L("Everyone was out in time – and not for weeks. A perfect call.", "Alle waren rechtzeitig draußen – und nicht wochenlang. Eine perfekte Entscheidung.")
                                     : L("Everyone was safe, but the evacuation was long – people grow tired of waiting.", "Alle waren sicher, aber die Evakuierung dauerte lange – die Leute werden des Wartens müde."))
                     : L("The eruption came before the evacuation. Magma had been rising for weeks: shallower quakes, tremor, uplift, SO₂ up and CO₂/SO₂ down.",
                         "Der Ausbruch kam vor der Evakuierung. Das Magma stieg seit Wochen: flachere Beben, Tremor, Hebung, mehr SO₂ und ein fallendes CO₂/SO₂.");
        break;
      }
      case FAILED:
        score = evacDays == 0 ? (highDays <= 20 ? 3 : 2) : evacDays <= 7 ? 2 : 1;
        verdict = evacDays == 0 ? L("Right: the magma stalled a few kilometres down. Unrest is not always an eruption.", "Richtig: Das Magma blieb einige Kilometer tief stecken. Unruhe ist nicht immer ein Ausbruch.")
                                : L("The magma stalled – a failed eruption. Watching it closely was right; the evacuation was not needed.", "Das Magma blieb stecken – ein gescheiterter Ausbruch. Genau hinzusehen war richtig, die Evakuierung nicht nötig.");
        break;
      case PHREATIC: {
        bool closed = eventDay > 0 && alertOf[eventDay - 1] >= 1;
        score = !closed ? 0 : evacDays == 0 ? 3 : 2;
        verdict = closed ? L("The summit was closed when the steam blast came. No magma was involved – little uplift, no SO₂ rise, but shallow quakes and high CO₂/SO₂.",
                             "Der Gipfel war gesperrt, als die Dampfexplosion kam. Es war kein Magma beteiligt – kaum Hebung, kein SO₂-Anstieg, aber flache Beben und hohes CO₂/SO₂.")
                         : L("A steam blast hit the open summit. Phreatic blasts give little warning: shallow quakes and rising CO₂/SO₂ were the signs.",
                             "Eine Dampfexplosion traf den offenen Gipfel. Solche Explosionen warnen kaum vor: flache Beben und steigendes CO₂/SO₂ waren die Zeichen.");
        break;
      }
      default:
        score = evacDays > 0 ? 1 : highDays > 0 ? 2 : 3;
        verdict = L("The volcano only breathed: deep recharge, slow uplift, no shallow quakes, no SO₂.", "Der Vulkan atmete nur: Nachschub in der Tiefe, langsame Hebung, keine flachen Beben, kein SO₂.");
    }
    finish(score);
    A::sfx(score >= 2 ? "done" : "wrong");
    focus(30);
  }

  /* ---------- play ---------- */
  void nextDay() {
    if (over) return;
    alertOf[day - 1] = alert; evacOf[day - 1] = evac;
    if (day >= DAYS) { judge(); return; }
    const Day& o = days[day];
    if (!o.note.empty()) log.push_back({day, o.note});
    if (day == eventDay) { happened = true; flash = 1; A::sfx("boom"); Main::shake = 10; if (kind == ERUPTION) A::ambience(0, "tremor", 0.4f); }
    else if (o.quakes > 20) A::sfx("quake", 0.5f);
    else A::sfx("beep", 0.4f);
    day++;
    alertOf[day - 1] = alert; evacOf[day - 1] = evac;
    if (happened && day > eventDay + 3) { A::ambience(0, "", 0); judge(); }
    if (kind != ERUPTION && kind != PHREATIC && day >= DAYS) judge();
  }
  void play(double) override {
    int c = clicked();
    if (over) {
      if (c == 30) { A::sfx("ok"); start(level); }
      if (c == 31) { A::sfx("back"); toPicker(); }
      if (c == 32) leave();
      return;
    }
    if (c >= 60 && c < 64) { if (alert != c - 60) { alert = c - 60; A::sfx("alarm", 0.3f + alert * 0.15f); log.push_back({day, std::string(L("Alert level ", "Warnstufe ")) + L(ALERT_EN[alert], ALERT_DE[alert]) + "."}); } }
    if (c == 70) { evac = !evac; A::sfx(evac ? "horn" : "ok"); log.push_back({day, evac ? L("Evacuation ordered.", "Evakuierung angeordnet.") : L("Evacuation lifted.", "Evakuierung aufgehoben.")}); }
    if (c == 80 || I::pressed.count("KeyN")) { nextDay(); clock = 0; }
    if (c == 81) { running = !running; A::sfx("tap"); }
    if (I::pressed.count("Space") || I::pad.pressed.count(2)) { fast = !fast; A::sfx("tap"); }
  }
  void tick(double dt) override {
    flash = std::max(0.f, flash - (float)dt * 0.7f);
    if (over) return;
    if (Test::autoplay) {
      autoT += (float)dt;
      if (autoT > 0.15f) { autoT = 0; const Day& o = days[day - 1]; if (o.depth < 3 && o.quakes > 10) alert = 2; if (o.tremor > 1.0f || (kind == ERUPTION && eventDay - day < 4)) { alert = 3; evac = true; } nextDay(); }
      return;
    }
    if (!running) return;
    clock += (float)dt * (fast ? 4 : 1);
    if (clock > 1.6f) { clock = 0; nextDay(); }
  }
  std::string info() override { return "kind " + std::to_string(kind) + " day " + std::to_string(day) + " event " + std::to_string(eventDay); }

  /* ---------- drawing ---------- */
  void chart(Canvas& ctx, float x, float y, float w, float h, const std::string& name, const std::string& unit, float vmax, int which) {
    ctx.fillStyle("rgba(10,16,20,0.88)"); ctx.beginPath(); ctx.roundRect(x, y, w, h, 10); ctx.fill();
    ctx.strokeStyle("rgba(120,200,170,0.35)"); ctx.lineWidth(1.2f); ctx.stroke();
    plain(ctx, name, x + 14, y + 18, 15, "#d8f0e4", Align::Left, 800, w * 0.42f);
    plain(ctx, unit, x + w - 14, y + 18, 12.5f, "#8fb8a8", Align::Right, 700, w * 0.56f);
    float gx = x + 40, gy = y + 34, gw = w - 54, gh = h - 54;
    ctx.strokeStyle("rgba(140,200,180,0.12)"); ctx.lineWidth(1);
    for (int k = 0; k <= 4; k++) { float yy = gy + gh * k / 4; ctx.beginPath(); ctx.moveTo(gx, yy); ctx.lineTo(gx + gw, yy); ctx.stroke(); }
    for (int d = 0; d <= DAYS; d += 5) { float xx = gx + gw * d / DAYS; ctx.beginPath(); ctx.moveTo(xx, gy); ctx.lineTo(xx, gy + gh); ctx.stroke(); if (d % 10 == 0) plain(ctx, std::to_string(d), xx, gy + gh + 11, 11, "#7fa898", Align::Center, 700); }
    plain(ctx, num(vmax, vmax < 10 ? 1 : 0), gx - 6, gy + 2, 11, "#7fa898", Align::Right, 700);
    plain(ctx, "0", gx - 6, gy + gh, 11, "#7fa898", Align::Right, 700);
    if (which == 0) {
      // the colour scale of the depth
      float lx = x + w - 150;
      for (int k = 0; k < 20; k++) { float t = k / 19.f; ctx.fillStyle(rgba((int)U::lerp(255, 90, t), (int)U::lerp(100, 140, t), (int)U::lerp(80, 255, t), 0.95f)); ctx.fillRect(lx + k * 4, y + 13, 4, 10); }
      plain(ctx, L("shallow", "flach"), lx - 6, y + 18, 11.5f, "#ff8a70", Align::Right, 800);
      plain(ctx, L("deep", "tief"), lx + 86, y + 18, 11.5f, "#8aa8ff", Align::Left, 800);
    }
    float bw = gw / DAYS;
    std::vector<std::pair<float, float>> pts, pts2;
    for (int d = 0; d < day; d++) {
      const Day& o = days[d];
      float xx = gx + bw * d;
      if (which == 0) {
        float k = U::clamp(o.depth / 8, 0, 1);
        ctx.fillStyle(rgba((int)U::lerp(255, 90, k), (int)U::lerp(100, 140, k), (int)U::lerp(80, 255, k), 0.9f));
        float hh = gh * std::min(1.f, o.quakes / vmax);
        ctx.fillRect(xx + 1, gy + gh - hh, bw - 2, hh);
      } else if (which == 3) {
        if (!o.gas) { ctx.fillStyle("rgba(160,170,180,0.25)"); ctx.fillRect(xx + 1, gy, bw - 2, gh); continue; }
        float hh = gh * std::min(1.f, o.so2 / vmax);
        ctx.fillStyle("rgba(240,210,90,0.85)"); ctx.fillRect(xx + 1, gy + gh - hh, bw - 2, hh);
        pts2.push_back({xx + bw / 2, gy + gh - gh * std::min(1.f, o.ratio / 40)});
      } else {
        float v = which == 1 ? o.tremor : o.uplift;
        pts.push_back({xx + bw / 2, gy + gh - gh * U::clamp(v / vmax, 0, 1)});
      }
    }
    auto line = [&](std::vector<std::pair<float, float>>& p, const char* col) {
      if (p.size() < 2) return;
      ctx.strokeStyle(col); ctx.lineWidth(2.2f); ctx.beginPath(); ctx.moveTo(p[0].first, p[0].second);
      for (auto& q : p) ctx.lineTo(q.first, q.second);
      ctx.stroke();
    };
    line(pts, which == 1 ? "#ff8a6a" : "#7fd0ff");
    if (which == 3) line(pts2, "#b0ffb0");
    if (eventDay >= 0 && happened) { float xx = gx + bw * eventDay; ctx.strokeStyle("rgba(255,80,60,0.9)"); ctx.lineWidth(2); ctx.beginPath(); ctx.moveTo(xx, gy); ctx.lineTo(xx, gy + gh); ctx.stroke(); }
    // the player's alert along the bottom
    for (int d = 0; d < day; d++) { Rgb c = ALERT_COL[alertOf[d]]; ctx.fillStyle(rgba(c.r, c.g, c.b, 0.8f)); ctx.fillRect(gx + bw * d, gy + gh + 1, bw, 3); }
  }
  void scene(Canvas& ctx) override {
    Gfx::scenery(ctx, "observatory", 0.45f);
    if (picking) return;
    if (flash > 0) { ctx.fillStyle(rgba(255, 140, 80, flash * 0.35f)); ctx.fillRect(0, 0, W, H); }
    float cw = 400, ch = 214;
    chart(ctx, 20, 20, cw, ch, L("Earthquakes per day", "Erdbeben pro Tag"), "", 60, 0);
    chart(ctx, 432, 20, cw, ch, L("Tremor", "Tremor"), L("ground shaking, μm/s", "Bodenunruhe, μm/s"), 7, 1);
    chart(ctx, 20, 246, cw, ch, L("Uplift (GPS)", "Hebung (GPS)"), "cm", 30, 2);
    chart(ctx, 432, 246, cw, ch, L("Gas", "Gas"), L("bars: SO₂ t/day · line: CO₂/SO₂ 0–40", "Balken: SO₂ t/Tag · Linie: CO₂/SO₂ 0–40"), 2500, 3);
    // the log
    ctx.fillStyle("rgba(10,16,20,0.86)"); ctx.beginPath(); ctx.roundRect(20, 472, 812, 228, 10); ctx.fill();
    plain(ctx, L("Logbook", "Logbuch"), 34, 492, 15, "#d8f0e4", Align::Left, 800);
    float y = 516;
    int from = std::max(0, (int)log.size() - 7);
    for (int i = (int)log.size() - 1; i >= from; i--) {
      plain(ctx, L("day ", "Tag ") + std::to_string(log[i].first), 34, y, 13, "#7fa898", Align::Left, 800);
      plain(ctx, log[i].second, 96, y, 13.5f, "#e8f2ec", Align::Left, 650, 720);
      y += 26;
    }
    // the desk: alert, evacuation, time
    float px = 848, pw = 412;
    panel(ctx, px, 20, pw, 680, 0.86f);
    title(ctx, L("Day ", "Tag ") + std::to_string(day) + L(" of ", " von ") + std::to_string(DAYS), px + 20, 54, 30, "#fff6e6", Align::Left);
    plain(ctx, levelName(level), px + pw - 20, 54, 14, "#c0c8d4", Align::Right, 800);
    plain(ctx, L("Alert level", "Warnstufe"), px + 20, 100, 16, "#ffd890", Align::Left, 800);
    for (int a = 0; a < 4; a++) {
      float bx = px + 20 + (a % 2) * 190, by = 116 + (a / 2) * 56;
      region(60 + a, bx, by, 182, 48);
      bool on = alert == a, hov = hovered() == 60 + a;
      Rgb c = ALERT_COL[a];
      ctx.fillStyle(rgba(c.r, c.g, c.b, on ? 0.95f : hov ? 0.45f : 0.22f)); ctx.beginPath(); ctx.roundRect(bx, by, 182, 48, 10); ctx.fill();
      if (on) { ctx.strokeStyle("#ffffff"); ctx.lineWidth(3); ctx.stroke(); }
      plain(ctx, L(ALERT_EN[a], ALERT_DE[a]), bx + 91, by + 24, 18, on ? "#1a1410" : "#f4f0e8", Align::Center, 800);
    }
    static const char* MEAN_EN[4] = {"normal, background activity", "unrest: watch closely, close the summit", "eruption likely: prepare, close the area", "eruption imminent or under way"};
    static const char* MEAN_DE[4] = {"normal, Hintergrundaktivität", "Unruhe: genau beobachten, Gipfel sperren", "Ausbruch wahrscheinlich: vorbereiten, Gebiet sperren", "Ausbruch steht bevor oder läuft"};
    wrap(ctx, L(MEAN_EN[alert], MEAN_DE[alert]), px + 20, 248, pw - 40, 18, 14, "#d8dde6", Align::Left, 650);
    button(ctx, 70, px + 20, 290, pw - 40, 56, evac ? L("EVACUATION ORDERED – LIFT IT", "EVAKUIERUNG LÄUFT – AUFHEBEN") : L("ORDER EVACUATION", "EVAKUIERUNG ANORDNEN"), evac ? TOGGLE_ON : NORMAL, true, 18);
    plain(ctx, L("The villages at the foot of the volcano", "Die Dörfer am Fuß des Vulkans"), px + 20, 362, 13, "#a8b0bc", Align::Left, 650);
    button(ctx, 81, px + 20, 400, 180, 48, running ? L("PAUSE", "PAUSE") : L("RUN", "LAUFEN"), running ? NORMAL : TOGGLE_ON, true, 17);
    button(ctx, 80, px + 212, 400, 180, 48, L("NEXT DAY", "NÄCHSTER TAG"), NORMAL, true, 17);
    plain(ctx, fast ? L("SPACE: fast", "LEERTASTE: schnell") : L("SPACE: speed up · N: next day", "LEERTASTE: schneller · N: nächster Tag"), px + 20, 466, 13, "#a8b0bc", Align::Left, 700);
    // a small guide to the signs
    wrap(ctx, L("Rising magma: more and shallower quakes, tremor, uplift, more SO₂ and a falling CO₂/SO₂ ratio. Not every unrest ends in an eruption.",
                "Aufsteigendes Magma: mehr und flachere Beben, Tremor, Hebung, mehr SO₂ und ein fallendes CO₂/SO₂-Verhältnis. Nicht jede Unruhe endet im Ausbruch."),
         px + 20, 506, pw - 40, 19, 14, "#c8d6cc", Align::Left, 600);
    if (over) {
      clearFrame();
      ctx.fillStyle(rgba(8, 10, 14, 0.62f)); ctx.fillRect(0, 0, W, H);
      panel(ctx, 140, 50, 1000, 620, 0.94f);
      static const char* KEN[4] = {"It was magma rising to an eruption", "It was a failed eruption", "It was a steam-driven (phreatic) blast", "It was a quiet volcano"};
      static const char* KDE[4] = {"Es war aufsteigendes Magma – ein Ausbruch", "Es war ein gescheiterter Ausbruch", "Es war eine Dampfexplosion (phreatisch)", "Es war ein ruhiger Vulkan"};
      title(ctx, L(KEN[kind], KDE[kind]), W / 2, 100, 34, score >= 2 ? "#c8f0a8" : score == 1 ? "#ffe0a0" : "#ffb8a0");
      stars(ctx, W / 2, 144, 16, score);
      wrap(ctx, verdict, 190, 180, 900, 22, 16, "#f2efe6", Align::Left, 600);
      // what was hidden: the depth of the magma, and the alert the player chose
      float gx = 220, gy = 290, gw = 840, gh = 230;
      ctx.fillStyle("rgba(10,16,20,0.9)"); ctx.fillRect(gx - 60, gy - 30, gw + 80, gh + 64);
      plain(ctx, kind == PHREATIC ? L("hidden: steam pressure in the rocks", "verborgen: Dampfdruck im Gestein") : L("hidden: depth of the magma (km)", "verborgen: Tiefe des Magmas (km)"), gx, gy - 14, 14, "#d8f0e4", Align::Left, 800);
      ctx.strokeStyle("rgba(255,255,255,0.15)"); ctx.lineWidth(1); ctx.strokeRect(gx, gy, gw, gh);
      ctx.strokeStyle(kind == PHREATIC ? "#7fd0ff" : "#ff9a6a"); ctx.lineWidth(3); ctx.beginPath();
      int n = std::min(day, DAYS);
      for (int d = 0; d < n; d++) {
        float v = kind == PHREATIC ? std::pow(std::min(1.f, (float)d / std::max(1, eventDay)), 3.f) : 1 - days[d].magma / 10;
        float xx = gx + gw * d / (DAYS - 1), yy = gy + gh - gh * U::clamp(v, 0, 1);
        if (d == 0) ctx.moveTo(xx, yy); else ctx.lineTo(xx, yy);
      }
      ctx.stroke();
      if (kind != PHREATIC) { plain(ctx, L("surface", "Oberfläche"), gx - 8, gy + 4, 11, "#a8c0b8", Align::Right, 700); plain(ctx, "10 km", gx - 8, gy + gh, 11, "#a8c0b8", Align::Right, 700); }
      for (int d = 0; d < n; d++) { Rgb c = ALERT_COL[alertOf[d]]; ctx.fillStyle(rgba(c.r, c.g, c.b, 0.9f)); ctx.fillRect(gx + gw * d / DAYS, gy + gh + 6, gw / DAYS, 8); if (evacOf[d]) { ctx.fillStyle("#ffffff"); ctx.fillRect(gx + gw * d / DAYS, gy + gh + 16, gw / DAYS, 4); } }
      plain(ctx, L("your alert level · white: evacuated", "deine Warnstufe · weiß: evakuiert"), gx, gy + gh + 30, 12, "#a8b0bc", Align::Left, 700);
      if (eventDay >= 0) { float xx = gx + gw * eventDay / (DAYS - 1); ctx.strokeStyle("#ff5040"); ctx.lineWidth(2); ctx.beginPath(); ctx.moveTo(xx, gy); ctx.lineTo(xx, gy + gh); ctx.stroke(); }
      button(ctx, 30, 250, 600, 250, 50, L("ANOTHER SHIFT", "NOCH EINE SCHICHT"), PRIMARY, true, 19);
      button(ctx, 31, 515, 600, 250, 50, L("CHOOSE", "AUSWAHL"), NORMAL, true, 19);
      button(ctx, 32, 780, 600, 250, 50, L("MAIN MENU", "HAUPTMENÜ"), QUIET, true, 19);
    }
  }
};

void initWatch() { registerState("game5", new VolcanoWatch()); }
}  // namespace GEO
