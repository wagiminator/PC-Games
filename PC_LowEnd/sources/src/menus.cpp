// LOW END: the title (the rehearsal room), the gigs, the workshop for the bass, the bass input with the tuner and
// the calibration, the options and the help pages
#include <algorithm>
#include <cmath>
#include "audio.h"
#include "band.h"
#include "bassin.h"
#include "game.h"
#include "input.h"
#include "states.h"
#include "store.h"

namespace I = Input;

namespace LE {
using namespace UI;

/* ---------- small icons for the game cards ---------- */
static void icon(Canvas& ctx, int g, float x, float y) {
  ctx.save(); ctx.translate(x, y);
  ctx.lineWidth(3); ctx.strokeStyle("#ffe2b0"); ctx.fillStyle("#ffe2b0");
  switch (g) {
    case LOCKIN:   // a bass drum with a beater
      ctx.beginPath(); ctx.arc(0, 4, 24, 0, U::TAU); ctx.stroke(); ctx.beginPath(); ctx.arc(0, 4, 9, 0, U::TAU); ctx.fill();
      ctx.beginPath(); ctx.moveTo(-26, -24); ctx.lineTo(-6, -2); ctx.stroke(); break;
    case ROOTS:    // a chord symbol with a dot on a string
      plain(ctx, "Am", -4, -6, 26, "#ffe2b0", Align::Center, 800);
      ctx.beginPath(); ctx.moveTo(-26, 20); ctx.lineTo(26, 20); ctx.stroke(); ctx.beginPath(); ctx.arc(8, 20, 6, 0, U::TAU); ctx.fill(); break;
    case WALK:     // four steps up a staircase
      for (int i = 0; i < 4; i++) { ctx.beginPath(); ctx.arc(-21 + i * 14.f, 18 - i * 11.f, 5, 0, U::TAU); ctx.fill(); }
      ctx.beginPath(); ctx.moveTo(-26, 26); ctx.lineTo(28, 26); ctx.stroke(); break;
    case RUSH:     // a piece of neck with dots
      for (int i = 0; i < 4; i++) { ctx.beginPath(); ctx.moveTo(-26, -15 + i * 10.f); ctx.lineTo(26, -15 + i * 10.f); ctx.stroke(); }
      ctx.fillStyle("#ff9a5a"); ctx.beginPath(); ctx.arc(-8, -5, 6, 0, U::TAU); ctx.fill(); ctx.beginPath(); ctx.arc(12, 15, 6, 0, U::TAU); ctx.fill(); break;
    case EAR:      // headphones
      ctx.beginPath(); ctx.arc(0, 4, 20, 3.4f, 6.02f); ctx.stroke();
      ctx.beginPath(); ctx.roundRect(-26, 2, 11, 20, 4); ctx.fill(); ctx.beginPath(); ctx.roundRect(15, 2, 11, 20, 4); ctx.fill(); break;
    case PEDALS:   // a stompbox
      ctx.beginPath(); ctx.roundRect(-18, -24, 36, 48, 5); ctx.stroke();
      ctx.beginPath(); ctx.arc(-7, -12, 4, 0, U::TAU); ctx.arc(7, -12, 4, 0, U::TAU); ctx.fill(); ctx.beginPath(); ctx.arc(0, 12, 6, 0, U::TAU); ctx.stroke(); break;
    default:       // faders
      for (int i = 0; i < 3; i++) { float fx = -16 + i * 16.f; ctx.beginPath(); ctx.moveTo(fx, -24); ctx.lineTo(fx, 24); ctx.stroke(); ctx.fillRect(fx - 7, -14 + i * 12.f, 14, 7); }
  }
  ctx.restore();
}

/* ---------- the title ---------- */
struct Title : State {
  float t = 0, toastT = 0;
  std::vector<std::string> toast;
  void enter(const Arg&) override {
    t = 0; Main::setCursor(true); inGame = false; Band::stop(0.1f);
    if (A::song() != "title") A::playSong("title", 1.0f, true);
    // what the stars won since the last visit
    int seen = (int)Store::getNum("seenStars", 0), now = totalStars();
    toast.clear();
    if (now > seen) {
      for (size_t v = 1; v < venues().size(); v++) if (venues()[v].needs > seen && venues()[v].needs <= now) toast.push_back(std::string(L("New stage: ", "Neue Bühne: ")) + L(venues()[v].en, venues()[v].de));
      for (int i = 0; i < colorCount(); i++) if (colorNeeds(i) > seen && colorNeeds(i) <= now) toast.push_back(std::string(L("New colour for your bass: ", "Neue Farbe für deinen Bass: ")) + colorName(i));
      for (int i = 1; i < 4; i++) if (shapeNeeds(i) > seen && shapeNeeds(i) <= now) toast.push_back(L("A new body shape in the workshop", "Eine neue Korpusform in der Werkstatt"));
      Store::set("seenStars", (double)now);
      if (!toast.empty()) { toastT = 5; A::sfx("unlock"); }
    }
  }
  void input(double) override {
    int c = clicked();
    if (c >= 0 && c < GAMES) { A::sfx("ok"); Main::setState("game" + std::to_string(c)); }
    if (c == 100) { A::sfx("ok"); Main::setState("gigs"); }
    if (c == 101) { A::sfx("ok"); Main::setState("workshop"); }
    if (c == 102) { A::sfx("ok"); Main::setState("setup"); }
    if (c == 103) { A::sfx("ok"); Main::setState("options"); }
    if (c == 104 || I::hit("back")) Main::quit();
    if (c == 105) { Lang::set(!Lang::de()); A::sfx("move"); }
  }
  void update(double dt) override { t += (float)dt; toastT = std::max(0.f, toastT - (float)dt); }
  void card(Canvas& ctx, int g, float x, float y, float w, float h) {
    region(g, x, y, w, h);
    bool hov = hovered() == g;
    ctx.fillStyle(hov ? rgba(56, 40, 52, 0.95f) : rgba(24, 18, 26, 0.86f)); ctx.beginPath(); ctx.roundRect(x, y, w, h, 14); ctx.fill();
    ctx.strokeStyle(hov ? "rgba(255,150,90,0.95)" : "rgba(255,220,200,0.3)"); ctx.lineWidth(hov ? 2.5 : 1.4); ctx.stroke();
    icon(ctx, g, x + 42, y + h / 2);
    static const char* TAG_EN[GAMES] = {"play in the pocket", "roots to the chords", "build a walking line", "find the notes", "intervals and chords", "build your sound", "find what's wrong"};
    static const char* TAG_DE[GAMES] = {"im Groove spielen", "Grundtöne zu Akkorden", "eine Basslinie bauen", "Töne finden", "Intervalle und Akkorde", "deinen Sound bauen", "Fehler finden"};
    plain(ctx, gameName(g), x + 82, y + 30, 20, "#fff2e6", Align::Left, 800, w - 96);
    plain(ctx, L(TAG_EN[g], TAG_DE[g]), x + 82, y + 56, 14, "#d8c8c8", Align::Left, 700, w - 96);
    int st = 0; for (int l = 0; l < 8; l++) st += stars(g, l);
    if (st > 0) plain(ctx, "★ " + std::to_string(st), x + w - 10, y + 12, 12.5f, "#ffd36b", Align::Right, 800);
  }
  void draw(Canvas& ctx) override {
    beginFrame();
    Gfx::scenery(ctx, "title", 0, t, true);
    ctx.fillStyle(linear(0, 0, 0, H).stop(0, "rgba(14,8,14,0.55)").stop(0.3, "rgba(14,8,14,0.3)").stop(1, "rgba(14,8,14,0.6)"));
    ctx.fillRect(0, 0, W, H);
    title(ctx, "LOW END", 450, 64, 84, "#fff0e0");
    text(ctx, L("seven games for the bass – groove, neck, ear and sound", "sieben Spiele für den Bass – Groove, Griffbrett, Gehör und Sound"), 450, 124, 18, "#ffd8b8", Align::Center, 700);
    static const char* HEAD_EN[3] = {"GROOVE", "NECK & EAR", "SOUND & BAND"};
    static const char* HEAD_DE[3] = {"GROOVE", "GRIFFBRETT & GEHÖR", "KLANG & BAND"};
    static const int ROWS[3][3] = {{LOCKIN, ROOTS, WALK}, {RUSH, EAR, -1}, {PEDALS, SOUNDCHECK, -1}};
    float cw = 270, ch = 92, gx = 14, x0 = 40;
    for (int r = 0; r < 3; r++) {
      float y = 170 + r * 150.f;
      text(ctx, L(HEAD_EN[r], HEAD_DE[r]), x0 + 4, y - 4, 14, r == 0 ? "#ff9a7a" : r == 1 ? "#ffd27a" : "#9ad8ff", Align::Left, 800);
      for (int c = 0; c < 3; c++) if (ROWS[r][c] >= 0) card(ctx, ROWS[r][c], x0 + c * (cw + gx), y + 10, cw, ch);
    }
    // the right column: gigs, my bass, input
    float rx = 900, rw = 340;
    int v = venueReached();
    region(100, rx, 150, rw, 150);
    bool hv = hovered() == 100;
    ctx.fillStyle(hv ? rgba(70, 34, 40, 0.95f) : rgba(40, 18, 24, 0.9f)); ctx.beginPath(); ctx.roundRect(rx, 150, rw, 150, 14); ctx.fill();
    ctx.strokeStyle(hv ? "rgba(255,150,90,0.95)" : "rgba(255,200,180,0.35)"); ctx.lineWidth(hv ? 2.5 : 1.4); ctx.stroke();
    Gfx::picture(ctx, Gfx::painting(venues()[v].bg), rx + 70, 225, 110, 120);
    plain(ctx, L("GIGS", "AUFTRITTE"), rx + 138, 180, 22, "#fff2e6", Align::Left, 800);
    plain(ctx, L(venues()[v].en, venues()[v].de), rx + 138, 210, 15, "#ffd8b8", Align::Left, 700, rw - 150);
    plain(ctx, "★ " + std::to_string(totalStars()), rx + 138, 240, 17, "#ffd36b", Align::Left, 800);
    if (v + 1 < (int)venues().size()) plain(ctx, L("next stage at ", "nächste Bühne ab ") + std::to_string(venues()[v + 1].needs) + "★", rx + 138, 268, 12.5f, "#c8b8b0", Align::Left, 700, rw - 150);
    region(101, rx, 314, rw, 130);
    bool hb = hovered() == 101;
    ctx.fillStyle(hb ? rgba(56, 40, 52, 0.95f) : rgba(24, 18, 26, 0.86f)); ctx.beginPath(); ctx.roundRect(rx, 314, rw, 130, 14); ctx.fill();
    ctx.strokeStyle(hb ? "rgba(255,150,90,0.95)" : "rgba(255,220,200,0.3)"); ctx.lineWidth(hb ? 2.5 : 1.4); ctx.stroke();
    Draw::bass(ctx, rx + 210, 392, 0.34f, -0.12f, look());
    plain(ctx, L("MY BASS", "MEIN BASS"), rx + 16, 336, 18, "#fff2e6", Align::Left, 800);
    button(ctx, 102, rx, 458, rw, 46, BassIn::active() ? std::string(L("BASS INPUT: ", "BASS-EINGANG: ")) + (BassIn::faking() ? std::string("test") : BassIn::deviceName()) : L("CONNECT YOUR BASS · TUNER", "BASS ANSCHLIESSEN · STIMMGERÄT"), BassIn::active() ? TOGGLE_ON : NORMAL, true, 15);
    button(ctx, 103, rx, 516, rw, 46, L("OPTIONS", "OPTIONEN"), NORMAL, true, 17);
    button(ctx, 104, rx, 574, rw, 46, L("QUIT", "BEENDEN"), QUIET, true, 17);
    button(ctx, 105, W - 170, 22, 150, 40, Lang::de() ? "English" : "Deutsch", QUIET, true, 16);
    text(ctx, "CC-BY-SA 3.0 wagiminator.github.io", W - 8, H - 10, 11, "rgba(255,255,255,0.55)", Align::Right, 600);
    if (toastT > 0) {
      float a = std::min(1.f, toastT * 2), n = (float)std::min<size_t>(toast.size(), 3);
      float h = 50 + n * 24, y = std::max(H - h - 8, 590.f);
      ctx.globalAlpha(a);
      ctx.fillStyle(rgba(40, 24, 18, 0.95f)); ctx.beginPath(); ctx.roundRect(40, y, 820, h, 14); ctx.fill();
      ctx.strokeStyle("rgba(255,200,120,0.8)"); ctx.lineWidth(2); ctx.stroke();
      plain(ctx, L("UNLOCKED", "FREIGESCHALTET"), 64, y + 24, 15, "#ffd36b", Align::Left, 800);
      for (int i = 0; i < (int)n; i++) plain(ctx, "★ " + toast[i] + (i == 2 && toast.size() > 3 ? "  (+" + std::to_string(toast.size() - 3) + ")" : ""), 64, y + 50 + i * 24, 15, "#fff2e6", Align::Left, 700, 770);
      ctx.globalAlpha(1);
    }
    cursor(ctx);
  }
};

/* ---------- the gigs ---------- */
struct Gigs : State {
  float t = 0;
  void enter(const Arg&) override { t = 0; Main::setCursor(true); inGame = false; if (A::song() != "career") A::playSong("career", 1.0f, true); }
  void input(double) override {
    int c = clicked();
    if (I::hit("back") || c == 50) { A::sfx("back"); Main::setState("title"); return; }
    if (c >= 0 && c < (int)venues().size()) {
      if (totalStars() >= venues()[c].needs) { A::sfx("ok"); Main::setState("game0", Arg{"gig", c}); }
      else A::sfx("bump");
    }
  }
  void update(double dt) override { t += (float)dt; }
  void draw(Canvas& ctx) override {
    beginFrame();
    Gfx::scenery(ctx, venues()[venueReached()].bg, 0.55f, t, true);
    title(ctx, L("Gigs", "Auftritte"), W / 2, 60, 56);
    text(ctx, L("Stars from all games open the next stage. A gig is three songs in a row in front of the crowd.", "Sterne aus allen Spielen öffnen die nächste Bühne. Ein Auftritt sind drei Songs hintereinander vor Publikum."), W / 2, 108, 16, "#ffe0c8", Align::Center, 700);
    int stTot = totalStars();
    for (int i = 0; i < (int)venues().size(); i++) {
      float x = 60 + (i % 3) * 395.f, y = 140 + (i / 3) * 250.f, w = 370, h = 230;
      bool open = stTot >= venues()[i].needs;
      region(i, x, y, w, h);
      bool hov = hovered() == i;
      ctx.fillStyle(rgba(16, 10, 16, 0.9f)); ctx.beginPath(); ctx.roundRect(x, y, w, h, 14); ctx.fill();
      Gfx::picture(ctx, Gfx::painting(venues()[i].bg), x + w / 2, y + 82, w - 20, 146, open ? 1 : 0.25f);
      ctx.strokeStyle(hov && open ? "rgba(255,150,90,0.95)" : "rgba(255,220,200,0.3)"); ctx.lineWidth(hov ? 3 : 1.4f); ctx.beginPath(); ctx.roundRect(x, y, w, h, 14); ctx.stroke();
      plain(ctx, L(venues()[i].en, venues()[i].de), x + 16, y + 178, 19, open ? "#fff2e6" : "#8a8080", Align::Left, 800, w - 120);
      if (open) stars(ctx, x + w - 52, y + 178, 9, gigStars(i));
      else plain(ctx, std::to_string(venues()[i].needs) + " ★ " + L("needed", "nötig"), x + w - 16, y + 178, 15, "#ffb090", Align::Right, 800);
      plain(ctx, open ? (gigPlayed(i) ? L("play again", "nochmal spielen") : L("ready to play", "bereit")) : L("locked", "gesperrt"), x + 16, y + 206, 13, "#c8b8b0", Align::Left, 700);
    }
    button(ctx, 50, 40, H - 70, 200, 48, L("BACK", "ZURÜCK"), QUIET, true, 18);
    plain(ctx, "★ " + std::to_string(stTot), W - 40, H - 46, 22, "#ffd36b", Align::Right, 800);
    cursor(ctx);
  }
};

/* ---------- the workshop: my bass ---------- */
struct Workshop : State {
  float t = 0;
  void enter(const Arg&) override { t = 0; Main::setCursor(true); if (A::song() != "funk") A::playSong("funk", 1.0f, true); }
  void input(double) override {
    int c = clicked();
    BassLook& b = look();
    int st = totalStars();
    if (I::hit("back") || c == 99) { saveLook(); A::sfx("back"); Main::setState("title"); return; }
    if (c >= 10 && c < 14) { if (st >= shapeNeeds(c - 10)) { b.shape = c - 10; A::sfx("ok"); } else A::sfx("bump"); }
    if (c >= 20 && c < 20 + colorCount()) { if (st >= colorNeeds(c - 20)) { b.color = c - 20; A::sfx("tap"); } else A::sfx("bump"); }
    if (c >= 40 && c < 44) { b.guard = c - 40; A::sfx("tap"); }
    if (c >= 50 && c < 53) { b.board = c - 50; A::sfx("tap"); }
    if (c == 60 || c == 61) { b.five = c == 61; A::sfx("tap"); }
  }
  void update(double dt) override { t += (float)dt; }
  void draw(Canvas& ctx) override {
    beginFrame();
    Gfx::scenery(ctx, "workshop", 0.35f);
    BassLook& b = look();
    int st = totalStars();
    title(ctx, L("My bass", "Mein Bass"), W / 2, 52, 52);
    Draw::bass(ctx, 820, 230, 0.9f, -0.08f, b);
    panel(ctx, 30, 390, 1220, 300, 0.86f);
    static const char* SH_EN[4] = {"Classic", "Offset", "Bird", "Short scale"};
    static const char* SH_DE[4] = {"Klassisch", "Offset", "Vogel", "Kurze Mensur"};
    plain(ctx, L("Body", "Korpus"), 54, 420, 16, "#ffd8b8", Align::Left, 800);
    for (int i = 0; i < 4; i++) {
      bool ok = st >= shapeNeeds(i);
      button(ctx, 10 + i, 150 + i * 190.f, 402, 180, 38, ok ? L(SH_EN[i], SH_DE[i]) : std::string(L(SH_EN[i], SH_DE[i])) + "  " + std::to_string(shapeNeeds(i)) + "★", b.shape == i ? TOGGLE_ON : CHOICE, ok, 15);
    }
    plain(ctx, L("Colour", "Farbe"), 54, 478, 16, "#ffd8b8", Align::Left, 800);
    for (int i = 0; i < colorCount(); i++) {
      float x = 150 + i * 62.f, y = 456;
      bool ok = st >= colorNeeds(i);
      region(20 + i, x, y, 54, 44);
      if (i == 11) ctx.fillStyle(radial(x + 27, y + 22, 2, x + 27, y + 22, 30).stop(0, "#f2c050").stop(0.6, "#c0601c").stop(1, "#2a1206"));
      else { Rgb q = bassColor(i); ctx.fillStyle(rgba(q.r, q.g, q.b, 1)); }
      ctx.globalAlpha(ok ? 1 : 0.3f); ctx.beginPath(); ctx.roundRect(x, y, 54, 44, 8); ctx.fill(); ctx.globalAlpha(1);
      ctx.strokeStyle(b.color == i ? "#ffffff" : hovered() == 20 + i ? "#ffb070" : "rgba(255,255,255,0.3)"); ctx.lineWidth(b.color == i ? 3.5f : 1.5f); ctx.stroke();
      if (!ok) text(ctx, std::to_string(colorNeeds(i)) + "★", x + 27, y + 22, 13, "#ffffff", Align::Center, 800);
    }
    plain(ctx, colorName(b.color), 150 + 12 * 62.f, 478, 15, "#fff2e6", Align::Left, 700, 200);
    static const char* GU_EN[4] = {"white", "black", "tortoise", "none"};
    static const char* GU_DE[4] = {"weiß", "schwarz", "Schildpatt", "keins"};
    plain(ctx, L("Pickguard", "Schlagbrett"), 54, 540, 16, "#ffd8b8", Align::Left, 800);
    for (int i = 0; i < 4; i++) button(ctx, 40 + i, 150 + i * 150.f, 522, 140, 38, L(GU_EN[i], GU_DE[i]), b.guard == i ? TOGGLE_ON : CHOICE, true, 15);
    static const char* BO_EN[3] = {"rosewood", "maple", "ebony"};
    static const char* BO_DE[3] = {"Palisander", "Ahorn", "Ebenholz"};
    plain(ctx, L("Fretboard", "Griffbrett"), 54, 598, 16, "#ffd8b8", Align::Left, 800);
    for (int i = 0; i < 3; i++) button(ctx, 50 + i, 150 + i * 150.f, 580, 140, 38, L(BO_EN[i], BO_DE[i]), b.board == i ? TOGGLE_ON : CHOICE, true, 15);
    plain(ctx, L("Strings", "Saiten"), 54, 656, 16, "#ffd8b8", Align::Left, 800);
    button(ctx, 60, 150, 638, 140, 38, L("4 strings", "4 Saiten"), !b.five ? TOGGLE_ON : CHOICE, true, 15);
    button(ctx, 61, 300, 638, 140, 38, L("5 strings", "5 Saiten"), b.five ? TOGGLE_ON : CHOICE, true, 15);
    plain(ctx, L("With five strings the games use the low B string too.", "Mit fünf Saiten nutzen die Spiele auch die tiefe H-Saite."), 460, 657, 14, "#c8c0b8", Align::Left, 600, 560);
    button(ctx, 99, W - 230, 638, 190, 42, L("DONE", "FERTIG"), PRIMARY, true, 17);
    plain(ctx, "★ " + std::to_string(st), W - 52, 420, 20, "#ffd36b", Align::Right, 800);
    cursor(ctx);
  }
};

/* ---------- the bass input: device, tuner, monitor, calibration ---------- */
struct Setup : State {
  float t = 0;
  std::vector<std::string> devs;
  int calib = -1; double calibStart = 0; std::vector<double> errs; float calibMsg = 0; std::string msg;
  void enter(const Arg&) override {
    t = 0; Main::setCursor(true); inGame = false; devs = BassIn::devices(); calib = -1;
    A::stopMusic(0.6f);
  }
  void leave() { BassIn::saveSettings(); Band::stop(0.05f); A::sfx("back"); Main::setState("title"); }
  void startCalib() {
    Band::Track tr; tr.bpm = 90; tr.length = 12; tr.loop = false;
    for (int i = 0; i < 12; i++) tr.ev.push_back({(double)i, i % 4 == 0 ? Band::CLICK_HI : Band::CLICK, 0, 1});
    Band::play(tr, 0); BassIn::clearNotes(); errs.clear(); calib = 0;
    msg = L("Play any note on every click from the fifth click on.", "Spiel ab dem fünften Klick auf jeden Klick einen Ton.");
  }
  void input(double) override {
    int c = clicked();
    if (I::hit("back") || c == 99) { leave(); return; }
    if (c >= 0 && c < (int)devs.size()) {
      if (BassIn::open(c)) { A::sfx("ok"); msg = L("Connected. Pluck a string: the meter should move.", "Verbunden. Zupf eine Saite: Die Anzeige sollte ausschlagen."); }
      else { A::sfx("wrong"); msg = L("This input could not be opened.", "Dieser Eingang ließ sich nicht öffnen."); }
    }
    if (c == 80) { BassIn::close(); A::sfx("tap"); msg.clear(); }
    if (c == 81) { devs = BassIn::devices(); A::sfx("tap"); }
    if (c == 82) BassIn::monitor = std::max(0.f, BassIn::monitor - 0.1f);
    if (c == 83) BassIn::monitor = std::min(1.f, BassIn::monitor + 0.1f);
    if (c == 84 && BassIn::active()) startCalib();
    for (int s = 0; s < Music::stringCount(); s++) if (c == 90 + s) Band::note(Band::BASS, Music::openString(s), 1, 2.5);
  }
  void update(double dt) override {
    t += (float)dt;
    BassIn::update();
    if (calib >= 0) {
      for (auto& p : playedNotes()) { double b = p.beat; if (b > 3.5) { double e = b - std::round(b); if (std::fabs(e) < 0.35) errs.push_back(e); } }
      if (Band::beat() > 12.5) {
        calib = -1;
        if (errs.size() >= 4) {
          std::sort(errs.begin(), errs.end());
          double med = errs[errs.size() / 2];
          BassIn::offsetFrames += med * Band::RATE * 60 / 90;
          char b[128]; std::snprintf(b, sizeof b, "%+.0f ms", med * 60000 / 90);
          msg = std::string(L("Calibrated: your notes arrived ", "Kalibriert: Deine Töne kamen ")) + b + L(" off the click – corrected.", " neben dem Klick an – ausgeglichen.");
          BassIn::saveSettings(); A::sfx("right");
        } else { msg = L("Too few notes heard – try again, a little louder.", "Zu wenige Töne gehört – versuch es noch einmal, etwas lauter."); A::sfx("wrong"); }
      }
    }
  }
  void draw(Canvas& ctx) override {
    beginFrame();
    Gfx::scenery(ctx, "bedroom", 0.6f);
    title(ctx, L("Bass input", "Bass-Eingang"), W / 2, 56, 52);
    // devices
    panel(ctx, 30, 96, 560, 596, 0.86f);
    plain(ctx, L("Input device", "Eingabegerät"), 50, 124, 18, "#ffd8b8", Align::Left, 800);
    wrap(ctx, L("Plug the bass into a USB guitar cable or an audio interface and choose it here. A microphone in front of the amp works too, a little less exactly.",
                "Steck den Bass an ein USB-Gitarrenkabel oder ein Audio-Interface und wähle es hier. Ein Mikrofon vor dem Verstärker geht auch, etwas ungenauer."),
         50, 150, 520, 19, 14, "#d8d0c8", Align::Left, 600);
    float y = 206;
    for (int i = 0; i < (int)devs.size() && i < 8; i++) { button(ctx, i, 50, y, 520, 40, devs[i], BassIn::device() == i ? TOGGLE_ON : CHOICE, true, 14); y += 46; }
    if (devs.empty()) { plain(ctx, L("No input device found.", "Kein Eingabegerät gefunden."), 50, y + 16, 15, "#ffb8a0", Align::Left, 700); y += 40; }
    button(ctx, 80, 50, std::max(y + 6, 590.f), 250, 40, L("NO INPUT", "KEIN EINGANG"), BassIn::active() ? NORMAL : TOGGLE_ON, true, 15);
    button(ctx, 81, 320, std::max(y + 6, 590.f), 250, 40, L("LOOK AGAIN", "NEU SUCHEN"), NORMAL, true, 15);
    plain(ctx, L("level", "Pegel"), 50, 656, 14, "#d8d0c8", Align::Left, 700);
    float lv = BassIn::level();
    meter(ctx, 110, 649, 460, 14, std::sqrt(lv) * 1.2f, lv > 0.8f ? Rgb{240, 90, 70} : Rgb{110, 220, 140});
    // tuner
    panel(ctx, 610, 96, 640, 360, 0.86f);
    plain(ctx, L("Tuner", "Stimmgerät"), 630, 124, 18, "#ffd8b8", Align::Left, 800);
    float p = BassIn::pitch();
    float cx = 930, cy = 330;
    ctx.strokeStyle("rgba(255,255,255,0.25)"); ctx.lineWidth(3); ctx.beginPath(); ctx.arc(cx, cy, 170, 3.6652f, 5.7596f); ctx.stroke();
    for (int k = -5; k <= 5; k++) { float a = -1.5708f + k * 0.1f; float r0 = k % 5 == 0 ? 150 : 158; ctx.strokeStyle(k == 0 ? "#9fe8a0" : "rgba(255,255,255,0.5)"); ctx.lineWidth(k == 0 ? 4 : 2); ctx.beginPath(); ctx.moveTo(cx + std::cos(a) * r0, cy + std::sin(a) * r0); ctx.lineTo(cx + std::cos(a) * 172, cy + std::sin(a) * 172); ctx.stroke(); }
    if (p > 0) {
      int n = (int)std::lround(p); float cents = (p - n) * 100;
      float a = -1.5708f + U::clamp(cents / 50, -1, 1) * 0.5f;
      bool ok = std::fabs(cents) < 4;
      ctx.strokeStyle(ok ? "#9fe8a0" : "#ffb070"); ctx.lineWidth(5); ctx.beginPath(); ctx.moveTo(cx, cy); ctx.lineTo(cx + std::cos(a) * 165, cy + std::sin(a) * 165); ctx.stroke();
      title(ctx, Music::noteName(n, true), cx, cy - 70, 64, ok ? "#c8ffc8" : "#fff2e6");
      char b[32]; std::snprintf(b, sizeof b, "%+.0f cent", cents);
      text(ctx, b, cx, cy + 26, 18, "#e8e0d8", Align::Center, 700);
    } else text(ctx, BassIn::active() ? L("pluck a string", "zupf eine Saite") : L("no input", "kein Eingang"), cx, cy - 50, 22, "#c8c0b8", Align::Center, 700);
    plain(ctx, L("reference tones:", "Referenztöne:"), 630, 420, 14, "#d8d0c8", Align::Left, 700);
    for (int s = 0; s < Music::stringCount(); s++) button(ctx, 90 + s, 770 + s * 92.f, 402, 84, 36, Music::noteName(Music::openString(s), true), CHOICE, true, 15);
    // monitor and calibration
    panel(ctx, 610, 472, 640, 220, 0.86f);
    plain(ctx, L("Hear yourself", "Mithören"), 630, 498, 16, "#ffd8b8", Align::Left, 800);
    button(ctx, 82, 790, 482, 50, 34, "–", NORMAL, true, 18);
    meter(ctx, 852, 494, 300, 12, BassIn::monitor, Rgb{255, 180, 110});
    button(ctx, 83, 1166, 482, 50, 34, "+", NORMAL, true, 18);
    plain(ctx, L("Timing", "Timing"), 630, 552, 16, "#ffd8b8", Align::Left, 800);
    button(ctx, 84, 790, 534, 300, 38, calib >= 0 ? L("LISTENING …", "HÖRE ZU …") : L("CALIBRATE", "KALIBRIEREN"), calib >= 0 ? TOGGLE_ON : NORMAL, BassIn::active() && calib < 0, 15);
    if (calib >= 0) { int b = (int)std::floor(Band::beat()); for (int k = 0; k < 12; k++) { ctx.fillStyle(k < b ? (k >= 4 ? "#ffb070" : "#8a8a8a") : "rgba(255,255,255,0.2)"); ctx.beginPath(); ctx.arc(1110 + (k % 6) * 22.f, 544 + (k / 6) * 20.f, 7, 0, U::TAU); ctx.fill(); } }
    if (!msg.empty()) wrap(ctx, msg, 630, 600, 600, 19, 14.5f, "#fff2e6", Align::Left, 650);
    button(ctx, 99, W - 230, 22, 200, 42, L("BACK", "ZURÜCK"), QUIET, true, 17);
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
      {[] { return std::string(L("BAND", "BAND")) + "  ◀ " + pct(Band::master / 1.2f) + " ▶"; }, nullptr, [](int d) { Band::master = U::clamp(std::round(Band::master / 1.2f * 10 + d) / 10, 0, 1) * 1.2f; Store::set("band", (double)Band::master); Band::note(Band::BASS, 33, 1, 0.6); }},
      {[] { return std::string(L("NOTE NAMES", "TONNAMEN")) + "  ◀ " + (Store::getBool("flats", false) ? L("FLATS (Db)", "MIT B (Des)") : L("SHARPS (C#)", "MIT KREUZ (Cis)")) + " ▶"; }, nullptr, [](int) { Store::setBool("flats", !Store::getBool("flats", false)); A::sfx("move"); }},
      {[] { int v = (int)Store::getNum("renderScale", 0); return std::string(L("SHARPNESS", "SCHÄRFE")) + "  ◀ " + (v <= 0 ? std::string(L("auto", "auto")) : v == 1 ? "720p" : "1440p") + " ▶"; }, nullptr,
       [](int d) { int v = (int)Store::getNum("renderScale", 0); v = (v + d + 3) % 3; Store::set("renderScale", (double)v); A::sfx("move"); }},
      {[] { return std::string(L("FULL SCREEN ON / OFF", "VOLLBILD AN / AUS")); }, [] { Main::toggleFullscreen(); }, nullptr},
      {[] { return std::string(L("BACK", "ZURÜCK")); }, [] { Main::setState("title"); }, nullptr}};
    menu.y = 170; menu.w = 620; menu.h = 52; menu.gap = 9;
  }
  void enter(const Arg&) override { t = 0; menu.sel = 0; Main::setCursor(true); }
  void input(double) override { if (I::hit("back")) { A::sfx("back"); Main::setState("title"); return; } menuInput(menu); }
  void update(double dt) override { t += (float)dt; }
  void draw(Canvas& ctx) override {
    beginFrame();
    Gfx::scenery(ctx, "title", 0.6f);
    title(ctx, L("Options", "Optionen"), W / 2, 100, 60);
    menuDraw(ctx, menu, t);
    text(ctx, L("Left / right changes a value · Esc goes back · M: sound off/on · F: full screen", "Links / rechts ändert einen Wert · Esc zurück · M: Ton aus/an · F: Vollbild"), W / 2, 680, 16, "#dfe3ea", Align::Center, 600);
    cursor(ctx);
  }
};

/* ---------- how to play ---------- */
void UI::howtoPage(Canvas& ctx, int game) {
  panel(ctx, 80, 70, W - 160, 580, 0.92f);
  title(ctx, gameName(game), W / 2, 116, 44);
  const char* en = "", *de = "";
  switch (game) {
    case LOCKIN:
      en = "The notes come along the four strings from the right. Play each one when it reaches the line – with your bass, or with Space, Enter, the left mouse button or A on the gamepad.\n"
           "The faint marks above are the kick and the snare: a bass player locks in with the kick. Hits are rated exact, good or late/early; the groove meter shows whether you push ahead, sit in the pocket or lay back. With a real bass the pitch counts too.";
      de = "Die Noten kommen auf den vier Saiten von rechts. Spiel jede, wenn sie die Linie erreicht – mit deinem Bass, oder mit Leertaste, Enter, der linken Maustaste oder A am Gamepad.\n"
           "Die blassen Zeichen darüber sind Bassdrum und Snare: Ein Bassist spielt mit der Bassdrum zusammen. Treffer werden als genau, gut oder zu früh/spät bewertet; die Groove-Anzeige zeigt, ob du vorne drückst, genau im Pocket sitzt oder hinten liegst. Mit echtem Bass zählt auch die Tonhöhe.";
      break;
    case ROOTS:
      en = "The band plays a chord progression; the chord of the next bar stands above. Play its root on beat one – click it on the fretboard, move the ring with the arrow keys and press Space, or play it on your bass. In level 5 the fifth joins in on beat three.\n"
           "The root is the note the chord is named after: A for A minor, F for F major. Fifths lie two frets up on the next string, octaves two frets up two strings higher. Press H for hints on the neck.";
      de = "Die Band spielt eine Akkordfolge; der Akkord des nächsten Takts steht darüber. Spiel seinen Grundton auf die Eins – klick ihn auf dem Griffbrett an, bewege den Ring mit den Pfeiltasten und drück die Leertaste, oder spiel ihn auf dem Bass. In Stufe 5 kommt die Quinte auf Schlag drei dazu.\n"
           "Der Grundton ist der Ton, nach dem der Akkord heißt: A bei a-Moll, F bei F-Dur. Die Quinte liegt zwei Bünde höher auf der nächsten Saite, die Oktave zwei Bünde höher zwei Saiten weiter. Mit H blendest du Hilfen auf dem Griffbrett ein.";
      break;
    case WALK:
      en = "Build a bass line, one note per beat. Choose a beat, then a note from the palette: root, third, fifth, sixth, seventh, octave, or the approach note – a half step below or above the next chord's root.\n"
           "Good lines start each bar on the root (R or 8), change the note on every beat, avoid big jumps and lead into the next chord with beat 4. PLAY lets the band play your line; CHECK rates it – the fewer checks you need, the more stars. Keys 1-7 put a note on the selected beat. With a real bass you can play along.";
      de = "Bau eine Basslinie, ein Ton pro Schlag. Wähle einen Schlag, dann einen Ton aus der Palette: Grundton, Terz, Quinte, Sexte, Septime, Oktave oder den Annäherungston – einen Halbton unter oder über dem Grundton des nächsten Akkords.\n"
           "Gute Linien beginnen jeden Takt mit dem Grundton (R oder 8), wechseln auf jedem Schlag den Ton, vermeiden große Sprünge und führen mit Schlag 4 in den nächsten Akkord. ABSPIELEN lässt die Band deine Linie spielen; PRÜFEN bewertet sie – je weniger Prüfungen du brauchst, desto mehr Sterne. Die Tasten 1-7 setzen einen Ton auf den gewählten Schlag. Mit echtem Bass kannst du mitspielen.";
      break;
    case RUSH:
      en = "Find the note shown on the fretboard – every place it lies within the frets of the level. Click the positions (or move the ring with the arrow keys and press Space); a wrong place costs two seconds. With a real bass you play the note anywhere. The clock runs: as many as you can.\n"
           "Tip: from the 12th fret on everything repeats; the note on the 5th fret is the next open string (only the G string's B / H comes from the 4th fret of the D string).";
      de = "Finde den angezeigten Ton auf dem Griffbrett – überall, wo er innerhalb der Bünde der Stufe liegt. Klick die Stellen an (oder bewege den Ring mit den Pfeiltasten und drück die Leertaste); eine falsche Stelle kostet zwei Sekunden. Mit echtem Bass spielst du den Ton irgendwo. Die Uhr läuft: so viele wie möglich.\n"
           "Tipp: Ab dem 12. Bund wiederholt sich alles; der Ton im 5. Bund ist die nächste leere Saite.";
      break;
    case EAR:
      en = "Listen, then answer: higher or lower, which interval, major or minor, which string, play back three notes, find the root of a chord – on the fretboard or on your bass. R plays the question again. Ten questions a round.\n"
           "Intervals: a fifth sounds open and strong (power chords), a fourth like the start of a wedding march, an octave like the same note higher, a major third bright, a minor third sad.";
      de = "Hör zu, dann antworte: höher oder tiefer, welches Intervall, Dur oder Moll, welche Saite, drei Töne nachspielen, den Grundton eines Akkords finden – auf dem Griffbrett oder auf deinem Bass. R spielt die Frage noch einmal. Zehn Fragen pro Runde.\n"
           "Intervalle: Eine Quinte klingt offen und kräftig (Powerchords), eine Quarte wie der Anfang des Hochzeitsmarschs, eine Oktave wie derselbe Ton höher, eine große Terz hell, eine kleine Terz traurig.";
      break;
    case PEDALS:
      en = "Build a sound. Click the name of a slot to choose a pedal, set its knobs and the amp with – and +, switch pedals on and off. TARGET plays the sound you are after, YOURS your own (key T); CHECK compares them – three checks per sound.\n"
           "Compressor evens out the notes, drive adds grit, fuzz tears the tone apart, the octaver adds a note an octave below, chorus makes it shimmer. With a real bass you play through your board.";
      de = "Bau einen Sound. Klick auf den Namen eines Platzes, um ein Pedal zu wählen, stell seine Regler und den Verstärker mit – und + ein, schalte Pedale an und aus. ZIEL spielt den gesuchten Klang, DEINS deinen eigenen (Taste T); PRÜFEN vergleicht – drei Prüfungen pro Klang.\n"
           "Der Kompressor gleicht die Töne an, Drive gibt Biss, Fuzz zerreißt den Ton, der Oktaver legt eine Oktave tiefer dazu, Chorus lässt ihn schimmern. Mit echtem Bass spielst du durch dein Board.";
      break;
    default:
      en = "The band plays at the soundcheck, and something is wrong. Listen – use SOLO and MUTE on the mixer to hear the instruments alone – and pick what is wrong: the guitar or the bass out of tune, the drummer rushing, a wrong note in the bass line, too much boom, a hum – or nothing at all.\n"
           "Five rounds a level; every right answer counts. After your answer the fault is fixed, so you hear the difference.";
      de = "Die Band spielt beim Soundcheck, und etwas stimmt nicht. Hör hin – mit SOLO und STUMM am Mischpult hörst du die Instrumente einzeln – und wähle, was falsch ist: Gitarre oder Bass verstimmt, der Schlagzeuger eilt, ein falscher Ton in der Basslinie, zu viel Wummern, ein Brummen – oder gar nichts.\n"
           "Fünf Runden pro Stufe; jede richtige Antwort zählt. Nach deiner Antwort ist der Fehler behoben, damit du den Unterschied hörst.";
  }
  wrap(ctx, L(en, de), 120, 176, W - 240, 27, 18, "#f2f0ea", Align::Left, 600);
}

void UI::init() {
  registerState("title", new Title());
  registerState("gigs", new Gigs());
  registerState("workshop", new Workshop());
  registerState("setup", new Setup());
  registerState("options", new Options());
}
}  // namespace LE
