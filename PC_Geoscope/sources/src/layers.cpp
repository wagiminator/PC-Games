// GEOSCOPE: Layer Cake – put the events of a geological cross-section in order
// The section is evaluated backwards for every pixel: starting from today, each event is undone (a fault moves the
// point back, a fold shifts it, a tilt turns it) until the event that made the rock at that point is found.
// The order of events follows a grammar (layers, one deformation, erosion, layers, cross-cutting events), so the
// section always has one answer by superposition and cross-cutting relations.
#include <algorithm>
#include <cctype>
#include <cmath>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "states.h"

namespace I = Input;

namespace GEO {
using namespace UI;

namespace {
enum EvKind { DEPOSIT = 0, TILT, FOLD, EROSION, FAULT, DIKE, LAVAFLOW };
enum RockT { SAND = 0, SHALE, LIME, CONGLO, SILT, COAL, RTYPES };
const char* RT_EN[RTYPES] = {"Sandstone", "Shale", "Limestone", "Conglomerate", "Siltstone", "Coal seam"};
const char* RT_DE[RTYPES] = {"Sandstein", "Tonstein", "Kalkstein", "Konglomerat", "Schluffstein", "Kohleflöz"};
const char* RT_SPEC[RTYPES] = {"sandstone", "shale", "limestone", "conglomerate", "", ""};
const Rgb RT_COL[RTYPES] = {{236, 202, 120}, {138, 152, 134}, {160, 182, 204}, {204, 160, 120}, {214, 192, 158}, {58, 54, 52}};
const Rgb DIKE_COL{196, 84, 74}, LAVA_COL{128, 96, 104};

struct Ev {
  int kind; int rock = 0;
  float top = 0;                  // deposit, lava: the level it fills up to
  float ang = 0, px = 0, py = 0;  // tilt: angle and pivot
  float amp = 0, len = 1, ph = 0; // fold, erosion (wavy surface)
  float fx = 0, dip = 0, off = 0; // fault: where it meets y = 0, its dip, the slip; dike: x, slant, width
  float x0 = 0, x1 = 0;           // lava: its extent
};
const float SW = 310, SH = 200;   // section units
const int RW = 930, RH = 600;     // pixels of the rendered section
const float BX = 40, BY = 116, BW = 620, BH = 400;   // where it is drawn
const int AIR = -1;

struct Hit { int ev; float x, y; };
}  // namespace

struct LayerCake : GameState {
  std::vector<Ev> evs;
  std::vector<int> order;          // the cards: indices into evs, from top (youngest) to bottom (oldest)
  std::vector<int> wrong;          // marks from the last check (0 ok / 1 wrong / -1 none)
  std::vector<int16_t> owner;      // the event that made each pixel
  Img img, hl; int hlFor = -2;
  int puzzle = 0, checks = 0;
  std::vector<int> got;
  enum Phase { PLAY, RESULT, END } phase = PLAY;
  int drag = -1; float dragY = 0, pressY = 0; bool moved = false; int selected = -1;
  std::string newFind; bool isNew = false;
  float autoT = 0;

  LayerCake() : GameState(LAYERS, 4) {}
  std::string levelName(int i) override {
    static const char* EN[4] = {"Tilted and eroded", "Folds and dikes", "Faults and dikes", "The full story"};
    static const char* DE[4] = {"Gekippt und abgetragen", "Falten und Gänge", "Verwerfungen und Gänge", "Die ganze Geschichte"};
    return L(EN[i], DE[i]);
  }
  std::string levelNote(int i) override {
    static const int n[4] = {6, 8, 9, 11};
    return std::to_string(n[i]) + L(" events · 3 sections", " Ereignisse · 3 Profile");
  }

  /* ---------- the geology ---------- */
  Hit eval(int k, float x, float y) const {
    for (; k >= 0; k--) {
      const Ev& e = evs[k];
      switch (e.kind) {
        case DEPOSIT: {
          if (y > e.top) return {AIR, x, y};
          Hit r = eval(k - 1, x, y);
          return r.ev == AIR ? Hit{k, x, y} : r;
        }
        case LAVAFLOW: {
          float t = e.top - 18 * std::pow(std::max(0.f, std::max(e.x0 + 30 - x, x - (e.x1 - 30)) / 30.f), 2.f);
          if (x < e.x0 || x > e.x1 || y > t) return eval(k - 1, x, y);
          Hit r = eval(k - 1, x, y);
          return r.ev == AIR ? Hit{k, x, y} : r;
        }
        case EROSION:
          if (y > e.top + e.amp * std::sin(x / e.len + e.ph)) return {AIR, x, y};
          break;
        case TILT: {
          float c = std::cos(-e.ang), s = std::sin(-e.ang), dx = x - e.px, dy = y - e.py;
          x = e.px + dx * c - dy * s; y = e.py + dx * s + dy * c;
          break;
        }
        case FOLD: y -= e.amp * std::sin(x / e.len + e.ph); break;
        case FAULT: {
          // the hanging wall (right of the dipping plane) moved down along the plane by off
          float lineX = e.fx + y / std::tan(e.dip);
          if (x > lineX) { x += std::cos(e.dip) * e.off; y += std::sin(e.dip) * e.off; }
          break;
        }
        case DIKE: {
          Hit r = eval(k - 1, x, y);
          float cx = e.fx + y * e.dip;
          if (r.ev != AIR && std::fabs(x - cx) < e.off * (0.85f + 0.15f * std::sin(y * 0.09f))) return {k, x, y};
          return r;
        }
      }
    }
    return {AIR, x, y};
  }
  // the colour of a pixel, with the pattern of its rock in the rock's own coordinates
  void shade(const Hit& h, float& r, float& g, float& b) const {
    if (h.ev == AIR) { r = 0; g = 0; b = 0; return; }
    const Ev& e = evs[h.ev];
    Rgb c = e.kind == DEPOSIT ? RT_COL[e.rock] : e.kind == DIKE ? DIKE_COL : LAVA_COL;
    float k = 1;
    float x = h.x, y = h.y;
    if (e.kind == DEPOSIT) {
      switch (e.rock) {
        case SAND: { float fx = std::fmod(x + (std::fmod(std::floor(y / 4), 2.f)) * 2.5f, 5.f) - 2.5f, fy = std::fmod(y, 4.f) - 2; if (fx * fx + fy * fy < 0.6f) k = 0.62f; break; }
        case SHALE: if (std::fmod(y + 100, 3.2f) < 0.45f) k = 0.72f; if (std::fmod(x + std::floor(y / 3.2f) * 7, 14.f) < 0.5f && std::fmod(y + 100, 3.2f) < 1.6f) k = 0.78f; break;
        case LIME: { float row = std::floor(y / 7); if (std::fmod(y + 700, 7.f) < 0.55f || std::fmod(x + row * 7, 14.f) < 0.55f) k = 0.66f; break; }
        case CONGLO: {
          float gx = std::floor(x / 8), gy = std::floor(y / 7);
          float cx = gx * 8 + 2 + (float)U::hash((int)gx * 31 + (int)gy * 977, 3) * 4, cy = gy * 7 + 2 + (float)U::hash((int)gx * 31 + (int)gy * 977, 4) * 3;
          float rr = 1.5f + (float)U::hash((int)gx * 31 + (int)gy * 977, 5) * 1.8f;
          float d = std::sqrt(U::dist2(x, y, cx, cy));
          if (std::fabs(d - rr) < 0.45f) k = 0.6f; else if (d < rr) k = 1.08f;
          break;
        }
        case SILT: if (std::fmod(y + 100, 4.f) < 0.5f && std::fmod(x, 6.f) < 3) k = 0.7f; break;
        default: if (std::fmod(y + 100, 2.f) < 0.3f) k = 1.5f; break;
      }
    } else if (e.kind == DIKE) {
      float gx = std::fmod(x + 100, 6.f), gy = std::fmod(y + 100, 6.f);
      if ((std::fabs(gx - 3) < 0.45f && std::fabs(gy - 3) < 1.6f) || (std::fabs(gy - 3) < 0.45f && std::fabs(gx - 3) < 1.6f)) k = 0.66f;
    } else {
      float gx = std::fmod(x + 100, 7.f), gy = std::fmod(y + 100, 6.f);
      if (std::fabs(std::fabs(gx - 3.5f) - gy * 0.55f) < 0.4f && gy < 3.5f) k = 1.45f;
    }
    r = c.r / 255.f * k; g = c.g / 255.f * k; b = c.b / 255.f * k;
  }
  void render() {
    owner.assign(RW * RH, AIR);
    std::vector<float> col(RW * RH * 3);
    for (int py = 0; py < RH; py++)
      for (int px = 0; px < RW; px++) {
        float x = (px + 0.5f) / RW * SW, y = SH - (py + 0.5f) / RH * SH;
        Hit h = eval((int)evs.size() - 1, x, y);
        owner[py * RW + px] = (int16_t)h.ev;
        shade(h, col[(py * RW + px) * 3], col[(py * RW + px) * 3 + 1], col[(py * RW + px) * 3 + 2]);
      }
    img.img.create(RW, RH, BL_FORMAT_PRGB32); img.w = RW; img.h = RH;
    BLImageData d; img.img.make_mutable(&d);
    for (int py = 0; py < RH; py++) {
      uint32_t* row = (uint32_t*)((uint8_t*)d.pixel_data + (intptr_t)py * d.stride);
      for (int px = 0; px < RW; px++) {
        int o = owner[py * RW + px];
        if (o == AIR) { row[px] = 0; continue; }
        float* c = &col[(py * RW + px) * 3];
        // contacts between rocks as thin dark lines
        bool edge = false;
        for (int dy = -1; dy <= 1 && !edge; dy++)
          for (int dx = -1; dx <= 1; dx++) {
            int xx = px + dx, yy = py + dy;
            if (xx < 0 || yy < 0 || xx >= RW || yy >= RH) continue;
            int oo = owner[yy * RW + xx];
            if (oo != o) { edge = true; break; }
          }
        float k = edge ? 0.35f : 1;
        int r = (int)U::clamp(c[0] * k * 255, 0, 255), g = (int)U::clamp(c[1] * k * 255, 0, 255), b = (int)U::clamp(c[2] * k * 255, 0, 255);
        row[px] = 0xFF000000u | (uint32_t)r << 16 | (uint32_t)g << 8 | (uint32_t)b;
      }
    }
    hlFor = -2;
  }
  // the highlight of one event: the rock it made, or for deformations and erosion the rocks they affected
  void buildHighlight(int k) {
    hlFor = k;
    if (hl.img.is_empty()) { hl.img.create(RW, RH, BL_FORMAT_PRGB32); hl.w = RW; hl.h = RH; }
    BLImageData d; hl.img.make_mutable(&d);
    bool makes = evs[k].kind == DEPOSIT || evs[k].kind == DIKE || evs[k].kind == LAVAFLOW;
    for (int py = 0; py < RH; py++) {
      uint32_t* row = (uint32_t*)((uint8_t*)d.pixel_data + (intptr_t)py * d.stride);
      for (int px = 0; px < RW; px++) {
        int o = owner[py * RW + px];
        bool on = makes ? o == k : (o != AIR && o < k);
        if (!on) { row[px] = 0x5a000000u; continue; }
        // an outline where the region ends
        bool edge = false;
        for (int dy = -2; dy <= 2 && !edge; dy += 2)
          for (int dx = -2; dx <= 2; dx += 2) {
            int xx = px + dx, yy = py + dy;
            if (xx < 0 || yy < 0 || xx >= RW || yy >= RH) continue;
            int oo = owner[yy * RW + xx];
            bool on2 = makes ? oo == k : (oo != AIR && oo < k);
            if (!on2) { edge = true; break; }
          }
        row[px] = edge ? 0xFFFFD060u : 0;
      }
    }
    // a fault also shows its plane
    if (evs[k].kind == FAULT) {
      const Ev& e = evs[k];
      for (int py = 0; py < RH; py++) {
        float y = SH - (py + 0.5f) / RH * SH;
        float x = e.fx + y / std::tan(e.dip);
        int px = (int)(x / SW * RW);
        for (int dx = -2; dx <= 2; dx++) if (px + dx >= 0 && px + dx < RW) ((uint32_t*)((uint8_t*)d.pixel_data + (intptr_t)py * d.stride))[px + dx] = 0xFFFFD060u;
      }
    }
  }

  /* ---------- a new section ---------- */
  void generate(int lvl) {
    evs.clear();
    std::vector<int> rocks = {SAND, SHALE, LIME, CONGLO, SILT, COAL};
    std::shuffle(rocks.begin(), rocks.end(), U::rngEngine);
    int ri = 0;
    int below = lvl == 3 ? 4 : 3;
    float t = 0;
    for (int i = 0; i < below; i++) { t += below == 4 ? U::rand(28, 34) : U::rand(34, 42); Ev e{DEPOSIT}; e.rock = rocks[ri++]; e.top = t; evs.push_back(e); }
    bool fold = lvl == 1 || lvl == 3;
    if (!fold) { Ev e{TILT}; e.ang = U::rand(0.2f, 0.42f) * (U::chance(0.5f) ? 1 : -1); e.px = SW / 2; e.py = t * 0.5f; evs.push_back(e); }
    else { Ev e{FOLD}; e.amp = U::rand(16, 26); e.len = U::rand(28, 42); e.ph = U::rand(0, 6.28f); evs.push_back(e); }
    Ev er{EROSION}; er.top = t - U::rand(14, 22); er.amp = U::rand(2, 5); er.len = U::rand(12, 22); er.ph = U::rand(0, 6.28f); evs.push_back(er);
    float t2 = er.top + 6;
    for (int i = 0; i < 2; i++) { t2 += U::rand(26, 32); Ev e{DEPOSIT}; e.rock = rocks[ri++ % RTYPES]; e.top = t2; evs.push_back(e); }
    Ev dike{DIKE}; dike.fx = U::rand(90, 220); dike.dip = U::rand(-0.25f, 0.25f); dike.off = U::rand(5, 7);
    Ev fault{FAULT}; fault.dip = U::rand(1.05f, 1.3f); fault.off = U::rand(16, 26);
    // the fault crosses the dike inside the section
    float midY = t2 * 0.5f;
    fault.fx = dike.fx + dike.dip * midY - midY / std::tan(fault.dip) + U::rand(-20, 20);
    if (lvl == 1) evs.push_back(dike);
    if (lvl == 2) { evs.push_back(dike); evs.push_back(fault); }
    if (lvl == 3) {
      evs.push_back(fault); evs.push_back(dike);
      Ev lava{LAVAFLOW}; lava.top = t2 + U::rand(12, 16); lava.x0 = dike.fx + dike.dip * t2 - U::rand(60, 110); lava.x1 = lava.x0 + U::rand(150, 220); evs.push_back(lava);
    }
    render();
    order.resize(evs.size());
    for (size_t i = 0; i < evs.size(); i++) order[i] = (int)i;
    do std::shuffle(order.begin(), order.end(), U::rngEngine); while (correct() == (int)order.size() && order.size() > 1);
    wrong.assign(order.size(), -1);
    checks = 0; drag = -1; selected = -1; autoT = 0; phase = PLAY;
  }
  void start(int lvl) override { puzzle = 0; got.clear(); generate(lvl); }
  std::string label(int k) const {
    const Ev& e = evs[k];
    switch (e.kind) {
      case DEPOSIT: return std::string(L(RT_EN[e.rock], RT_DE[e.rock])) + L(" laid down", " abgelagert");
      case TILT: return L("Tilting of the layers", "Schrägstellung der Schichten");
      case FOLD: return L("Folding", "Faltung");
      case EROSION: return L("Erosion", "Abtragung (Erosion)");
      case FAULT: return L("Fault", "Verwerfung");
      case DIKE: return L("Dike: magma squeezes in", "Gang: Magma dringt ein");
      default: return L("Lava flow", "Lavastrom");
    }
  }
  // the position in the true order (young at the top); equal labels count as the same card
  int correct() const {
    int n = 0;
    for (size_t i = 0; i < order.size(); i++) { int truth = (int)order.size() - 1 - (int)i; if (label(order[i]) == label(truth)) n++; }
    return n;
  }
  void check() {
    checks++;
    int n = (int)order.size();
    for (int i = 0; i < n; i++) wrong[i] = label(order[i]) == label(n - 1 - i) ? 0 : 1;
    if (correct() == n) {
      int st = checks == 1 ? 3 : checks == 2 ? 2 : 1;
      got.push_back(st);
      newFind.clear(); isNew = false;
      for (auto& e : evs) if (e.kind == DEPOSIT && RT_SPEC[e.rock][0] && !Cabinet::has(RT_SPEC[e.rock])) { newFind = RT_SPEC[e.rock]; break; }
      if (newFind.empty()) for (auto& e : evs) if (e.kind == DEPOSIT && RT_SPEC[e.rock][0]) { newFind = RT_SPEC[e.rock]; break; }
      isNew = !Cabinet::has(newFind);
      found(newFind);
      if (!isNew) A::sfx("right");
      phase = RESULT; focus(20);
    } else {
      A::sfx("wrong");
      Gfx::floatText(BX + BW / 2, 560, std::to_string(n - correct()) + L(" cards are in the wrong place", " Karten liegen falsch"), Rgb{255, 190, 160}, 20);
    }
  }
  // the history in words: one sentence per event
  std::string story() const {
    std::string s;
    int n = (int)evs.size();
    for (int k = 0; k < n; k++) {
      const Ev& e = evs[k];
      bool first = k == 0, last = k == n - 1 && e.kind == LAVAFLOW;
      std::string en = first ? "First " : last ? "Finally " : "Then ", de = first ? "Zuerst " : last ? "Zuletzt " : "Dann ";
      switch (e.kind) {
        case DEPOSIT: { std::string r = RT_EN[e.rock]; r[0] = (char)std::tolower(r[0]); en += r + " was laid down."; de += std::string("wurde ") + RT_DE[e.rock] + " abgelagert."; break; }
        case TILT: en += "the layers were tilted."; de += "wurden die Schichten schräggestellt."; break;
        case FOLD: en += "the layers were folded."; de += "wurden die Schichten gefaltet."; break;
        case EROSION: en += "erosion planed them off – the gap in time is an (angular) unconformity."; de += "hobelte die Erosion sie ab – die Zeitlücke ist eine (Winkel-)Diskordanz."; break;
        case FAULT: en += "a fault broke the rocks and one side slid down."; de += "zerbrach eine Verwerfung die Gesteine, und eine Seite rutschte ab."; break;
        case DIKE: en += "magma squeezed up through a crack as a dike."; de += "drang Magma durch einen Riss als Gang empor."; break;
        default: en += "lava flowed over the land."; de += "floss Lava über das Land."; break;
      }
      s += (k ? " " : "") + L(en, de);
    }
    return s;
  }

  /* ---------- play ---------- */
  float cardH() const { return std::min(50.f, 552.f / order.size() - 6); }
  float cardY(int i) const { return 96 + i * (cardH() + 6); }
  int slotAt(float y) const { int i = (int)std::floor((y - 96 + 3) / (cardH() + 6)); return std::clamp(i, 0, (int)order.size() - 1); }
  void moveCard(int from, int to) {
    if (from == to) return;
    int c = order[from];
    order.erase(order.begin() + from);
    order.insert(order.begin() + to, c);
    wrong.assign(order.size(), -1);
    A::sfx("slide", 0.7f);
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
      if (c == 20 || I::hit("confirm")) {
        A::sfx("ok");
        if (++puzzle >= 3) { phase = END; int s = 0; for (int g : got) s += g; finish((int)std::lround(s / 3.f)); A::sfx("done"); focus(30); }
        else generate(level);
      }
      return;
    }
    float mx = I::mouse.x, my = I::mouse.y;
    bool overCards = mx > 720 && mx < 1240 && my > 90 && my < cardY((int)order.size()) ;
    if (I::mouse.clicked && overCards) { drag = slotAt(my); pressY = my; dragY = my - cardY(drag); moved = false; }
    if (drag >= 0) {
      if (std::fabs(my - pressY) > 6) moved = true;
      if (!(I::mouse.buttons & 1)) {
        if (moved) { moveCard(drag, slotAt(my)); selected = -1; }
        else if (selected >= 0 && selected != drag) { moveCard(selected, drag); selected = -1; }
        else { selected = selected == drag ? -1 : drag; A::sfx("tap"); }
        drag = -1;
      }
      return;
    }
    // keyboard and pad: Enter on a card selects it, Enter on another moves it there
    if (c >= 100 && c < 100 + (int)order.size() && !I::mouse.clicked) {
      int i = c - 100;
      if (selected >= 0 && selected != i) { moveCard(selected, i); selected = -1; focus(100 + i); }
      else { selected = selected == i ? -1 : i; A::sfx("tap"); }
    }
    if (c == 10) check();
  }
  void tick(double dt) override {
    if (!Test::autoplay) return;
    autoT += (float)dt;
    if (phase == PLAY && autoT > 1.5f) {
      autoT = 0;
      int n = (int)order.size();
      for (int i = 0; i < n; i++) if (order[i] != n - 1 - i) { int j = (int)(std::find(order.begin(), order.end(), n - 1 - i) - order.begin()); moveCard(j, i); return; }
      check();
    }
    if (phase == RESULT && autoT > 3) { autoT = 0; if (++puzzle >= 3) phase = END; else generate(level); }
  }
  std::string info() override { return "events " + std::to_string(evs.size()) + " correct " + std::to_string(correct()); }

  /* ---------- drawing ---------- */
  void card(Canvas& ctx, int slot, float y, bool lifted) {
    int k = order[slot];
    const Ev& e = evs[k];
    float x = 720, w = 520, h = cardH();
    if (!lifted) region(100 + slot, x, y, w, h);
    bool hov = !lifted && hovered() == 100 + slot && drag < 0;
    bool sel = selected == slot;
    ctx.fillStyle(lifted ? rgba(255, 250, 236, 1) : hov || sel ? rgba(255, 246, 224, 0.98f) : rgba(244, 236, 216, 0.95f));
    ctx.beginPath(); ctx.roundRect(x, y, w, h, 8); ctx.fill();
    int wr = slot < (int)wrong.size() ? wrong[slot] : -1;
    ctx.strokeStyle(sel ? "#e08a1e" : wr == 1 ? "#d0443a" : wr == 0 ? "#4f9e4a" : hov ? "#b88c50" : "rgba(90,70,40,0.4)"); ctx.lineWidth(sel || wr >= 0 ? 3 : 1.5f); ctx.stroke();
    // a swatch: the rock, or a sign for the event
    float sx = x + 12, sy = y + 6, sw = h * 1.3f, sh = h - 12;
    Rgb c = e.kind == DEPOSIT ? RT_COL[e.rock] : e.kind == DIKE ? DIKE_COL : e.kind == LAVAFLOW ? LAVA_COL : Rgb{230, 222, 205};
    ctx.fillStyle(rgba(c.r, c.g, c.b, 1)); ctx.beginPath(); ctx.roundRect(sx, sy, sw, sh, 5); ctx.fill();
    ctx.strokeStyle("rgba(40,30,20,0.6)"); ctx.lineWidth(1.6f);
    float mx = sx + sw / 2, my = sy + sh / 2;
    ctx.beginPath();
    switch (e.kind) {
      case TILT: ctx.moveTo(sx + 6, sy + sh - 4); ctx.lineTo(sx + sw - 6, sy + 4); ctx.moveTo(sx + 6, sy + sh - 12); ctx.lineTo(sx + sw - 14, sy + 4); break;
      case FOLD: for (int i = 0; i <= 12; i++) { float t = i / 12.f; float xx = sx + 4 + t * (sw - 8), yy = my + std::sin(t * 6.28f) * sh * 0.3f; if (i) ctx.lineTo(xx, yy); else ctx.moveTo(xx, yy); } break;
      case EROSION: ctx.moveTo(sx + 4, my + 2); for (int i = 1; i <= 8; i++) ctx.lineTo(sx + 4 + i * (sw - 8) / 8, my + (i % 2 ? -3.f : 3.f)); break;
      case FAULT: ctx.moveTo(mx - 6, sy + sh - 2); ctx.lineTo(mx + 6, sy + 2); ctx.moveTo(sx + 4, my - 4); ctx.lineTo(mx - 2, my - 4); ctx.moveTo(mx + 2, my + 4); ctx.lineTo(sx + sw - 4, my + 4); break;
      default: break;
    }
    ctx.stroke();
    plain(ctx, label(k), sx + sw + 14, y + h / 2, h > 40 ? 17 : 15, "#2c2418", Align::Left, 800, x + w - (sx + sw + 14) - 10);
  }
  void scene(Canvas& ctx) override {
    Gfx::scenery(ctx, "notebook", 0.25f);
    if (picking) return;
    if (phase == END) {
      ctx.fillStyle(rgba(8, 10, 14, 0.45f)); ctx.fillRect(0, 0, W, H);
      panel(ctx, 290, 150, 700, 420, 0.92f);
      title(ctx, L("Three stories told", "Drei Geschichten erzählt"), W / 2, 210, 44);
      int s = 0; for (int g : got) s += g;
      stars(ctx, W / 2, 274, 22, (int)std::lround(s / 3.f));
      for (int i = 0; i < (int)got.size(); i++) { text(ctx, L("Section ", "Profil ") + std::to_string(i + 1), 420 + i * 220.f, 340, 18, "#fff6e6", Align::Center, 800); stars(ctx, 420 + i * 220.f, 372, 10, got[i]); }
      button(ctx, 30, 330, 470, 200, 50, L("AGAIN", "NOCHMAL"), PRIMARY, true, 19);
      button(ctx, 31, 540, 470, 200, 50, L("CHOOSE", "AUSWAHL"), NORMAL, true, 19);
      button(ctx, 32, 750, 470, 200, 50, L("MAIN MENU", "HAUPTMENÜ"), QUIET, true, 19);
      return;
    }
    // the section on a sheet of the notebook
    ctx.fillStyle("rgba(0,0,0,0.25)"); ctx.beginPath(); ctx.roundRect(BX - 14, BY - 50, BW + 28, BH + 120, 10); ctx.fill();
    ctx.fillStyle("#f6efdc"); ctx.beginPath(); ctx.roundRect(BX - 18, BY - 54, BW + 28, BH + 120, 10); ctx.fill();
    title(ctx, L("Cross-section ", "Profil ") + std::to_string(puzzle + 1) + "/3", BX, BY - 26, 26, "#3a3226", Align::Left);
    plain(ctx, L("checks: ", "Prüfungen: ") + std::to_string(checks), BX + BW - 4, BY - 26, 15, "#6a604f", Align::Right, 800);
    ctx.fillStyle("#e9f1f6"); ctx.fillRect(BX, BY, BW, BH);
    ctx.drawImage(img, 0, 0, RW, RH, BX, BY, BW, BH);
    int hov = -1;
    if (drag >= 0) hov = order[drag];
    else { int h = hovered(); if (h >= 100 && h < 100 + (int)order.size()) hov = order[h - 100]; else if (selected >= 0) hov = order[selected]; }
    if (hov >= 0) { if (hlFor != hov) buildHighlight(hov); ctx.drawImage(hl, 0, 0, RW, RH, BX, BY, BW, BH); }
    ctx.strokeStyle("#3a3226"); ctx.lineWidth(2); ctx.strokeRect(BX, BY, BW, BH);
    wrap(ctx, L("Hover over a card to see its event in the section. Drag the cards into order – or click one card, then the place where it belongs.",
                "Fahre über eine Karte, um ihr Ereignis im Profil zu sehen. Ziehe die Karten in die richtige Reihenfolge – oder klicke eine Karte und dann ihren Platz."),
         BX, BY + BH + 22, BW, 19, 14.5f, "#5a503f", Align::Left, 650);
    button(ctx, 10, BX + BW / 2 - 150, 618, 300, 54, L("CHECK THE ORDER", "REIHENFOLGE PRÜFEN"), PRIMARY, drag < 0, 20);
    // the timeline
    text(ctx, L("YOUNGEST", "JÜNGSTES"), 980, 76, 15, "#fff2d8", Align::Center, 800);
    for (int i = 0; i < (int)order.size(); i++) if (i != drag || !moved) card(ctx, i, cardY(i), false);
    text(ctx, L("OLDEST", "ÄLTESTES"), 980, cardY((int)order.size()) + 12, 15, "#fff2d8", Align::Center, 800);
    if (drag >= 0 && moved) {
      int to = slotAt(I::mouse.y);
      ctx.strokeStyle("#ffd060"); ctx.lineWidth(4); ctx.beginPath(); ctx.moveTo(712, cardY(to) - 3 + (to > drag ? cardH() + 6 : 0)); ctx.lineTo(1248, cardY(to) - 3 + (to > drag ? cardH() + 6 : 0)); ctx.stroke();
      card(ctx, drag, I::mouse.y - dragY, true);
    }
    if (phase == RESULT) {
      clearFrame();
      ctx.fillStyle(rgba(8, 10, 14, 0.6f)); ctx.fillRect(0, 0, W, H);
      panel(ctx, 140, 60, 1000, 600, 0.92f);
      title(ctx, L("The story is right!", "Die Geschichte stimmt!"), W / 2, 106, 40, "#c8f0a8");
      stars(ctx, W / 2, 150, 14, got.back());
      wrap(ctx, story(), 180, 192, 920, 24, 17, "#f2efe6", Align::Left, 600);
      if (!newFind.empty()) specCard(ctx, *spec(newFind), 230, 330, 820, 250, isNew);
      button(ctx, 20, W / 2 - 130, 596, 260, 50, puzzle < 2 ? L("NEXT SECTION", "NÄCHSTES PROFIL") : L("FINISH", "ABSCHLIESSEN"), PRIMARY, true, 19);
    }
  }
};

void initLayers() { registerState("game2", new LayerCake()); }
}  // namespace GEO
