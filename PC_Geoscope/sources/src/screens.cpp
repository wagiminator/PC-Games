// GEOSCOPE: drawing helpers, menus, pause; the title with the seven games, the cabinet, the options
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <sstream>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "states.h"
#include "store.h"

namespace I = Input;

namespace GEO {
namespace UI {
/* ---------- drawing helpers ---------- */
void title(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color, Align align) {
  ctx.save();
  ctx.font(700, size, Family::Display); ctx.textAlign(align); ctx.textBaseline(Baseline::Middle);
  ctx.shadow(BLRgba32(0, 0, 0, 180), size * 0.16f);
  ctx.fillStyle(color); ctx.fillText(s, x, y);
  ctx.restore();
}
void text(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color, Align align, int weight) {
  ctx.font(weight, size, Family::Sans); ctx.textAlign(align); ctx.textBaseline(Baseline::Middle);
  ctx.lineJoin(BL_STROKE_JOIN_ROUND); ctx.lineWidth(std::max(3.f, size / 5.5f)); ctx.strokeStyle("rgba(14,16,22,0.75)"); ctx.strokeText(s, x, y);
  ctx.fillStyle(color); ctx.fillText(s, x, y);
}
void plain(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color, Align align, int weight, float maxW) {
  if (maxW > 0) size = fit(ctx, s, maxW, size, weight, "text");
  ctx.font(weight, size, Family::Sans); ctx.textAlign(align); ctx.textBaseline(Baseline::Middle);
  ctx.fillStyle(color); ctx.fillText(s, x, y);
}
// chemical formula: subscript digits (₀..₉) are drawn as small lowered digits, since the fonts lack those glyphs
float formula(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color, Align align, bool draw) {
  std::vector<std::pair<std::string, bool>> runs;
  for (size_t i = 0; i < s.size();) {
    bool sub = i + 2 < s.size() && (unsigned char)s[i] == 0xE2 && (unsigned char)s[i + 1] == 0x82 && (unsigned char)s[i + 2] >= 0x80 && (unsigned char)s[i + 2] <= 0x89;
    std::string c = sub ? std::string(1, (char)('0' + ((unsigned char)s[i + 2] - 0x80))) : std::string(1, s[i]);
    size_t n = sub ? 3 : 1;
    if (!sub) while (i + n < s.size() && ((unsigned char)s[i + n] & 0xC0) == 0x80) c += s[i + n++];
    if (runs.empty() || runs.back().second != sub) runs.push_back({c, sub}); else runs.back().first += c;
    i += n;
  }
  float w = 0;
  for (auto& r : runs) { ctx.font(700, r.second ? size * 0.68f : size, Family::Sans); w += (float)ctx.measureText(r.first); }
  if (!draw) return w;
  float xx = align == Align::Center ? x - w / 2 : align == Align::Right ? x - w : x;
  ctx.textAlign(Align::Left); ctx.textBaseline(Baseline::Middle); ctx.fillStyle(color);
  for (auto& r : runs) {
    ctx.font(700, r.second ? size * 0.68f : size, Family::Sans);
    ctx.fillText(r.first, xx, y + (r.second ? size * 0.28f : 0));
    xx += (float)ctx.measureText(r.first);
  }
  return w;
}
void panel(Canvas& ctx, float x, float y, float w, float h, float a, float r) {
  ctx.fillStyle(rgba(18, 22, 30, a)); ctx.beginPath(); ctx.roundRect(x, y, w, h, r); ctx.fill();
  ctx.strokeStyle("rgba(230,236,245,0.35)"); ctx.lineWidth(1.5); ctx.stroke();
}
float wrap(Canvas& ctx, const std::string& s, float x, float y, float maxW, float lh, float size, const char* col, Align align, int weight, bool outline) {
  ctx.font(weight, size, Family::Sans); ctx.textAlign(align); ctx.textBaseline(Baseline::Middle);
  float yy = y;
  // paragraphs separated by \n
  std::string para;
  std::istringstream lines(s);
  while (std::getline(lines, para)) {
    std::string line, w;
    std::istringstream in(para);
    auto out = [&](const std::string& t) {
      if (outline) { ctx.lineJoin(BL_STROKE_JOIN_ROUND); ctx.lineWidth(std::max(3.f, size / 5.5f)); ctx.strokeStyle("rgba(14,16,22,0.75)"); ctx.strokeText(t, x, yy); }
      ctx.fillStyle(col); ctx.fillText(t, x, yy);
    };
    while (in >> w) {
      std::string t = line.empty() ? w : line + " " + w;
      if (ctx.measureText(t) > maxW && !line.empty()) { out(line); line = w; yy += lh; }
      else line = t;
    }
    if (!line.empty()) out(line);
    yy += lh;
  }
  return yy;
}
bool inRect(float mx, float my, float x, float y, float w, float h) { return mx >= x && mx <= x + w && my >= y && my <= y + h; }

/* ---------- menus ---------- */
void menuInput(Menu& m) {
  int n = (int)m.items.size();
  if (!n) return;
  if (I::hit("up")) { m.sel = (m.sel + n - 1) % n; A::sfx("move", 0.7f); }
  if (I::hit("down")) { m.sel = (m.sel + 1) % n; A::sfx("move", 0.7f); }
  int hi = -1;
  for (int i = 0; i < n; i++) if (inRect(I::mouse.x, I::mouse.y, m.cx - m.w / 2, m.y + i * (m.h + m.gap), m.w, m.h)) hi = i;
  if (I::mouse.moved && hi >= 0 && hi != m.sel) { m.sel = hi; A::sfx("move", 0.7f); }
  Item& it = m.items[m.sel];
  if (it.adjust) {
    if (I::hit("left")) it.adjust(-1);
    if (I::hit("right")) it.adjust(1);
    if (I::mouse.wheel && hi == m.sel) it.adjust(I::mouse.wheel > 0 ? -1 : 1);
  }
  if (I::hit("confirm") || (I::mouse.clicked && hi == m.sel && hi >= 0)) {
    if (it.action) { A::sfx("ok", 0.8f); it.action(); }
    else if (it.adjust) it.adjust(I::mouse.clicked && I::mouse.x < m.cx ? -1 : 1);
  }
}
void menuDraw(Canvas& ctx, Menu& m, float t) {
  for (int i = 0; i < (int)m.items.size(); i++) {
    float y = m.y + i * (m.h + m.gap);
    bool sel = i == m.sel;
    if (sel) {
      ctx.fillStyle(rgba(255, 190, 110, 0.32f + 0.06f * std::sin(t * 4))); ctx.beginPath(); ctx.roundRect(m.cx - m.w / 2, y, m.w, m.h, m.h / 2); ctx.fill();
      ctx.strokeStyle("rgba(255,230,200,0.7)"); ctx.lineWidth(1.5); ctx.stroke();
    }
    text(ctx, m.items[i].label(), m.cx, y + m.h / 2 + 1, sel ? 25 : 23, sel ? "#ffffff" : "#e6e2da", Align::Center, 800);
  }
}

/* ---------- pause ---------- */
int Pause::input() {
  bool start = I::pressed.count("Escape") || I::pressed.count("KeyP") || I::pad.pressed.count(9);
  if (help) { if (start || I::mouse.clicked || I::hit("confirm") || I::hit("back")) { help = false; A::sfx("back"); } return 0; }
  if (start) { A::sfx("ok"); return 1; }
  int c = clicked();
  if (c == 9001) return 1;
  if (c == 9002) { help = true; return 0; }
  if (c == 9003) return 3;
  return 0;
}
void Pause::draw(Canvas& ctx, float) {
  ctx.fillStyle(rgba(8, 10, 14, 0.7f)); ctx.fillRect(0, 0, W, H);
  if (help) {
    if (helpPage) helpPage(ctx);
    text(ctx, L("click or any key: back", "Klick oder Taste: zurück"), W / 2, 694, 16, "#c8cdd6", Align::Center, 600);
    return;
  }
  title(ctx, L("Pause", "Pause"), W / 2, 200, 64);
  button(ctx, 9001, W / 2 - 200, 290, 400, 54, L("GO ON", "WEITER"), PRIMARY, true, 22);
  button(ctx, 9002, W / 2 - 200, 356, 400, 54, L("HOW TO PLAY", "SO GEHT'S"), NORMAL, true, 22);
  button(ctx, 9003, W / 2 - 200, 422, 400, 54, L("MAIN MENU", "HAUPTMENÜ"), NORMAL, true, 22);
}

/* ---------- a specimen card ---------- */
static const char* kindName(int k) {
  switch (k) {
    case MINERAL: return L("Mineral", "Mineral");
    case ROCK: return L("Rock", "Gestein");
    case VOLCANIC: return L("Volcanic", "Vulkanisch");
    default: return L("Deep sea", "Tiefsee");
  }
}
void specCard(Canvas& ctx, const Spec& s, float x, float y, float w, float h, bool isNew) {
  panel(ctx, x, y, w, h, 0.86f, 18);
  float pw = std::min(w * 0.42f, h - 40);
  Gfx::picture(ctx, Gfx::specimen(s.id), x + 20 + pw / 2, y + h / 2, pw, h - 40);
  float tx = x + 40 + pw, tw = w - pw - 64;
  float ty = y + 40;
  if (isNew) { plain(ctx, L("NEW IN THE CABINET", "NEU IM SCHRANK"), tx, ty - 8, 15, "#ffcf6e", Align::Left, 800); ty += 18; }
  plain(ctx, kindName(s.kind), tx, ty, 15, "#9fc4e8", Align::Left, 800);
  title(ctx, nameOf(s), tx, ty + 38, 36, "#fff8ec", Align::Left);
  float yy = ty + 80;
  if (s.m) {
    const MineralData& m = *s.m;
    formula(ctx, m.formula, tx, yy, 18, "#d8dde6", Align::Left);
    yy += 32;
    auto row = [&](const char* k, const std::string& v) {
      plain(ctx, k, tx, yy, 15, "#a9b2c0", Align::Left, 700);
      yy = wrap(ctx, v, tx + 150, yy, tw - 150, 20, 15, "#f2f2f2", Align::Left, 700) + 2;
    };
    std::string hard = m.hMin == m.hMax ? num(m.hMin, m.hMin == std::floor(m.hMin) ? 0 : 1) : num(m.hMin, m.hMin == std::floor(m.hMin) ? 0 : 1) + " – " + num(m.hMax, m.hMax == std::floor(m.hMax) ? 0 : 1);
    row(L("Hardness", "Härte"), hard);
    row(L("Streak", "Strich"), L(m.streakEn, m.streakDe));
    row(L("Luster", "Glanz"), L(m.lusterEn, m.lusterDe));
    row(L("Cleavage", "Spaltbarkeit"), L(m.cleaveEn, m.cleaveDe));
    row(L("Density", "Dichte"), num(m.sg, 2) + " g/cm³");
    yy += 8;
  }
  wrap(ctx, factOf(s), tx, yy, tw, 23, 17, "#ffffff", Align::Left, 600);
}

/* ---------- how to play ---------- */
void howtoPage(Canvas& ctx, int game) {
  panel(ctx, 80, 80, W - 160, 560, 0.9f);
  title(ctx, gameName(game), W / 2, 126, 44);
  const char* en = "", *de = "";
  switch (game) {
    case FIELDLAB:
      en = "An unknown mineral lies on the mat. Use the tools on the left to test it – every test takes a little time – and note what you see.\n"
           "Hardness: fingernail 2.5, copper coin 3.5, glass 5.5, steel file 6.5. Streak plate: the colour of the powder (minerals harder than about 6.5 leave none and scratch the plate). Hand lens: luster, crystal shape, cleavage. Hand: heavy or light. Magnet, acid (does it fizz?), UV lamp (does it glow?).\n"
           "Then open the field guide on the right and pick the mineral. The fewer tests you need, the more stars.";
      de = "Ein unbekanntes Mineral liegt auf der Matte. Teste es mit den Werkzeugen links – jeder Test kostet etwas Zeit – und achte auf das Ergebnis.\n"
           "Härte: Fingernagel 2,5, Kupfermünze 3,5, Glas 5,5, Stahlfeile 6,5. Strichtafel: die Farbe des Pulvers (Minerale härter als etwa 6,5 hinterlassen keinen Strich und ritzen die Tafel). Lupe: Glanz, Kristallform, Spaltbarkeit. Hand: schwer oder leicht. Magnet, Säure (braust es?), UV-Lampe (leuchtet es?).\n"
           "Dann wähle im Bestimmungsbuch rechts das Mineral. Je weniger Tests du brauchst, desto mehr Sterne.";
      break;
    case MICROSCOPE:
      en = "A thin section, 30 micrometres thin, lies under the polarizing microscope. Turn the stage (drag, mouse wheel or A/D) and switch between plane-polarized light (PPL) and crossed polars (XPL).\n"
           "PPL shows colour, pleochroism (colour change while turning) and relief. XPL shows interference colours – low grey for quartz and feldspar, bright blues and greens for olivine, pinks and creams for calcite – and extinction: the grain turns dark every 90°. Twin stripes and the tartan of microcline help, garnet stays black.\n"
           "Click the marked grains and name their minerals, then name the rock.";
      de = "Ein Dünnschliff, 30 Mikrometer dünn, liegt unter dem Polarisationsmikroskop. Drehe den Tisch (ziehen, Mausrad oder A/D) und wechsle zwischen linear polarisiertem Licht (PPL) und gekreuzten Polarisatoren (XPL).\n"
           "PPL zeigt Eigenfarbe, Pleochroismus (Farbwechsel beim Drehen) und Relief. XPL zeigt die Interferenzfarben – niedriges Grau bei Quarz und Feldspat, leuchtendes Blau und Grün bei Olivin, Rosa und Creme bei Calcit – und die Auslöschung: Das Korn wird alle 90° dunkel. Zwillingsstreifen und das Gitter des Mikroklins helfen, Granat bleibt schwarz.\n"
           "Klicke die markierten Körner an und benenne ihre Minerale, dann das Gestein.";
      break;
    case LAYERS:
      en = "The notebook shows a geological cross-section. Each card on the right is one event: a layer laid down, tilting, folding, a fault, erosion, an intrusion or a lava flow.\n"
           "Drag the cards into the timeline, oldest at the bottom. Layers lie on older layers (superposition); whatever cuts through something is younger than it (cross-cutting); an erosion surface cuts the rocks below it. Hover over a card to see where its event is in the section.\n"
           "Check the order: wrong cards are marked. Fewer checks, more stars.";
      de = "Das Feldbuch zeigt ein geologisches Profil. Jede Karte rechts ist ein Ereignis: eine abgelagerte Schicht, Kippung, Faltung, eine Verwerfung, Abtragung, eine Intrusion oder ein Lavastrom.\n"
           "Ziehe die Karten in die Zeitleiste, das Älteste nach unten. Schichten liegen auf älteren Schichten (Lagerungsgesetz); was etwas durchschneidet, ist jünger (Durchschneidungsprinzip); eine Abtragungsfläche schneidet die Gesteine darunter. Fährst du über eine Karte, zeigt das Profil, wo ihr Ereignis liegt.\n"
           "Prüfe die Reihenfolge: Falsche Karten werden markiert. Weniger Prüfungen, mehr Sterne.";
      break;
    case LAVA:
      en = "Lava pours from the vent. Save the houses: draw earth barriers with the left mouse button (they cost earth – see the bar) and cool the front of the flow with water by holding the right button (the pumps need time to refill).\n"
           "Runny basalt (pāhoehoe) is fast and spreads; ʻaʻā and blocky lava are slower but thick and can climb over low walls. Lava cools and stops at its edges – walls only steer it, they never stop a whole eruption. Space speeds up time.";
      de = "Lava strömt aus dem Schlot. Rette die Häuser: Zieh mit der linken Maustaste Erdwälle (sie kosten Erde – siehe Balken) und kühle die Front des Stroms mit Wasser, indem du die rechte Taste hältst (die Pumpen brauchen Zeit zum Nachfüllen).\n"
           "Dünnflüssiger Basalt (Pāhoehoe) ist schnell und breitet sich aus; ʻAʻā- und Blocklava sind langsamer, aber dick und können niedrige Wälle überwinden. Lava kühlt ab und erstarrt an ihren Rändern – Wälle lenken sie nur, einen ganzen Ausbruch halten sie nie auf. Leertaste: Zeitraffer.";
      break;
    case MAGMA:
      en = "Mix a magma and let the volcano erupt. Silica (SiO₂) makes it sticky, dissolved water (H₂O) makes it explosive, heat makes it runny – and too cold, it freezes in the conduit. Add sea water for a steam-blast (phreatomagmatic) eruption.\n"
           "Each order card asks for a kind of eruption or a product. Fulfil it to earn the specimen. The meters show viscosity, gas and the rock you made (from the TAS classification); the eruption shows column height and the Volcanic Explosivity Index (VEI).";
      de = "Mische ein Magma und lass den Vulkan ausbrechen. Kieselsäure (SiO₂) macht es zäh, gelöstes Wasser (H₂O) explosiv, Hitze dünnflüssig – und zu kalt erstarrt es im Schlot. Mit Meerwasser gibt es einen Wasserdampf-Ausbruch (phreatomagmatisch).\n"
           "Jede Auftragskarte verlangt eine Ausbruchsart oder ein Produkt. Erfülle sie, um das Fundstück zu bekommen. Die Anzeigen zeigen Viskosität, Gas und das Gestein (nach der TAS-Klassifikation); der Ausbruch zeigt Säulenhöhe und den Vulkanexplosivitätsindex (VEI).";
      break;
    case WATCH:
      en = "You are on duty at the volcano observatory. Day by day the instruments report: earthquakes (count and depth), tremor, ground inflation (tilt and GPS) and gas (SO₂ and the CO₂/SO₂ ratio).\n"
           "Set the alert level – green, yellow, orange, red – and order the evacuation when you think an eruption is near. Magma rising towards the surface makes shallower quakes, tremor, inflation and more SO₂; but not every unrest ends in an eruption. False alarms cost trust, late warnings cost far more. Space speeds up time.";
      de = "Du hast Dienst im Vulkanobservatorium. Tag für Tag melden die Instrumente: Erdbeben (Anzahl und Tiefe), Tremor, Hebung des Bodens (Neigung und GPS) und Gas (SO₂ und das CO₂/SO₂-Verhältnis).\n"
           "Setze die Warnstufe – grün, gelb, orange, rot – und ordne die Evakuierung an, wenn du einen Ausbruch für nahe hältst. Aufsteigendes Magma erzeugt flachere Beben, Tremor, Hebung und mehr SO₂; aber nicht jede Unruhe endet in einem Ausbruch. Fehlalarme kosten Vertrauen, späte Warnungen viel mehr. Leertaste: Zeitraffer.";
      break;
    default:
      en = "Steer the research vessel: click a target on the map, or use W/A/S/D. The multibeam echo sounder maps a strip of sea floor under the ship – about three to four times as wide as the water is deep, so deep water maps faster.\n"
           "Find the features of the sea floor: seamounts, a ridge with black smokers, a canyon, gas flares at a seep, a nodule field. Once a feature is mapped, stop over it and lower an instrument to take a sample: the dredge for rocks, the grab for things lying on the floor, the corer for mud. Ship time is limited; Space speeds it up.";
      de = "Steuere das Forschungsschiff: Ziel auf der Karte anklicken oder W/A/S/D. Das Fächerecholot kartiert einen Streifen Meeresboden unter dem Schiff – etwa drei- bis viermal so breit, wie das Wasser tief ist; tiefes Wasser kartiert sich also schneller.\n"
           "Finde die Formen des Meeresbodens: Seeberge, einen Rücken mit Schwarzen Rauchern, einen Canyon, Gasfahnen an einer Austrittsstelle, ein Knollenfeld. Ist eine Form kartiert, halte darüber an und lass ein Gerät hinab, um eine Probe zu nehmen: die Dredge für Gestein, den Greifer für alles, was auf dem Boden liegt, das Lot für Schlamm. Die Schiffszeit ist begrenzt; die Leertaste beschleunigt.";
  }
  wrap(ctx, L(en, de), 120, 186, W - 240, 27, 18, "#f2f0ea", Align::Left, 600);
}

/* ---------- the title: the seven games ---------- */
static const char* ICON[GAMES] = {"quartz", "granite", "sandstone", "pahoehoe", "pumice", "bomb", "chimney"};
struct Title : State {
  float t = 0;
  void enter(const Arg&) override {
    t = 0;
    if (A::song() != "title") A::playSong("title", 1.5f, true);
    A::ambience(0, "", 0); A::ambience(1, "", 0); A::ambience(2, "", 0);
    Main::setCursor(true);
    inGame = false; pausedFlag = false;
  }
  void input(double) override {
    int c = clicked();
    if (c >= 0 && c < GAMES) { A::sfx("ok"); A::stopMusic(0.6f); Main::setState(std::string("game") + std::to_string(c)); return; }
    if (c == 100) { A::sfx("ok"); Main::setState("cabinet"); }
    if (c == 101) { A::sfx("ok"); Main::setState("options"); }
    if (c == 102) Main::quit();
    if (c == 103) { Lang::set(!Lang::de()); A::sfx("move"); }
  }
  void update(double dt) override { t += (float)dt; Gfx::fxUpdate((float)dt); }
  void card(Canvas& ctx, int g, float x, float y, float w, float h) {
    bool hov = hovered() == g;
    region(g, x, y, w, h);
    ctx.fillStyle(hov ? rgba(46, 52, 64, 0.95f) : rgba(22, 26, 34, 0.86f)); ctx.beginPath(); ctx.roundRect(x, y, w, h, 16); ctx.fill();
    ctx.strokeStyle(hov ? "rgba(255,200,130,0.95)" : "rgba(230,236,245,0.35)"); ctx.lineWidth(hov ? 2.5 : 1.5); ctx.stroke();
    Gfx::picture(ctx, Gfx::specimen(ICON[g]), x + 54, y + h / 2, 84, 84);
    plain(ctx, gameName(g), x + 106, y + 34, 22, "#fff6e6", Align::Left, 800, w - 106 - 14);
    static const char* TAG_EN[GAMES] = {"identify minerals", "thin sections in polarized light", "put the rock history in order", "steer the lava, save the town", "mix a magma, make it erupt", "read the signs, warn in time", "map the sea floor, take samples"};
    static const char* TAG_DE[GAMES] = {"Minerale bestimmen", "Dünnschliffe im polarisierten Licht", "Erdgeschichte ordnen", "Lava lenken, Ort retten", "Magma mischen, Ausbruch auslösen", "Zeichen deuten, rechtzeitig warnen", "Meeresboden kartieren und beproben"};
    plain(ctx, L(TAG_EN[g], TAG_DE[g]), x + 106, y + 62, 15, "#c9d2de", Align::Left, 700, w - 106 - 12);
    int st = 0; for (int l = 0; l < 8; l++) st += GEO::stars(g, l);
    if (st > 0) plain(ctx, "★ " + std::to_string(st), x + w - 12, y + 13, 13, "#ffd36b", Align::Right, 800);
  }
  void draw(Canvas& ctx) override {
    beginFrame();
    Gfx::scenery(ctx, "title", 0, t, true);
    ctx.fillStyle(linear(0, 0, 0, H).stop(0, "rgba(10,12,18,0.55)").stop(0.25, "rgba(10,12,18,0.25)").stop(1, "rgba(10,12,18,0.55)"));
    ctx.fillRect(0, 0, W, H);
    title(ctx, "Geoscope", W / 2, 66, 80, "#fff6e6");
    text(ctx, L("seven small expeditions into rocks, volcanoes and oceans", "sieben kleine Expeditionen zu Gesteinen, Vulkanen und Ozeanen"), W / 2, 122, 20, "#ffe4c0", Align::Center, 700);
    static const char* HEAD_EN[3] = {"GEOLOGY", "VOLCANOLOGY", "OCEANOGRAPHY"};
    static const char* HEAD_DE[3] = {"GEOLOGIE", "VULKANOLOGIE", "OZEANOGRAFIE"};
    float cw = 370, ch = 96, gx = 18, x0 = W / 2 - (cw * 3 + gx * 2) / 2;
    for (int r = 0; r < 3; r++) {
      float y = 172 + r * 146.f;
      text(ctx, L(HEAD_EN[r], HEAD_DE[r]), x0 + 4, y - 4, 15, r == 0 ? "#b9d7a0" : r == 1 ? "#ffb48a" : "#9fd0ff", Align::Left, 800);
      for (int c = 0; c < 3; c++) {
        int g = r * 3 + c;
        if (r == 2 && c > 0) break;
        card(ctx, g, x0 + c * (cw + gx), y + 12, cw, ch);
      }
    }
    // the cabinet, options, quit in the last row
    float y = 172 + 2 * 146.f + 12;
    float x = x0 + cw + gx;
    {
      bool hov = hovered() == 100;
      region(100, x, y, cw, ch);
      ctx.fillStyle(hov ? rgba(70, 52, 34, 0.96f) : rgba(52, 36, 22, 0.9f)); ctx.beginPath(); ctx.roundRect(x, y, cw, ch, 16); ctx.fill();
      ctx.strokeStyle(hov ? "rgba(255,200,130,0.95)" : "rgba(255,220,170,0.45)"); ctx.lineWidth(hov ? 2.5 : 1.5); ctx.stroke();
      const Spec* fr = Cabinet::fresh.empty() ? nullptr : spec(Cabinet::fresh);
      Gfx::picture(ctx, Gfx::specimen(fr ? fr->id : "labradorite"), x + 54, y + ch / 2, 84, 84, fr ? 1.f : 0.85f);
      plain(ctx, L("The Cabinet", "Der Sammlungsschrank"), x + 106, y + 34, 22, "#fff0dc", Align::Left, 800);
      plain(ctx, std::to_string(Cabinet::count()) + L(" of ", " von ") + std::to_string(Cabinet::total()) + L(" specimens", " Fundstücken"), x + 106, y + 62, 15, "#e8d6bd", Align::Left, 700);
    }
    float bx = x + cw + gx;
    button(ctx, 101, bx, y, cw, 44, L("OPTIONS", "OPTIONEN"), NORMAL, true, 18);
    button(ctx, 102, bx, y + 52, cw, 44, L("QUIT", "BEENDEN"), QUIET, true, 18);
    button(ctx, 103, W - 170, 18, 150, 38, Lang::de() ? "English" : "Deutsch", QUIET, true, 16);
    if (!Cabinet::fresh.empty()) {
      const Spec* s = spec(Cabinet::fresh);
      if (s) text(ctx, L("New in the cabinet: ", "Neu im Schrank: ") + std::string(nameOf(*s)), W / 2, 654, 17, "#ffd890", Align::Center, 800);
    }
    text(ctx, "CC-BY-SA 3.0 wagiminator.github.io", W - 14, H - 14, 13, "#e6e2da", Align::Right, 600);
    cursor(ctx);
  }
};

/* ---------- the cabinet ---------- */
struct CabinetScreen : State {
  float t = 0;
  int tab = 0, open = -1;
  void enter(const Arg&) override { t = 0; open = -1; Main::setCursor(true); if (A::song() != "title") A::playSong("title", 1.5f, true); }
  std::vector<const Spec*> list() const { std::vector<const Spec*> v; for (auto& s : specs()) if (s.kind == tab) v.push_back(&s); return v; }
  void input(double) override {
    int c = clicked();
    if (open >= 0) {
      if (c >= 0 || I::hit("back") || I::mouse.rclicked) { open = -1; A::sfx("back"); }
      return;
    }
    if (I::hit("back") || c == 50) { A::sfx("back"); Main::setState("title"); return; }
    if (c >= 40 && c < 44) { tab = c - 40; A::sfx("move"); }
    if (c >= 0 && c < 40) { auto v = list(); if (c < (int)v.size() && Cabinet::has(v[c]->id)) { open = c; A::sfx("ok"); } else A::sfx("bump", 0.4f); }
  }
  void update(double dt) override { t += (float)dt; }
  void draw(Canvas& ctx) override {
    beginFrame();
    Gfx::scenery(ctx, "cabinet", 0.15f);
    // the painting: brass label (paper 587..694 x 27..60) on the upper beam, green lining 84..1196 x 112..631, lower beam from 660
    const float beamTop = 43.5f, beamBottom = 690, liningY = 371.5f;
    {
      std::string l = L("Collection", "Sammlung");
      float sz = 22;
      ctx.font(700, sz, Family::Display);
      while (ctx.measureText(l) > 96 && sz > 12) { sz -= 1; ctx.font(700, sz, Family::Display); }
      ctx.textAlign(Align::Center); ctx.textBaseline(Baseline::Middle); ctx.fillStyle("#3a2412"); ctx.fillText(l, W / 2 + 0.5f, beamTop);
    }
    static const char* TEN[4] = {"Minerals", "Rocks", "Volcanic", "Deep sea"};
    static const char* TDE[4] = {"Minerale", "Gesteine", "Vulkanisch", "Tiefsee"};
    for (int k = 0; k < 4; k++) {
      std::string l = std::string(L(TEN[k], TDE[k])) + "  " + std::to_string(Cabinet::count(k)) + "/" + std::to_string(Cabinet::total(k));
      // two on each side of the label
      button(ctx, 40 + k, (k < 2 ? 64 : 734) + (k % 2) * 246.f, beamTop - 20, 236, 40, l, k == tab ? TOGGLE_ON : CHOICE, true, 17);
    }
    auto v = list();
    static const int COLS[4] = {8, 7, 4, 5};   // full rows; the fewer specimens, the bigger the tiles
    static const float TILE[4][2] = {{126, 116}, {146, 160}, {200, 190}, {200, 190}};
    int cols = COLS[tab];
    int rows = ((int)v.size() + cols - 1) / cols;
    float sw = TILE[tab][0], sh = TILE[tab][1], gx = 10, gy = 10;
    float x0 = W / 2 - (cols * sw + (cols - 1) * gx) / 2, y0 = liningY - (rows * sh + (rows - 1) * gy) / 2;
    static const char* WHERE_EN[4] = {"Field Lab", "Microscope · Layer Cake", "Magma Kitchen · Lava Barrier", "Ocean Survey"};
    static const char* WHERE_DE[4] = {"Bestimmungslabor", "Mikroskop · Schichtkuchen", "Magmaküche · Lavadamm", "Meeresvermessung"};
    for (int i = 0; i < (int)v.size(); i++) {
      float x = x0 + (i % cols) * (sw + gx), y = y0 + (i / cols) * (sh + gy);
      bool have = Cabinet::has(v[i]->id);
      region(i, x, y, sw, sh);
      bool hov = hovered() == i;
      ctx.fillStyle(have ? (hov ? rgba(40, 70, 52, 0.85f) : rgba(18, 40, 28, 0.7f)) : rgba(10, 18, 14, 0.55f));
      ctx.beginPath(); ctx.roundRect(x, y, sw, sh, 10); ctx.fill();
      ctx.strokeStyle(hov && have ? "rgba(255,214,150,0.9)" : "rgba(200,180,140,0.35)"); ctx.lineWidth(1.5); ctx.stroke();
      if (have) {
        std::string n = nameOf(*v[i]), n2;
        float full = sh > 170 ? 16 : sh > 140 ? 15 : 13, sz = full;
        auto wide = [&](const std::string& q) { ctx.font(800, sz, Family::Sans); return ctx.measureText(q) > sw - 10; };
        if (sh > 170 && wide(n)) {   // room for two lines: split at the space nearest to the middle
          size_t best = std::string::npos;
          for (size_t k = n.find(' '); k != std::string::npos; k = n.find(' ', k + 1))
            if (best == std::string::npos || std::abs((int)k * 2 - (int)n.size()) < std::abs((int)best * 2 - (int)n.size())) best = k;
          if (best != std::string::npos) { n2 = n.substr(best + 1); n = n.substr(0, best); }
        }
        while ((wide(n) || (!n2.empty() && wide(n2))) && sz > 9) sz -= 0.5f;
        float picH = sh - (sh > 170 ? 62 : 38);
        Gfx::picture(ctx, Gfx::specimen(v[i]->id), x + sw / 2, y + 9 + picH / 2, sw - 24, picH);
        if (n2.empty()) plain(ctx, n, x + sw / 2, y + sh - (sh > 170 ? 26 : 14), sz, "#fff4e2", Align::Center, 800);
        else { plain(ctx, n, x + sw / 2, y + sh - 35, sz, "#fff4e2", Align::Center, 800); plain(ctx, n2, x + sw / 2, y + sh - 16, sz, "#fff4e2", Align::Center, 800); }
      } else {
        plain(ctx, "?", x + sw / 2, y + sh * 0.45f, sh * 0.34f, "rgba(220,200,160,0.35)", Align::Center, 800);
      }
    }
    text(ctx, L("found in: ", "zu finden: ") + std::string(L(WHERE_EN[tab], WHERE_DE[tab])), W / 2, beamBottom, 17, "#f0e4cc", Align::Center, 700);
    button(ctx, 50, 64, beamBottom - 20, 150, 40, L("BACK", "ZURÜCK"), QUIET, true, 18);
    if (open >= 0 && open < (int)v.size()) {
      ctx.fillStyle(rgba(6, 8, 10, 0.6f)); ctx.fillRect(0, 0, W, H);
      region(60, 0, 0, W, H);
      specCard(ctx, *v[open], 140, 110, W - 280, 500);
    }
    cursor(ctx);
  }
};

/* ---------- options ---------- */
struct Options : State {
  float t = 0;
  Menu menu;
  static std::string pct(float v) { return std::to_string((int)std::lround(v * 100)) + " %"; }
  Options() {
    menu.items = {
      {[] { return std::string(L("LANGUAGE  ◀ English ▶", "SPRACHE  ◀ Deutsch ▶")); }, nullptr, [](int) { Lang::set(!Lang::de()); A::sfx("move"); }},
      {[] { return std::string(L("MUSIC", "MUSIK")) + "  ◀ " + pct(A::musicVol) + " ▶"; }, nullptr, [](int d) { A::setMusicVol(U::clamp(std::round(A::musicVol * 10 + d) / 10, 0, 1)); A::sfx("move"); }},
      {[] { return std::string(L("SOUNDS", "GERÄUSCHE")) + "  ◀ " + pct(A::sfxVol) + " ▶"; }, nullptr, [](int d) { A::setSfxVol(U::clamp(std::round(A::sfxVol * 10 + d) / 10, 0, 1)); A::sfx("tap"); }},
      {[] { int v = (int)Store::getNum("renderScale", 0); return std::string(L("SHARPNESS", "SCHÄRFE")) + "  ◀ " + (v <= 0 ? std::string(L("auto", "auto")) : v == 1 ? "720p" : "1440p") + " ▶"; }, nullptr,
       [](int d) { int v = (int)Store::getNum("renderScale", 0); v = (v + d + 3) % 3; Store::set("renderScale", (double)v); A::sfx("move"); }},
      {[] { return std::string(L("FULL SCREEN ON / OFF", "VOLLBILD AN / AUS")); }, [] { Main::toggleFullscreen(); }, nullptr},
      {[] { return std::string(L("BACK", "ZURÜCK")); }, [] { Main::setState("title"); }, nullptr}};
    menu.y = 200; menu.w = 620; menu.h = 54; menu.gap = 10;
  }
  void enter(const Arg&) override { t = 0; menu.sel = 0; Main::setCursor(true); }
  void input(double) override { if (I::hit("back")) { A::sfx("back"); Main::setState("title"); return; } menuInput(menu); }
  void update(double dt) override { t += (float)dt; }
  void draw(Canvas& ctx) override {
    beginFrame();
    Gfx::scenery(ctx, "title", 0.55f);
    title(ctx, L("Options", "Optionen"), W / 2, 110, 64);
    menuDraw(ctx, menu, t);
    text(ctx, L("Left / right changes a value · Esc goes back · M: sound off/on · F: full screen", "Links / rechts ändert einen Wert · Esc zurück · M: Ton aus/an · F: Vollbild"), W / 2, 670, 17, "#dfe3ea", Align::Center, 600);
    cursor(ctx);
  }
};

void init() {
  registerState("title", new Title());
  registerState("cabinet", new CabinetScreen());
  registerState("options", new Options());
}
}  // namespace UI
}  // namespace GEO
