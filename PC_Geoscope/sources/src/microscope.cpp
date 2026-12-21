// GEOSCOPE: Under the Microscope – procedural thin sections in plane- and cross-polarized light
// A section is built once per texel: the grain (cells of a Voronoi pattern, phenocrysts, sand grains), its mineral,
// the angle of its optical directions, its retardation and a brightness factor (relief, edges, cleavage, cracks).
// Every turn of the stage then only recolours: PPL = pleochroic colour by cos², XPL = interference colour × sin²(2θ).
// The interference colours come from integrating sin²(πΓ/λ) over the visible spectrum with the CIE colour matching functions.
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <SDL3/SDL.h>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "states.h"

namespace I = Input;

namespace GEO {
using namespace UI;

namespace {
enum Min { QTZ = 0, PLAG, KFS, BIO, MUS, HBL, AUG, OLV, GRT, CAL, OPQ, GLASS, EPOXY, MINS };
struct Optic {
  const char* en; const char* de;
  float c1[3], c2[3];   // linear PPL colours at 0° and 90°
  float relief;         // edge darkening and roughness
  float gmax;           // retardation of a 30 µm section at maximum birefringence (nm)
  bool iso; float tint; // isotropic; how much the own colour masks the interference colour
  const char* noteEn; const char* noteDe;
};
const Optic OPT[MINS] = {
  {"Quartz", "Quarz", {.9f, .9f, .89f}, {.9f, .9f, .89f}, .25f, 270, false, 0,
   "clear, low relief, no cleavage; grey to white in XPL, often with wavy extinction", "klar, niedriges Relief, keine Spaltbarkeit; grau bis weiß unter XPL, oft undulös auslöschend"},
  {"Plagioclase", "Plagioklas", {.88f, .88f, .88f}, {.88f, .88f, .88f}, .25f, 250, false, 0,
   "clear; in XPL stripes of polysynthetic twins (zebra pattern)", "klar; unter XPL Streifen polysynthetischer Zwillinge (Zebramuster)"},
  {"K-feldspar", "Kalifeldspat", {.82f, .77f, .70f}, {.82f, .77f, .70f}, .2f, 190, false, 0,
   "cloudy and slightly brown; grey in XPL, a tartan (microcline) or two halves (Carlsbad twin)", "trüb und leicht bräunlich; grau unter XPL, Gitterung (Mikroklin) oder zwei Hälften (Karlsbader Zwilling)"},
  {"Biotite", "Biotit", {.62f, .46f, .2f}, {.11f, .05f, .02f}, .45f, 1500, false, .75f,
   "brown, changes from pale to dark when turned (pleochroism); one cleavage", "braun, wird beim Drehen hell und dunkel (Pleochroismus); eine Spaltbarkeit"},
  {"Muscovite", "Muskovit", {.9f, .9f, .88f}, {.84f, .84f, .82f}, .45f, 1250, false, 0,
   "colourless flakes with one cleavage; bright second- and third-order colours in XPL", "farblose Blättchen mit einer Spaltbarkeit; leuchtende Farben 2. und 3. Ordnung unter XPL"},
  {"Hornblende", "Hornblende", {.5f, .46f, .2f}, {.08f, .2f, .07f}, .55f, 650, false, .55f,
   "green to brown, two cleavages at 56° and 124°", "grün bis braun, zwei Spaltbarkeiten im Winkel von 56° und 124°"},
  {"Augite (pyroxene)", "Augit (Pyroxen)", {.75f, .72f, .58f}, {.66f, .74f, .6f}, .7f, 750, false, .2f,
   "pale, high relief, cleavages at nearly 90°; second-order colours", "blass, hohes Relief, Spaltbarkeiten fast im rechten Winkel; Farben 2. Ordnung"},
  {"Olivine", "Olivin", {.88f, .9f, .82f}, {.88f, .9f, .82f}, .75f, 1050, false, 0,
   "colourless, high relief, curved cracks; bright second-order colours in XPL", "farblos, hohes Relief, gebogene Risse; leuchtende Farben 2. Ordnung unter XPL"},
  {"Garnet", "Granat", {.84f, .66f, .66f}, {.84f, .66f, .66f}, .9f, 0, true, 0,
   "pinkish, very high relief, cracked; stays black in XPL (isotropic)", "rosa, sehr hohes Relief, rissig; bleibt unter XPL schwarz (isotrop)"},
  {"Calcite", "Calcit", {.92f, .92f, .9f}, {.56f, .52f, .48f}, .5f, 5100, false, 0,
   "twinkles when turned (changing relief); pale pastel colours of very high order; twin lamellae", "„flackert“ beim Drehen (wechselndes Relief); blasse Pastellfarben sehr hoher Ordnung; Zwillingslamellen"},
  {"Opaque ore (magnetite)", "Opakes Erz (Magnetit)", {.015f, .015f, .015f}, {.015f, .015f, .015f}, 0, 0, true, 0,
   "black in every light – ore minerals such as magnetite let no light through", "schwarz in jedem Licht – Erzminerale wie Magnetit lassen kein Licht durch"},
  {"Volcanic glass", "Vulkanisches Glas", {.5f, .33f, .17f}, {.5f, .33f, .17f}, .1f, 0, true, 0,
   "brown glass, black in XPL – the lava cooled too fast to crystallize", "braunes Glas, schwarz unter XPL – die Lava kühlte zu schnell ab, um zu kristallisieren"},
  {"Pore (blue resin)", "Pore (blaues Harz)", {.18f, .36f, .9f}, {.18f, .36f, .9f}, 0, 0, true, 0, "", ""},
};
const int ANSWERS[] = {QTZ, PLAG, KFS, BIO, MUS, HBL, AUG, OLV, GRT, CAL, OPQ, GLASS};
const int NANS = 12;

enum Rock { GRANITE = 0, GABBRO, PERIDOTITE, BASALT, ANDESITE, RHYOLITE, MARBLE, QUARTZITE, SCHIST, GNEISS, SANDSTONE, ROCKS };
const char* ROCK_ID[ROCKS] = {"granite", "gabbro", "peridotite", "basalt", "andesite", "rhyolite", "marble", "quartzite", "schist", "gneiss", "sandstone"};

// value noise in 2D
float vnoise(float x, float y, int seed) {
  float fx = std::floor(x), fy = std::floor(y);
  int ix = (int)fx, iy = (int)fy;
  float tx = x - fx, ty = y - fy;
  tx = tx * tx * (3 - 2 * tx); ty = ty * ty * (3 - 2 * ty);
  auto h = [&](int a, int b) { return (float)U::hash(a * 7919 + b * 104729, seed); };
  float a = h(ix, iy), b = h(ix + 1, iy), c = h(ix, iy + 1), d = h(ix + 1, iy + 1);
  return (a + (b - a) * tx) + ((c + (d - c) * tx) - (a + (b - a) * tx)) * ty;
}
float fbm2(float x, float y, int seed) { return 0.55f * vnoise(x, y, seed) + 0.3f * vnoise(x * 2.1f, y * 2.1f, seed + 1) + 0.15f * vnoise(x * 4.3f, y * 4.3f, seed + 2); }

// the interference colours (linear RGB) for a retardation of 0..4094 nm in steps of 2
float ML[2048][3];
unsigned char toByte(float v) { v = U::clamp(v, 0, 1); return (unsigned char)std::lround(std::pow(v, 1 / 2.2f) * 255); }
unsigned char LUT8[4097];
void buildTables() {
  static bool done = false;
  if (done) return;
  done = true;
  auto g = [](float l, float mu, float s1, float s2) { float s = l < mu ? s1 : s2; float t = (l - mu) / s; return std::exp(-0.5f * t * t); };
  auto xb = [&](float l) { return 1.056f * g(l, 599.8f, 37.9f, 31.0f) + 0.362f * g(l, 442.0f, 16.0f, 26.7f) - 0.065f * g(l, 501.1f, 20.4f, 26.2f); };
  auto yb = [&](float l) { return 0.821f * g(l, 568.8f, 46.9f, 40.5f) + 0.286f * g(l, 530.9f, 16.3f, 31.1f); };
  auto zb = [&](float l) { return 1.217f * g(l, 437.0f, 11.8f, 36.0f) + 0.681f * g(l, 459.0f, 26.0f, 13.8f); };
  auto rgb = [](float X, float Y, float Z, float* o) {
    o[0] = 3.2406f * X - 1.5372f * Y - 0.4986f * Z;
    o[1] = -0.9689f * X + 1.8758f * Y + 0.0415f * Z;
    o[2] = 0.0557f * X - 0.2040f * Y + 1.0570f * Z;
  };
  float SX = 0, SY = 0, SZ = 0;
  for (float l = 380; l <= 780; l += 4) { SX += xb(l); SY += yb(l); SZ += zb(l); }
  float white[3]; rgb(SX / SY, 1, SZ / SY, white);
  for (int i = 0; i < 2048; i++) {
    float G = i * 2.f, X = 0, Y = 0, Z = 0;
    for (float l = 380; l <= 780; l += 4) { float s = std::sin(3.14159265f * G / l); float T = s * s; X += T * xb(l); Y += T * yb(l); Z += T * zb(l); }
    float o[3]; rgb(X / SY, Y / SY, Z / SY, o);
    for (int c = 0; c < 3; c++) ML[i][c] = U::clamp(o[c] / white[c] * 1.2f, 0, 1.1f);
  }
  for (int i = 0; i <= 4096; i++) LUT8[i] = toByte(i / 4096.f);
}

const int N = 1024;   // texels across the section
const float R = 292;  // radius of the field of view on screen
const float CX = 420, CY = 372;

struct Pheno { float x, y, a, b, ang; int shape; int m; };   // shape 0 ellipse, 1 lath, 2 octagon
struct Recipe {
  float cell = 50, aniso = 1, foliation = 0, noiseAmp = 6;
  std::vector<std::pair<int, float>> w, w2;   // mineral weights (w2: the dark bands of a gneiss)
  float band = 0;
  bool clastic = false, groundmass = false;
};
}  // namespace

struct Microscope : GameState {
  // the section
  std::vector<uint8_t> tm, tq, tmul;   // mineral, optic angle (0..255 over 180°), brightness
  std::vector<uint16_t> tg;            // retardation / 2
  std::vector<int> tl;                 // grain label
  std::vector<uint8_t> tgm;            // 1 in the fine groundmass
  Img img; bool dirty = true; int recolourTick = 0;
  float phi = 0; bool xpl = false;
  int rock = 0;
  // the questions
  struct Pin { float x, y; int m; bool solved; };
  std::vector<Pin> pins; int pinSel = 0;
  bool rockStage = false;
  int mistakes = 0;
  std::vector<int> sequence; int secIdx = 0;
  std::vector<int> got;
  enum Phase { PLAY, RESULT, END } phase = PLAY;
  bool isNew = false;
  bool dragging = false; float lastAng = 0;
  float autoT = 0;
  std::vector<std::string> notes;

  Microscope() : GameState(MICROSCOPE, 4) {}
  std::string levelName(int i) override {
    static const char* EN[4] = {"Plutonic rocks", "Volcanic rocks", "Metamorphic rocks", "Mixed bag"};
    static const char* DE[4] = {"Tiefengesteine", "Vulkanische Gesteine", "Metamorphe Gesteine", "Bunt gemischt"};
    return L(EN[i], DE[i]);
  }
  std::vector<int> setOf(int lvl) {
    switch (lvl) {
      case 0: return {GRANITE, GABBRO, PERIDOTITE};
      case 1: return {BASALT, ANDESITE, RHYOLITE};
      case 2: return {MARBLE, QUARTZITE, SCHIST, GNEISS};
      default: return {SANDSTONE, GRANITE, GABBRO, PERIDOTITE, BASALT, ANDESITE, RHYOLITE, MARBLE, QUARTZITE, SCHIST, GNEISS};
    }
  }
  std::string levelNote(int i) override {
    std::string s;
    auto v = setOf(i);
    if (i == 3) return L("sandstone and two of all the others", "Sandstein und zwei aus allen anderen");
    for (size_t k = 0; k < v.size(); k++) { if (k) s += ", "; s += nameOf(*spec(ROCK_ID[v[k]])); }
    return s;
  }
  void start(int lvl) override {
    buildTables();
    auto v = setOf(lvl);
    sequence.clear();
    if (lvl == 3) { sequence.push_back(SANDSTONE); std::vector<int> r(v.begin() + 1, v.end()); std::shuffle(r.begin(), r.end(), U::rngEngine); sequence.push_back(r[0]); sequence.push_back(r[1]); std::shuffle(sequence.begin(), sequence.end(), U::rngEngine); }
    else { std::shuffle(v.begin(), v.end(), U::rngEngine); v.resize(3); sequence = v; }
    secIdx = 0; got.clear();
    if (const char* f = SDL_getenv("GEO_ROCK")) sequence[0] = std::atoi(f);   // test runs: this rock first
    newSection();
  }
  void newSection() {
    rock = sequence[secIdx];
    build(rock, U::randi(1, 1 << 20));
    phase = PLAY; rockStage = false; mistakes = 0; pinSel = 0; xpl = false; phi = 0; dirty = true; autoT = 0;
    notes.assign(pins.size(), "");
    focus(60);
  }

  /* ---------- building a section ---------- */
  Recipe recipe(int r, std::vector<Pheno>& ph, U::Rng& rnd) {
    Recipe c;
    auto add = [&](int n, int m, float a0, float a1, float ratio, int shape) {
      for (int i = 0; i < n; i++) {
        float a = a0 + (float)rnd() * (a1 - a0);
        float rr = 120 + (float)rnd() * 330, an = (float)rnd() * 6.283f;
        ph.push_back({N / 2 + std::cos(an) * rr * ((float)rnd() * 0.5f + 0.5f) * (i == 0 ? 0.3f : 1), N / 2 + std::sin(an) * rr * ((float)rnd() * 0.5f + 0.5f) * (i == 0 ? 0.3f : 1),
                      a, a * ratio * (0.8f + 0.4f * (float)rnd()), (float)rnd() * 3.1416f, shape, m});
      }
    };
    switch (r) {
      case GRANITE: c.cell = 58; c.noiseAmp = 13; c.w = {{QTZ, .32f}, {KFS, .3f}, {PLAG, .25f}, {BIO, .1f}, {MUS, .03f}}; break;
      case GABBRO: c.cell = 62; c.noiseAmp = 12; c.w = {{PLAG, .5f}, {AUG, .34f}, {OLV, .11f}, {OPQ, .05f}}; break;
      case PERIDOTITE: c.cell = 60; c.noiseAmp = 12; c.w = {{OLV, .78f}, {AUG, .17f}, {OPQ, .05f}}; break;
      case BASALT: c.cell = 11; c.groundmass = true; c.noiseAmp = 1.5f; c.w = {{PLAG, .62f}, {OPQ, .1f}, {AUG, .28f}};
        add(6, OLV, 34, 48, .8f, 2); add(6, PLAG, 50, 70, .22f, 1); add(3, AUG, 30, 40, .85f, 2); break;
      case ANDESITE: c.cell = 9; c.groundmass = true; c.noiseAmp = 1.2f; c.w = {{PLAG, .6f}, {GLASS, .3f}, {OPQ, .1f}};
        add(10, PLAG, 38, 58, .42f, 1); add(5, HBL, 36, 50, .34f, 1); add(2, AUG, 26, 34, .85f, 2); break;
      case RHYOLITE: c.cell = 6; c.groundmass = true; c.noiseAmp = 1; c.w = {{GLASS, .6f}, {QTZ, .2f}, {KFS, .2f}};
        add(6, QTZ, 26, 40, .9f, 2); add(5, KFS, 40, 56, .55f, 1); add(2, BIO, 22, 30, .45f, 1); break;
      case MARBLE: c.cell = 50; c.noiseAmp = 3; c.w = {{CAL, 1}}; break;
      case QUARTZITE: c.cell = 42; c.noiseAmp = 9; c.w = {{QTZ, .94f}, {MUS, .06f}}; break;
      case SCHIST: c.cell = 22; c.aniso = 3.2f; c.foliation = (float)rnd() * 3.1416f; c.noiseAmp = 3; c.w = {{MUS, .36f}, {QTZ, .38f}, {BIO, .26f}};
        add(4, GRT, 46, 62, 1, 2); break;
      case GNEISS: c.cell = 30; c.aniso = 2.2f; c.foliation = (float)rnd() * 3.1416f; c.band = 80; c.noiseAmp = 5;
        c.w = {{QTZ, .45f}, {KFS, .3f}, {PLAG, .2f}, {BIO, .05f}}; c.w2 = {{BIO, .45f}, {HBL, .3f}, {PLAG, .15f}, {QTZ, .1f}}; break;
      default: c.clastic = true; c.cell = 130; c.w = {{CAL, 1}}; break;
    }
    return c;
  }
  static int pick(const std::vector<std::pair<int, float>>& w, float h) {
    float s = 0; for (auto& p : w) s += p.second;
    float x = h * s;
    for (auto& p : w) { if (x < p.second) return p.first; x -= p.second; }
    return w.back().first;
  }
  void build(int r, int seed) {
    U::Rng rnd((uint32_t)seed);
    std::vector<Pheno> ph;
    Recipe c = recipe(r, ph, rnd);
    // sand grains: rounded, packed by darts
    std::vector<Pheno> sand;
    if (c.clastic) {
      for (int tries = 0; tries < 6000 && sand.size() < 260; tries++) {
        float x = (float)rnd() * N, y = (float)rnd() * N, a = 22 + (float)rnd() * 22;
        float b = a * (0.7f + 0.3f * (float)rnd());
        bool ok = true;
        for (auto& s : sand) if (U::dist2(x, y, s.x, s.y) < (a + s.a) * (a + s.a) * 0.78f) { ok = false; break; }
        if (ok) sand.push_back({x, y, a, b, (float)rnd() * 3.1416f, 0, (float)rnd() < 0.82f ? QTZ : (float)rnd() < 0.7f ? KFS : OPQ});
      }
    }
    tm.assign(N * N, 0); tq.assign(N * N, 0); tmul.assign(N * N, 255); tg.assign(N * N, 0); tl.assign(N * N, 0); tgm.assign(N * N, 0);
    float fc = std::cos(c.foliation), fs = std::sin(c.foliation);
    bool pores = (seed & 1) == 0;
    for (int y = 0; y < N; y++) {
      for (int x = 0; x < N; x++) {
        float px = (float)x, py = (float)y;
        float nx = px + (vnoise(px / 28, py / 28, seed) - 0.5f) * 2 * c.noiseAmp, ny = py + (vnoise(px / 28 + 50, py / 28 + 50, seed) - 0.5f) * 2 * c.noiseAmp;
        int m = -1, label = 0; float theta = 0, gf = 1, edge = 99; bool gm = false;
        float u = 0, v = 0;  // grain frame, for twins and cleavage
        // phenocrysts and porphyroblasts
        for (int i = (int)ph.size() - 1; i >= 0 && m < 0; i--) {
          const Pheno& p = ph[i];
          float dx = nx - p.x, dy = ny - p.y, cs = std::cos(p.ang), sn = std::sin(p.ang);
          float pu = dx * cs + dy * sn, pv = -dx * sn + dy * cs;
          float au = std::fabs(pu), av = std::fabs(pv);
          bool in = false; float e = 0;
          if (p.shape == 1) { in = au < p.a && av < p.b; e = std::min(p.a - au, p.b - av); }
          else if (p.shape == 2) { float k = au / p.a + av / p.b; in = au < p.a && av < p.b && k < 1.45f; e = std::min({p.a - au, p.b - av, (1.45f - k) * p.b * 0.7f}); }
          else { float k = (pu / p.a) * (pu / p.a) + (pv / p.b) * (pv / p.b); in = k < 1; e = (1 - std::sqrt(k)) * p.b; }
          if (in) { m = p.m; label = 1000000 + i; theta = p.ang + (p.m == PLAG || p.m == HBL ? 0.15f : 0.6f) * (float)(U::hash(i, seed + 9) - 0.5); gf = 0.35f + 0.65f * (float)U::hash(i, seed + 3); edge = e; u = pu; v = pv; }
        }
        for (int i = 0; i < (int)sand.size() && m < 0; i++) {
          const Pheno& p = sand[i];
          float dx = nx - p.x, dy = ny - p.y, cs = std::cos(p.ang), sn = std::sin(p.ang);
          float pu = dx * cs + dy * sn, pv = -dx * sn + dy * cs;
          float k = (pu / p.a) * (pu / p.a) + (pv / p.b) * (pv / p.b);
          if (k < 1) { m = p.m; label = 2000000 + i; theta = (float)U::hash(i, seed + 4) * 3.1416f; gf = 0.3f + 0.7f * (float)U::hash(i, seed + 5); edge = (1 - std::sqrt(k)) * p.b; u = pu; v = pv; }
        }
        if (m < 0) {
          // the matrix: cells of a (stretched) Voronoi pattern
          float qx = (nx * fc + ny * fs) / c.aniso, qy = -nx * fs + ny * fc;
          int cx = (int)std::floor(qx / c.cell), cy = (int)std::floor(qy / c.cell);
          float d1 = 1e9f, d2 = 1e9f; int id = 0; float bsx = 0, bsy = 0;
          for (int j = -1; j <= 1; j++)
            for (int i = -1; i <= 1; i++) {
              int ccx = cx + i, ccy = cy + j, cid = (ccx + 4096) * 8192 + (ccy + 4096);
              float sx = (ccx + 0.1f + 0.8f * (float)U::hash(cid, seed + 11)) * c.cell, sy = (ccy + 0.1f + 0.8f * (float)U::hash(cid, seed + 12)) * c.cell;
              float d = std::sqrt(U::dist2(qx, qy, sx, sy));
              if (d < d1) { d2 = d1; d1 = d; id = cid; bsx = sx; bsy = sy; } else if (d < d2) d2 = d;
            }
          if (c.clastic) {
            // cement: calcite crystals, or open pores filled with blue resin
            bool cal = !pores || vnoise(px / 70, py / 70, seed + 30) > 0.62f;
            m = cal ? CAL : EPOXY; edge = 99;
          } else {
            const auto& w = (c.band > 0 && ((int)std::floor((qy + 9000) / c.band) & 1)) ? c.w2 : c.w;
            m = pick(w, (float)U::hash(id, seed + 13));
            edge = (d2 - d1) * 0.5f * (c.aniso > 1 ? 1.4f : 1);
            if (c.groundmass) {
              // the fine groundmass: plagioclase microlites (thin laths), small ore grains, glass or pyroxene between them
              float la = (float)U::hash(id, seed + 17) * 3.1416f, lc = std::cos(la), ls = std::sin(la);
              float du = (qx - bsx) * lc + (qy - bsy) * ls, dv = -(qx - bsx) * ls + (qy - bsy) * lc;
              int fill = rock == BASALT ? (U::hash(id, seed + 18) < 0.55 ? AUG : GLASS) : GLASS;
              if (m == PLAG) { if (std::fabs(du) < c.cell * 0.95f && std::fabs(dv) < c.cell * 0.2f) edge = std::min(c.cell * 0.95f - std::fabs(du), c.cell * 0.2f - std::fabs(dv)) * 2; else { m = fill; edge = 99; } }
              else if (m == OPQ) { if (!(std::fabs(du) < c.cell * 0.32f && std::fabs(dv) < c.cell * 0.32f)) { m = fill; edge = 99; } }
              else if (m == QTZ || m == KFS) { if (d1 > c.cell * 0.4f) { m = GLASS; edge = 99; } }
              else edge = 99;
            }
          }
          label = id; gm = c.groundmass;
          theta = c.groundmass && m == PLAG ? (float)U::hash(id, seed + 17) * 3.1416f : (float)U::hash(id, seed + 14) * 3.1416f;
          if ((m == BIO || m == MUS) && c.aniso > 1) theta = c.foliation + 0.12f * ((float)U::hash(id, seed + 15) - 0.5f);
          gf = 0.25f + 0.75f * (float)U::hash(id, seed + 16);
          float cs = std::cos(theta), sn = std::sin(theta);
          u = px * cs + py * sn; v = -px * sn + py * cs;
          if (gm && m != PLAG) gf *= 0.45f;
        }
        const Optic& o = OPT[m];
        float th = theta, mul = 1, g = o.gmax * gf;
        // twins and wavy extinction
        if (m == PLAG && !gm) { int s = (int)std::floor(v / (9 + 6 * (float)U::hash(label, 5))); th += (s & 1) ? 0.42f : -0.1f; }
        if (m == KFS) {
          if (r == GRANITE || r == GNEISS) { int a = (int)std::floor(u / 7.f), b = (int)std::floor(v / 7.f); th += ((a ^ b) & 1) ? 0.13f : -0.1f; }
          else if (v > 0) th += 0.5f;
        }
        if (m == CAL) { int s = (int)std::floor((u + v) / 9); if ((s % 5) == 0) th += 0.35f; }
        if (m == QTZ && (r == QUARTZITE || r == GRANITE || r == GNEISS)) th += (vnoise(px / 70, py / 55, seed + 40) - 0.5f) * 0.45f;
        // edges, relief, cleavage, cracks
        float rel = o.relief;
        mul *= 1 - (0.12f + 0.6f * rel) * std::exp(-edge / 1.4f);
        if (rel > 0.4f) mul *= 1 - (vnoise(px / 2.5f, py / 2.5f, seed + 50) - 0.5f) * rel * 0.32f;
        if (m == BIO || m == MUS) { float l = std::fabs(std::sin(v * 1.1f)); if (l < 0.12f) mul *= 0.72f; }
        if (m == HBL) { float c1 = std::fabs(std::sin((u * 0.469f + v * 0.883f) * 0.55f)), c2 = std::fabs(std::sin((u * 0.469f - v * 0.883f) * 0.55f)); if (c1 < 0.07f || c2 < 0.07f) mul *= 0.75f; }
        if (m == AUG) { float c1 = std::fabs(std::sin(u * 0.5f)), c2 = std::fabs(std::sin(v * 0.5f)); if ((c1 < 0.06f || c2 < 0.06f) && vnoise(px / 6, py / 6, seed + 60) > 0.45f) mul *= 0.78f; }
        if (m == CAL) { float c1 = std::fabs(std::sin((u * 0.8f + v * 0.6f) * 0.4f)), c2 = std::fabs(std::sin((u * 0.8f - v * 0.6f) * 0.4f)); if (c1 < 0.05f || c2 < 0.05f) mul *= 0.85f; }
        if (m == OLV || m == GRT) { float n = fbm2(px / 40, py / 40, seed + 70); if (std::fabs(n - 0.5f) < 0.012f) mul *= 0.35f; }
        if (m == KFS) mul *= 0.9f + 0.1f * vnoise(px / 3, py / 3, seed + 80);
        size_t k = (size_t)y * N + x;
        tm[k] = (uint8_t)m;
        float tt = std::fmod(th, 3.14159265f); if (tt < 0) tt += 3.14159265f;
        tq[k] = (uint8_t)std::min(255, (int)(tt / 3.14159265f * 256));
        tg[k] = (uint16_t)U::clamp(g / 2, 0, 2047);
        tmul[k] = (uint8_t)U::clamp(mul * 255, 0, 255);
        tl[k] = label; tgm[k] = gm;
      }
    }
    choosePins(seed);
  }
  // three marked grains of different minerals, well inside their grains, not in the fine groundmass
  void choosePins(int seed) {
    pins.clear();
    std::vector<int> used;
    U::Rng rnd((uint32_t)seed * 3 + 1);
    auto prio = [](int m) { return m == OPQ ? 0 : m == CAL || m == EPOXY ? 1 : 2; };
    struct Cand { int x, y, m; };
    std::vector<Cand> cands;
    for (int t = 0; t < 4000; t++) {
      float a = (float)rnd() * 6.283f, rr = std::sqrt((float)rnd()) * 360;
      int x = (int)(N / 2 + std::cos(a) * rr), y = (int)(N / 2 + std::sin(a) * rr);
      size_t k = (size_t)y * N + x;
      int m = tm[k];
      if (tgm[k] || m == EPOXY || m == GLASS) continue;
      bool inside = true;
      const int D = 14;
      int dd[8][2] = {{D, 0}, {-D, 0}, {0, D}, {0, -D}, {10, 10}, {-10, 10}, {10, -10}, {-10, -10}};
      for (auto& d : dd) { int xx = x + d[0], yy = y + d[1]; if (xx < 0 || yy < 0 || xx >= N || yy >= N || tl[(size_t)yy * N + xx] != tl[k]) { inside = false; break; } }
      if (inside) cands.push_back({x, y, m});
    }
    for (int p = 2; p >= 0 && pins.size() < 3; p--)
      for (auto& c : cands) {
        if (pins.size() >= 3) break;
        if (prio(c.m) != p || std::find(used.begin(), used.end(), c.m) != used.end()) continue;
        bool far = true; for (auto& q : pins) if (U::dist2((float)c.x, (float)c.y, q.x, q.y) < 150 * 150) far = false;
        if (!far) continue;
        used.push_back(c.m); pins.push_back({(float)c.x, (float)c.y, c.m, false});
      }
    // a glassy rock gets its glass as a question too
    if (rock == RHYOLITE && pins.size() < 3) pins.push_back({N / 2.f, N / 2.f, GLASS, false});
  }

  /* ---------- colouring for the current stage angle ---------- */
  void recolour() {
    if (img.img.is_empty() || img.pw() != N) { img.img.create(N, N, BL_FORMAT_PRGB32); img.w = (float)N; img.h = (float)N; }
    BLImageData d; img.img.make_mutable(&d);
    float cosT[256], sinT[256];
    for (int i = 0; i < 256; i++) {
      float th = i / 256.f * 3.14159265f + phi;
      float c = std::cos(th); cosT[i] = c * c;
      float s = std::sin(2 * th); sinT[i] = s * s;
    }
    float mulT[256], mulX[256];
    for (int i = 0; i < 256; i++) { mulT[i] = i / 255.f; mulX[i] = std::pow(i / 255.f, 0.6f); }
    for (int y = 0; y < N; y++) {
      uint32_t* row = (uint32_t*)((uint8_t*)d.pixel_data + (intptr_t)y * d.stride);
      for (int x = 0; x < N; x++) {
        size_t k = (size_t)y * N + x;
        const Optic& o = OPT[tm[k]];
        float r, g, b;
        if (!xpl) {
          float c = cosT[tq[k]], mm = mulT[tmul[k]];
          r = (o.c1[0] + (o.c2[0] - o.c1[0]) * c) * mm; g = (o.c1[1] + (o.c2[1] - o.c1[1]) * c) * mm; b = (o.c1[2] + (o.c2[2] - o.c1[2]) * c) * mm;
        } else if (o.iso) {
          r = g = b = tm[k] == GLASS ? 0.004f : 0.006f;
        } else {
          const float* ml = ML[tg[k]];
          float s = sinT[tq[k]] * mulX[tmul[k]];
          float c = cosT[tq[k]];
          float tr = 1, tgc = 1, tb = 1;
          if (o.tint > 0) {
            float pr = o.c1[0] + (o.c2[0] - o.c1[0]) * c, pg = o.c1[1] + (o.c2[1] - o.c1[1]) * c, pb = o.c1[2] + (o.c2[2] - o.c1[2]) * c;
            float n = std::max({pr, pg, pb, 0.05f});
            tr = 1 - o.tint + o.tint * pr / n; tgc = 1 - o.tint + o.tint * pg / n; tb = 1 - o.tint + o.tint * pb / n;
          }
          r = ml[0] * s * tr; g = ml[1] * s * tgc; b = ml[2] * s * tb;
        }
        int ir = LUT8[(int)(U::clamp(r, 0, 1) * 4096)], ig = LUT8[(int)(U::clamp(g, 0, 1) * 4096)], ib = LUT8[(int)(U::clamp(b, 0, 1) * 4096)];
        row[x] = 0xFF000000u | (uint32_t)ir << 16 | (uint32_t)ig << 8 | (uint32_t)ib;
      }
    }
    dirty = false;
  }

  /* ---------- play ---------- */
  void pinScreen(const Pin& p, float& sx, float& sy) const {
    float dx = (p.x - N / 2.f) * (R / (N / 2.f)), dy = (p.y - N / 2.f) * (R / (N / 2.f));
    float c = std::cos(phi), s = std::sin(phi);
    sx = CX + dx * c - dy * s; sy = CY + dx * s + dy * c;
  }
  void rotate(float a) { phi += a; dirty = true; }
  void answerMineral(int m) {
    if (pinSel < 0 || pinSel >= (int)pins.size() || pins[pinSel].solved) return;
    Pin& p = pins[pinSel];
    if (m == p.m) {
      p.solved = true; notes[pinSel] = L(OPT[m].noteEn, OPT[m].noteDe);
      A::sfx("right");
      float sx, sy; pinScreen(p, sx, sy); Gfx::burst(sx, sy, Rgb{190, 255, 170}, 22, 140);
      int nx = -1; for (int i = 0; i < (int)pins.size(); i++) if (!pins[i].solved) { nx = i; break; }
      if (nx >= 0) pinSel = nx; else { rockStage = true; focus(300); }
    } else {
      mistakes++; A::sfx("wrong");
      Gfx::floatText(1010, 640, L("Not this mineral – look again", "Nicht dieses Mineral – schau noch einmal"), Rgb{255, 180, 160}, 20);
    }
  }
  void answerRock(int r) {
    if (r == rock) {
      isNew = !Cabinet::has(ROCK_ID[rock]);
      found(ROCK_ID[rock]);
      if (!isNew) A::sfx("right");
      int st = mistakes == 0 ? 3 : mistakes <= 2 ? 2 : mistakes <= 4 ? 1 : 0;
      got.push_back(st);
      phase = RESULT; focus(20);
    } else {
      mistakes++; A::sfx("wrong");
      Gfx::floatText(1010, 640, L("Not this rock – check the minerals and the texture", "Nicht dieses Gestein – achte auf Minerale und Gefüge"), Rgb{255, 180, 160}, 18);
    }
  }
  void play(double dt) override {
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
        secIdx++;
        if (secIdx >= (int)sequence.size()) {
          phase = END; int s = 0; for (int g : got) s += g;
          finish((int)std::lround((float)s / got.size())); A::sfx("done"); focus(30);
        } else newSection();
      }
      return;
    }
    // the stage
    float mx = I::mouse.x, my = I::mouse.y;
    bool inView = U::dist2(mx, my, CX, CY) < R * R;
    if (I::mouse.clicked && inView) {
      int hit = -1;
      for (int i = 0; i < (int)pins.size(); i++) { float sx, sy; pinScreen(pins[i], sx, sy); if (U::dist2(mx, my, sx, sy) < 22 * 22) hit = i; }
      if (hit >= 0 && !rockStage) { pinSel = hit; A::sfx("tap"); }
      else { dragging = true; lastAng = std::atan2(my - CY, mx - CX); }
    }
    if (dragging) {
      if (!(I::mouse.buttons & 1)) dragging = false;
      else { float a = std::atan2(my - CY, mx - CX); float d = U::angDiff(a, lastAng); if (std::fabs(d) > 1e-4f) rotate(d); lastAng = a; }
    }
    if (I::mouse.wheel && inView) rotate(I::mouse.wheel * 0.0873f);
    float rs = 1.1f * (float)dt;
    if (I::keyHeld({"KeyA", "KeyQ"}) || I::pad.buttons[4]) rotate(-rs);
    if (I::keyHeld({"KeyD", "KeyE"}) || I::pad.buttons[5]) rotate(rs);
    if (I::pressed.count("KeyX") || I::pad.pressed.count(3) || c == 50 || c == 51) {
      bool want = c == 50 ? false : c == 51 ? true : !xpl;
      if (want != xpl) { xpl = want; dirty = true; A::sfx("slide", 0.6f); }
    }
    if (c >= 60 && c < 60 + (int)pins.size() && !rockStage) { pinSel = c - 60; A::sfx("tap"); }
    if (!rockStage && c >= 100 && c < 100 + NANS) answerMineral(ANSWERS[c - 100]);
    if (rockStage && c >= 300 && c < 300 + ROCKS) answerRock(c - 300);
  }
  void tick(double dt) override {
    if (!Test::autoplay) return;
    autoT += (float)dt;
    if (phase == PLAY) {
      rotate(0.5f * (float)dt);
      if (autoT > 1.6f && !xpl) { xpl = true; dirty = true; }
      if (autoT > 2.6f) {
        autoT = 1.7f;
        if (!rockStage) answerMineral(pins[pinSel].m); else answerRock(rock);
      }
    } else if (phase == RESULT && autoT > 2.5f) { autoT = 0; secIdx++; if (secIdx < (int)sequence.size()) newSection(); else { phase = END; } }
  }
  std::string info() override { return std::string(ROCK_ID[rock]) + (xpl ? " XPL" : " PPL") + " pins " + std::to_string(pins.size()); }

  /* ---------- drawing ---------- */
  void view(Canvas& ctx) {
    // the colours follow the stage at up to 30 Hz (the picture itself turns every frame)
    if (dirty && (++recolourTick % 2 == 0 || img.img.is_empty())) recolour();
    // the light of the field
    ctx.save(); ctx.translate(CX, CY); ctx.rotate(phi);
    ctx.drawImage(img, 0, 0, N, N, -R, -R, 2 * R, 2 * R);
    ctx.restore();
    // the eyepiece: black around the round field, a soft vignette, the crosshair
    ctx.strokeStyle("#07080a"); ctx.lineWidth(R * 0.5f); ctx.beginPath(); ctx.arc(CX, CY, R * 1.25f - 1, 0, U::TAU); ctx.stroke();
    ctx.fillStyle(radial(CX, CY, R * 0.78f, CX, CY, R).stop(0, "rgba(0,0,0,0)").stop(1, "rgba(0,0,0,0.55)"));
    ctx.beginPath(); ctx.arc(CX, CY, R, 0, U::TAU); ctx.fill();
    ctx.strokeStyle(xpl ? "rgba(255,255,255,0.35)" : "rgba(0,0,0,0.4)"); ctx.lineWidth(1);
    ctx.beginPath(); ctx.moveTo(CX - R, CY); ctx.lineTo(CX + R, CY); ctx.moveTo(CX, CY - R); ctx.lineTo(CX, CY + R); ctx.stroke();
    ctx.strokeStyle("rgba(160,150,130,0.9)"); ctx.lineWidth(10); ctx.beginPath(); ctx.arc(CX, CY, R + 5, 0, U::TAU); ctx.stroke();
    ctx.strokeStyle("rgba(40,36,30,1)"); ctx.lineWidth(3); ctx.beginPath(); ctx.arc(CX, CY, R + 11, 0, U::TAU); ctx.stroke();
    // degree marks of the stage
    for (int d = 0; d < 360; d += 10) {
      float a = d * 0.017453f + phi, r0 = R + 16, r1 = R + (d % 30 ? 24 : 32);
      ctx.strokeStyle("rgba(230,220,200,0.7)"); ctx.lineWidth(d % 90 ? 1.2f : 2.5f);
      ctx.beginPath(); ctx.moveTo(CX + std::cos(a) * r0, CY + std::sin(a) * r0); ctx.lineTo(CX + std::cos(a) * r1, CY + std::sin(a) * r1); ctx.stroke();
    }
    // the marked grains
    static const char* LET[3] = {"A", "B", "C"};
    for (int i = 0; i < (int)pins.size(); i++) {
      float sx, sy; pinScreen(pins[i], sx, sy);
      bool on = i == pinSel && !rockStage;
      ctx.strokeStyle(pins[i].solved ? "rgba(170,255,150,0.95)" : on ? "rgba(255,210,90,1)" : "rgba(255,255,255,0.9)");
      ctx.lineWidth(on ? 3.5f : 2.5f);
      ctx.beginPath(); ctx.arc(sx, sy, 15, 0, U::TAU); ctx.stroke();
      ctx.fillStyle("rgba(10,12,16,0.75)"); ctx.beginPath(); ctx.roundRect(sx + 13, sy - 30, 22, 22, 6); ctx.fill();
      text(ctx, LET[i], sx + 24, sy - 19, 15, pins[i].solved ? "#b8ffa8" : "#ffffff", Align::Center, 800);
    }
    int deg = (int)std::lround(std::fmod(phi * 57.2958f, 360.f)); if (deg < 0) deg += 360;
    plain(ctx, L("stage ", "Tisch ") + std::to_string(deg) + "°", CX - R - 10, CY + R + 22, 15, "#e8e2d6", Align::Left, 800);
    plain(ctx, L("drag, wheel or A/D: turn · X: PPL/XPL", "Ziehen, Mausrad oder A/D: drehen · X: PPL/XPL"), CX + R + 10, CY + R + 22, 14, "#c9c2b4", Align::Right, 700);
  }
  void side(Canvas& ctx) {
    float x = 770, w = 480;
    panel(ctx, x, 24, w, 672, 0.84f);
    plain(ctx, L("Thin section ", "Dünnschliff ") + std::to_string(secIdx + 1) + L(" of ", " von ") + std::to_string(sequence.size()), x + 22, 54, 20, "#fff6e6", Align::Left, 800);
    plain(ctx, L("mistakes: ", "Fehler: ") + std::to_string(mistakes), x + w - 22, 54, 15, mistakes ? "#ffb8a0" : "#a8d8a0", Align::Right, 800);
    button(ctx, 50, x + 22, 80, 215, 42, L("PPL  plain light", "PPL  einfach"), xpl ? CHOICE : TOGGLE_ON, true, 16);
    button(ctx, 51, x + 243, 80, 215, 42, L("XPL  crossed polars", "XPL  gekreuzt"), xpl ? TOGGLE_ON : CHOICE, true, 16);
    static const char* LET[3] = {"A", "B", "C"};
    float y = 140;
    for (int i = 0; i < (int)pins.size(); i++) {
      float h = pins[i].solved ? 66 : 38;
      region(60 + i, x + 16, y, w - 32, h);
      bool on = i == pinSel && !rockStage;
      ctx.fillStyle(on ? rgba(90, 74, 40, 0.7f) : pins[i].solved ? rgba(40, 70, 44, 0.55f) : rgba(255, 255, 255, 0.06f));
      ctx.beginPath(); ctx.roundRect(x + 16, y, w - 32, h, 8); ctx.fill();
      plain(ctx, std::string(LET[i]), x + 30, y + 19, 18, "#ffffff", Align::Left, 800);
      plain(ctx, pins[i].solved ? L(OPT[pins[i].m].en, OPT[pins[i].m].de) : L("which mineral?", "welches Mineral?"), x + 58, y + 19, 17, pins[i].solved ? "#c8f6b8" : "#d8d2c6", Align::Left, 800, w - 90);
      if (pins[i].solved) wrap(ctx, notes[i], x + 58, y + 40, w - 90, 16, 13, "#d8e6d0", Align::Left, 600);
      y += h + 6;
    }
    y += 8;
    if (!rockStage) {
      plain(ctx, L("Grain ", "Korn ") + std::string(LET[std::max(0, pinSel)]) + L(" is …", " ist …"), x + 22, y + 10, 16, "#ffd890", Align::Left, 800);
      y += 26;
      for (int i = 0; i < NANS; i++) {
        float bx = x + 22 + (i % 2) * 222, by = y + (i / 2) * 44;
        button(ctx, 100 + i, bx, by, 214, 38, L(OPT[ANSWERS[i]].en, OPT[ANSWERS[i]].de), NORMAL, true, 14.5f);
      }
    } else {
      plain(ctx, L("And the rock is …", "Und das Gestein ist …"), x + 22, y + 10, 16, "#ffd890", Align::Left, 800);
      y += 26;
      for (int i = 0; i < ROCKS; i++) {
        float bx = x + 22 + (i % 2) * 222, by = y + (i / 2) * 40;
        button(ctx, 300 + i, bx, by, 214, 34, nameOf(*spec(ROCK_ID[i])), NORMAL, true, 15);
      }
    }
  }
  void scene(Canvas& ctx) override {
    Gfx::scenery(ctx, "microscope", 0.62f);
    if (picking) return;
    if (phase == END) {
      ctx.fillStyle(rgba(8, 10, 14, 0.4f)); ctx.fillRect(0, 0, W, H);
      panel(ctx, 240, 110, 800, 500, 0.9f);
      title(ctx, L("Sections done", "Schliffe geschafft"), W / 2, 170, 46);
      int s = 0; for (int g : got) s += g;
      stars(ctx, W / 2, 232, 22, (int)std::lround((float)s / std::max<size_t>(1, got.size())));
      for (int i = 0; i < (int)sequence.size(); i++) {
        float x = 300 + i * 230.f, y = 290;
        Gfx::picture(ctx, Gfx::specimen(ROCK_ID[sequence[i]]), x + 100, y + 70, 130, 120);
        text(ctx, nameOf(*spec(ROCK_ID[sequence[i]])), x + 100, y + 154, 17, "#fff6e6", Align::Center, 800);
        if (i < (int)got.size()) stars(ctx, x + 100, y + 184, 9, got[i]);
      }
      button(ctx, 30, 300, 530, 220, 50, L("AGAIN", "NOCHMAL"), PRIMARY, true, 19);
      button(ctx, 31, 530, 530, 220, 50, L("CHOOSE SET", "AUSWAHL"), NORMAL, true, 19);
      button(ctx, 32, 760, 530, 220, 50, L("MAIN MENU", "HAUPTMENÜ"), QUIET, true, 19);
      return;
    }
    view(ctx);
    side(ctx);
    if (phase == RESULT) {
      clearFrame();
      ctx.fillStyle(rgba(8, 10, 14, 0.6f)); ctx.fillRect(0, 0, W, H);
      title(ctx, L("Well observed!", "Gut beobachtet!"), W / 2, 70, 40, "#c8f0a8");
      specCard(ctx, *spec(ROCK_ID[rock]), 140, 110, 1000, 470, isNew);
      stars(ctx, W / 2, 610, 14, got.back());
      button(ctx, 20, W / 2 - 130, 636, 260, 52, secIdx + 1 < (int)sequence.size() ? L("NEXT SECTION", "NÄCHSTER SCHLIFF") : L("FINISH", "ABSCHLIESSEN"), PRIMARY, true, 19);
    }
  }
};

void initMicroscope() { registerState("game1", new Microscope()); }
}  // namespace GEO
