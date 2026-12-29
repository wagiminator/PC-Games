// COLD BEARING: title, options, how to play
#include <cmath>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "store.h"

namespace I = Input;

namespace CB {
using namespace UI;

// deep water at night: the layer, a boat, its ping, and far away something that is not empty water
void seaPicture(Canvas& ctx, float t) {
  static BLImage back; static double k0 = 0;
  double k = ctx.scale();
  if (k0 != k) {
    k0 = k; back.create((int)std::lround(W * k), (int)std::lround(H * k), BL_FORMAT_PRGB32);
    Canvas c; c.begin(back, k);
    c.fillStyle(linear(0, 0, 0, H).stop(0, "#1c5560").stop(0.30, "#0f3640").stop(0.31, "#0b2730").stop(1, "#04090c")); c.fillRect(0, 0, W, H);
    for (int i = 0; i < 9; i++) {                       // light from above
      float x = 90 + i * 150 + 50 * (float)U::hash(i, 2), w = 26 + 60 * (float)U::hash(i, 3);
      c.beginPath(); c.moveTo(x, 0); c.lineTo(x + w, 0); c.lineTo(x + w * 2.2f - 160, 420); c.lineTo(x - w - 160, 420); c.closePath();
      c.fillStyle(linear(0, 0, 0, 420).stop(0, rgba(150, 225, 220, 0.10f)).stop(1, rgba(150, 225, 220, 0))); c.fill();
    }
    c.beginPath(); c.moveTo(0, H);                      // the ground
    for (int i = 0; i <= 64; i++) { float x = i * 20.f; c.lineTo(x, 640 - 34 * std::sin(x * 0.0047f + 0.6f) - 13 * std::sin(x * 0.017f) - 7 * (float)U::hash(i, 9)); }
    c.lineTo(W, H); c.closePath(); c.fillStyle(linear(0, 590, 0, H).stop(0, "#0a1a1f").stop(1, "#030607")); c.fill();
    c.end();
  }
  ctx.c.save(); ctx.c.reset_transform(); ctx.c.blit_image(BLPointI(0, 0), back); ctx.c.restore();
  for (int l = 0; l < 3; l++) {                         // the layer trembles
    ctx.beginPath(); for (int i = 0; i <= 80; i++) { float x = i * 16.f, y = 222 + l * 5 + std::sin(x * 0.012f + t * 0.5f + l) * 4 + std::sin(x * 0.031f - t * 0.33f) * 2.5f; if (i) ctx.lineTo(x, y); else ctx.moveTo(x, y); }
    ctx.strokeStyle(rgba(150, 215, 215, 0.26f - l * 0.07f)); ctx.lineWidth(1.6); ctx.stroke();
  }
  auto sub = [&](float x, float y, float s, float dir, BLRgba32 col, BLRgba32 rim) {
    ctx.save(); ctx.translate(x, y); ctx.scale(s * dir, s);
    auto hull = [&] {
      ctx.beginPath(); ctx.moveTo(-150, 2); ctx.bezierCurveTo(-120, -15, -80, -20, -30, -20); ctx.lineTo(-22, -20); ctx.lineTo(-18, -46); ctx.lineTo(28, -46); ctx.lineTo(36, -20); ctx.lineTo(100, -20); ctx.bezierCurveTo(140, -20, 158, -8, 158, 2);
      ctx.bezierCurveTo(158, 14, 138, 21, 100, 21); ctx.lineTo(-40, 21); ctx.bezierCurveTo(-90, 20, -125, 12, -150, 2); ctx.closePath(); };
    hull(); ctx.fillStyle(col); ctx.fill(); ctx.strokeStyle(rim); ctx.lineWidth(1.6 / s * 0.8); ctx.stroke();
    ctx.beginPath(); ctx.moveTo(-150, 2); ctx.lineTo(-166, -22); ctx.lineTo(-152, -22); ctx.lineTo(-132, -4); ctx.closePath(); ctx.moveTo(-150, 4); ctx.lineTo(-164, 26); ctx.lineTo(-150, 26); ctx.lineTo(-130, 10); ctx.closePath(); ctx.fillStyle(col); ctx.fill();
    ctx.beginPath(); ctx.moveTo(2, -46); ctx.lineTo(2, -66); ctx.moveTo(12, -46); ctx.lineTo(12, -58); ctx.strokeStyle(col); ctx.lineWidth(3); ctx.stroke();
    float a = std::sin(t * 9) * 13; ctx.beginPath(); ctx.moveTo(-160, 2 - a); ctx.lineTo(-160, 2 + a); ctx.lineWidth(3); ctx.stroke();
    ctx.restore(); };
  float x = 930 + 14 * std::sin(t * 0.13f), y = 350 + 4 * std::sin(t * 0.4f);
  // every nine seconds a ping runs through the water; when it meets the other boat, that boat is visible for a moment
  float p = std::fmod(t, 9.f), r = p * 190, ex = 690, ey = 598, d = std::hypot(ex - x, ey - y), hit = p - d / 190;
  for (int i = 0; i < 3; i++) { float q = r - i * 13; if (q < 8 || q > 1100) continue; float a = U::clamp(0.62f - q / 1500, 0, 1) / (1 + i * 1.3f); ctx.strokeStyle(rgba(242, 178, 84, a)); ctx.lineWidth(2.6 - i * 0.6); ctx.beginPath(); ctx.arc(x + 120, y, q, 0, U::TAU); ctx.stroke(); }
  float see = hit > 0 ? std::exp(-hit * 0.75f) : 0;
  sub(ex, ey, 0.62f, 1, rgba(4, 11, 14, 0.35f + 0.55f * see), rgba(242, 178, 84, 0.04f + 0.8f * see));
  sub(x, y, 1.12f, -1, css("#071317"), rgba(130, 196, 200, 0.5f));
  for (int i = 0; i < 26; i++) { float bx = (float)U::hash(i, 21) * W, by = std::fmod((float)U::hash(i, 22) * 760 - t * (6 + 9 * (float)U::hash(i, 23)) + 7600, 760.f); ctx.fillStyle(rgba(170, 220, 220, 0.05f + 0.13f * (float)U::hash(i, 24))); ctx.beginPath(); ctx.arc(bx + 6 * std::sin(t * 0.4f + i), by, 1 + 1.6f * (float)U::hash(i, 25), 0, U::TAU); ctx.fill(); }
}

void helpPage(Canvas& ctx, float x, float y, float w, float h) {
  panel(ctx, x, y, w, h, 12);
  label(ctx, T("HOW TO PLAY", "ANLEITUNG"), x + 32, y + 36, 28, AMBER);
  struct P { const char *h, *t; };
  const P L[] = {
    {T("The idea", "Worum es geht"), T("Battleships, but both ships move and nobody says \"miss\". You never see the enemy, you only hear him. Two hits sink a boat.", "Schiffe versenken, nur fahren beide Schiffe und keiner sagt „daneben“. Du siehst den Gegner nie, du hörst ihn nur. Zwei Treffer versenken ein Boot.")},
    {T("Listening", "Horchen"), T("The hydrophone points where the mouse points. Use headphones: what is right of it sounds on the right. The screen above on the right shows all directions at once, the newest second on top. The faster you go, the less you hear.", "Das Horchgerät zeigt dorthin, wo die Maus ist. Nimm Kopfhörer: Was rechts davon liegt, klingt rechts. Der Schirm oben rechts zeigt alle Richtungen zugleich, das Neueste oben. Je schneller du fährst, desto weniger hörst du.")},
    {T("Bearings", "Peilen"), T("A right-click draws a line towards a noise. Two lines from two places cross where he is. Drag with the right button to draw a guess with course and speed, it sails on by itself.", "Ein Rechtsklick zieht eine Linie zum Geräusch. Zwei Linien von zwei Orten kreuzen sich dort, wo er ist. Ziehen mit rechts zeichnet eine Vermutung mit Kurs und Fahrt, sie fährt von selbst weiter.")},
    {T("Ping", "Ping"), T("Every echo becomes a cross: the enemy, but also wrecks, whales and freighters. What stays in place for two pings is a wreck. And he now knows where you are.", "Jedes Echo wird ein Kreuz: der Gegner, aber auch Wracks, Wale und Frachter. Was bei zwei Pings am selben Fleck liegt, ist ein Wrack. Und er weiß jetzt, wo du bist.")},
  };
  const P R[] = {
    {T("The layer", "Die Schicht"), T("At 60 metres cold water begins. Hardly any sound gets through, and torpedoes stay on their side. Tinted water is too shallow for diving.", "In 60 Metern beginnt kaltes Wasser. Da kommt kaum Schall durch, und Torpedos bleiben auf ihrer Seite. Getöntes Wasser ist zu flach zum Tauchen.")},
    {T("Torpedoes", "Torpedos"), T("Press T, choose above or below the layer (E or mouse wheel), click. A torpedo runs straight there and looks for the loudest thing nearby. You have eight.", "T drücken, über oder unter der Schicht wählen (E oder Mausrad), klicken. Der Torpedo läuft gerade dorthin und sucht das Lauteste in der Nähe. Du hast acht.")},
    {T("When one comes for you", "Wenn einer auf dich zuläuft"), T("Change depth, drop a decoy, get out of its way. Standing still is quiet, but it is still standing.", "Tiefe wechseln, Köder aussetzen, ausweichen. Stillstehen ist leise, aber eben auch still.")},
    {T("Keys", "Tasten"), T("Left-click: sail there · right-click: bearing\nW S engine · A D rudder · E layer · Space ping\nT torpedo · C decoy · X erase · Tab time ×4\nEsc pause · F full screen · M mute\nGamepad: stick pointer, A sail, B bearing, X torpedo, Y ping, LB layer, RB decoy, RT time, cross engine and rudder", "Linksklick: dorthin fahren · Rechtsklick: Peilung\nW S Maschine · A D Ruder · E Schicht · Leertaste Ping\nT Torpedo · C Köder · X Radieren · Tab Zeit ×4\nEsc Pause · F Vollbild · M Ton aus\nGamepad: Stick Zeiger, A fahren, B Peilung, X Torpedo, Y Ping, LB Schicht, RB Köder, RT Zeit, Kreuz Maschine und Ruder")},
  };
  float cw = (w - 96) / 2;
  auto col = [&](const P* p, float cx) { float yy = y + 66; for (int i = 0; i < 4; i++) { label(ctx, p[i].h, cx, yy + 9, 17, CREAM); yy = box(ctx, p[i].t, cx, yy + 23, cw, y + h - yy - 30, 16.5f, "#c9cdbf") + 15; } };
  col(L, x + 32); col(R, x + 64 + cw);
}

namespace {
struct Title : State {
  float t = 0;
  void enter(const Arg&) override { A::sea(false); A::music("title", 1.8f); focus(Store::getBool("trained", false) ? 2 : 1); }
  void update(double dt) override { t += (float)dt; }
  void input(double) override {
    int c = clicked(); if (c < 0) return;
    A::sfx("tick", 0.6f);
    if (c == 1) Main::setState("room", {"", "", 3});
    else if (c >= 2 && c <= 4) Main::setState("room", {"", "", c - 2});
    else if (c == 5) Main::setState("help");
    else if (c == 6) Main::setState("options");
    else if (c == 7) Main::quit();
  }
  void draw(Canvas& ctx) override {
    seaPicture(ctx, t);
    label(ctx, "COLD BEARING", 80, 106, 96, "#f3dfb6");
    text(ctx, T("You never see him. You only hear him.", "Du siehst ihn nie. Du hörst ihn nur."), 84, 190, 24, "#d5e2dc", Align::Left, 500);
    button(ctx, 1, 84, 240, 420, 50, T("TRAINING", "AUSBILDUNG"), Store::getBool("trained", false) ? NORMAL : PRIMARY, true, 22);
    const char* who[3] = {T("Loud and impatient. Loves full speed.", "Laut und ungeduldig. Liebt volle Fahrt."), T("Careful. Knows the layer and decoys.", "Vorsichtig. Kennt die Schicht und Köder."), T("Rarely heard. Knows every wreck here.", "Selten zu hören. Kennt hier jedes Wrack.")};
    for (int i = 0; i < 3; i++) {
      float y = 304 + i * 78; region(2 + i, 84, y, 420, 68); bool hov = hovered() == 2 + i;
      ctx.beginPath(); ctx.roundRect(84, y, 420, 68, 6); ctx.fillStyle(rgba(hov ? 58 : 18, hov ? 44 : 30, hov ? 18 : 34, 0.9f)); ctx.fill(); ctx.strokeStyle(hov ? css(AMBER) : css("#465558")); ctx.lineWidth(hov ? 2 : 1.3); ctx.stroke();
      label(ctx, captainName(i), 102, y + 23, 21, CREAM); text(ctx, who[i], 102, y + 49, 16, "#b9c3bb", Align::Left, 500, 384);
      int win = (int)Store::getNum("win" + std::to_string(i), 0), lost = (int)Store::getNum("lost" + std::to_string(i), 0);
      if (win + lost) text(ctx, std::to_string(win) + " : " + std::to_string(lost), 488, y + 23, 17, AMBER, Align::Right, 700);
    }
    button(ctx, 5, 84, 544, 134, 46, T("HELP", "ANLEITUNG"), NORMAL, true, 17); button(ctx, 6, 227, 544, 134, 46, T("OPTIONS", "OPTIONEN"), NORMAL, true, 17); button(ctx, 7, 370, 544, 134, 46, T("QUIT", "BEENDEN"), NORMAL, true, 17);
    text(ctx, T("Best with headphones.", "Am besten mit Kopfhörern."), 84, 618, 17, "#a9b8b2", Align::Left, 500);
    text(ctx, "CC-BY-SA 3.0   wagiminator.github.io", 84, 690, 14, "#7f908b", Align::Left, 500); text(ctx, "Version " CB_VERSION, 1200, 690, 14, "#7f908b", Align::Right, 500);
  }
};
struct Help : State {
  float t = 0;
  void update(double dt) override { t += (float)dt; }
  void input(double) override { if (clicked() == 1 || I::hit("back")) { A::sfx("tick", 0.6f); Main::setState("title"); } }
  void draw(Canvas& ctx) override { seaPicture(ctx, t); ctx.fillStyle(rgba(4, 8, 10, 0.55f)); ctx.fillRect(0, 0, W, H); helpPage(ctx, 90, 30, 1100, 600); button(ctx, 1, 540, 648, 200, 50, T("BACK", "ZURÜCK"), PRIMARY); }
};
struct Options : State {
  float t = 0;
  void update(double dt) override { t += (float)dt; }
  void input(double) override {
    int c = clicked();
    if (c == 1 || I::hit("back")) { A::sfx("tick", 0.6f); Main::setState("title"); return; }
    auto step = [](float v, int d) { return U::clamp(std::round(v * 10 + d) / 10, 0, 1); };
    if (c == 2 || c == 3) A::setMusicVol(step(A::musicVol, c == 2 ? -1 : 1));
    if (c == 4 || c == 5) { A::setSfxVol(step(A::sfxVol, c == 4 ? -1 : 1)); A::sfx("echo", 0.9f); }
    if (c == 6) Main::toggleFullscreen();
    if (c == 7) setEnglish(!english);
    if (c == 6 || c == 7) A::sfx("tick", 0.6f);
  }
  void draw(Canvas& ctx) override {
    seaPicture(ctx, t); panel(ctx, 340, 130, 600, 440, 12); label(ctx, T("OPTIONS", "OPTIONEN"), 640, 178, 32, AMBER, Align::Center);
    auto bar = [&](int id, float y, const char* n, float v) {
      text(ctx, n, 380, y + 22, 21, CREAM, Align::Left, 600, 210); button(ctx, id, 600, y, 44, 44, "–", NORMAL, v > 0.01f, 22); button(ctx, id + 1, 856, y, 44, 44, "+", NORMAL, v < 0.99f, 22);
      for (int i = 0; i < 10; i++) { ctx.fillStyle(i < std::lround(v * 10) ? css(AMBER) : css("#26343a")); ctx.fillRect(656 + i * 19.2f, y + 10, 14, 24); } };
    bar(2, 226, T("Music", "Musik"), A::musicVol); bar(4, 290, T("Sea and voices", "Meer und Stimmen"), A::sfxVol);
    text(ctx, T("Full screen", "Vollbild"), 380, 376, 21, CREAM); button(ctx, 6, 600, 354, 300, 44, Main::isFullscreen() ? T("ON", "AN") : T("OFF", "AUS"), NORMAL, true, 18);
    text(ctx, T("Language", "Sprache"), 380, 440, 21, CREAM); button(ctx, 7, 600, 418, 300, 44, english ? "ENGLISH" : "DEUTSCH", NORMAL, true, 18);
    button(ctx, 1, 540, 496, 200, 50, T("BACK", "ZURÜCK"), PRIMARY);
  }
};
}  // namespace
void initMenus() { registerState("title", new Title); registerState("help", new Help); registerState("options", new Options); }
}  // namespace CB
