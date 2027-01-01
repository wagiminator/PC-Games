// NOTHING ON TONIGHT: the living room, the programme guide, options, and how many were watching
#include <algorithm>
#include <cmath>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "store.h"

namespace I = Input;

namespace NT {
using namespace UI;
const Programme GUIDE[CHANNELS] = {
  {"3:10", "The Shy Giants of the Steppe", "Die scheuen Riesen der Steppe", "Wildlife film. Pianos in their natural surroundings.", "Tierfilm. Klaviere in ihrer natürlichen Umgebung.", "WILDLIFE", "TIERFILM", 4},
  {"3:25", "The Weather", "Das Wetter", "Mostly grannies, scattered umbrellas.", "Überwiegend Omas, vereinzelt Schirme.", "THE WEATHER", "DAS WETTER", 7},
  {"3:40", "The Dying Tenor", "Der sterbende Tenor", "Opera in fourteen farewells.", "Oper in vierzehn Abschieden.", "OPERA", "OPER", 9},
  {"4:05", "But Wait, There Is More!", "Aber das ist noch nicht alles!", "Teleshopping until somebody cries.", "Teleshopping, bis einer weint.", "TELESHOPPING", "TELESHOPPING", 11},
  {"4:20", "Art, or Can It Go?", "Kunst, oder kann das weg?", "It can go. You will see to that.", "Es kann weg. Dafür sorgen Sie.", "ART", "KUNST", 13},
  {"4:35", "Live From the Moon", "Live vom Mond", "The moon objects.", "Der Mond legt Einspruch ein.", "MOON LIVE", "MOND LIVE", 14},
  {"4:50", "Murder in the Dining Car", "Mord im Speisewagen", "Everybody did it. Even the soup.", "Alle waren es. Sogar die Suppe.", "CRIME", "KRIMI", 16},
  {"5:00", "Close of Transmission", "Sendeschluss", "You will see.", "Das werden Sie schon sehen.", "GOOD NIGHT", "SENDESCHLUSS", 1}};
const int SECRETS[CHANNELS] = {11, 13, 15, 14, 12, 18, 15, 9};
namespace {
const char* const NEXT_E[CHANNELS] = {"the wildlife film", "the weather", "the opera", "the bargains", "the art", "the moon", "the murder", "good night"}; const char* const NEXT_D[CHANNELS] = {"der Tierfilm", "das Wetter", "die Oper", "die Schnäppchen", "die Kunst", "der Mond", "der Mord", "der Sendeschluss"};
bool open(int ch) { return ch != FINALE || Store::getNum("reach", 0) >= 7; }
int grade(int ch, double v) { static const double TOP[CHANNELS] = {1700, 2400, 2300, 2700, 2300, 2200, 2600, 2200}; v /= TOP[ch]; return v < 0.16 ? 0 : v < 0.38 ? 1 : v < 0.63 ? 2 : v < 1 ? 3 : 4; }
const char* gradeName(int g) { static const char* GE[5] = {"TEST CARD", "RERUN", "AFTERNOON TV", "PRIME TIME", "EMPTY STREETS"}; static const char* GD[5] = {"TESTBILD", "WIEDERHOLUNG", "NACHMITTAGS-TV", "HAUPTSENDEZEIT", "STRASSENFEGER"}; return (english ? GE : GD)[g]; }
void stamp(Canvas& c, float x, float y, float t, const char* s, float w = 360) { if (t <= 0) return; float k = U::backOut(U::clamp(t / 0.35f, 0, 1)); c.save(); c.translate(x, y); c.rotate(-0.05f); c.scale(k, k); c.strokeStyle(RED); c.lineWidth(4); c.beginPath(); c.roundRect(-w / 2, -30, w, 60, 8); c.stroke(); label(c, s, 0, 1, 32, RED, Align::Center, w - 30); c.restore(); }
void theme() { A::band(""); A::music("night_title", 0.8f); }
void glow(Canvas& c, float t, float k) {                      // the light of the set flickers over the room
  float f = k * (0.5f + 0.25f * std::sin(t * 7.3f) + 0.25f * std::sin(t * 11.9f + 1)); c.comp(Comp::Lighter); c.fillStyle(radial(985, 320, 20, 985, 320, 560).stop(0, rgba(255, 225, 150, 0.26f * f)).stop(0.4, rgba(255, 200, 110, 0.10f * f)).stop(1, rgba(255, 180, 90, 0))); c.fillRect(420, 0, 860, 720); c.comp(Comp::SourceOver);
}
struct Title : State {
  float t = 0; enum { GO = 1, BOOK, OPT, QUIT, FRESH };
  void enter(const Arg&) override { tidy(); theme(); focus(GO); Main::setCursor(true); }
  void update(double dt) override { t += (float)dt; }
  void input(double) override { int c = clicked(); if (c < 0) return; A::sfx("button", 0.8f); if (c == GO && onTonight() > 0) evenOn(onTonight()); else if (c == GO || c == FRESH) switchOn(0, true); else if (c == BOOK) Main::setState("guide"); else if (c == OPT) Main::setState("options"); else if (c == QUIT) Main::quit(); }
  void draw(Canvas& c) override {
    picture(c, "title"); glow(c, t, 1); c.fillStyle(linear(0, 0, 520, 0).stop(0, rgba(6, 6, 14, 0.72f)).stop(0.7, rgba(6, 6, 14, 0.4f)).stop(1, rgba(6, 6, 14, 0))); c.fillRect(0, 0, 520, H);
    const char* rows[3] = {T("NOTHING", "HEUTE"), T("ON", "LÄUFT"), T("TONIGHT", "NICHTS")}; float big[3]; for (int i = 0; i < 3; i++) { c.font(400, 100, Family::Display); big[i] = std::min(english ? 108.f : 98.f, 100 * 380 / (float)c.measureText(rows[i])); }
    float y = 66; for (int i = 0; i < 3; i++) { float z = big[i], jit = U::hash((int)(t * 12) + i * 77, 3) > 0.985 ? 7 : 0; y += z * (rows[i][1] == '\xC3' ? 0.56f : 0.42f); label(c, rows[i], 50 + 5 + jit, y + 6, z, "#000000"); c.globalAlpha(0.7f); label(c, rows[i], 47 - jit, y, z, "#35d8e8"); label(c, rows[i], 53 + jit, y, z, "#ff3a5c"); c.globalAlpha(1); label(c, rows[i], 50, y, z, "#fff4d6"); y += z * 0.50f; }
    hand(c, onTonight() > 0 ? std::string(GUIDE[onTonight()].time) + T(" a.m. Next: ", " Uhr. Gleich: ") + (english ? NEXT_E : NEXT_D)[onTonight()] + "." : T("3:07 a.m. You cannot sleep.", "3:07 Uhr. Du kannst nicht schlafen."), 52, y + 22, 28, SCREEN, Align::Left, 400);
    const int on = onTonight(); float b = 408; button(c, GO, 50, b, 330, 66, on ? T("KEEP WATCHING", "WEITERSEHEN") : T("SWITCH ON", "EINSCHALTEN"), PRIMARY, true, 30); b += 80;
    if (on) { button(c, FRESH, 50, b, 330, 46, T("Start the night again", "Die Nacht von vorn"), NORMAL, true, 21); b += 58; }
    button(c, BOOK, 50, b, 330, on ? 46 : 50, T("Programme guide", "Programmheft"), NORMAL, true, on ? 21 : 23); b += on ? 58 : 64; button(c, OPT, 50, b, 159, 46, T("Options", "Optionen"), QUIET, true, 20); button(c, QUIT, 221, b, 159, 46, T("Quit", "Beenden"), QUIET, true, 20);
    text(c, T("An homage to the PC classic Moorhuhn (1999)", "Eine Hommage an den PC-Klassiker Moorhuhn (1999)"), 50, 676, 16, "#d8cfba", Align::Left, 600, 400);
    text(c, "CC-BY-SA 3.0   wagiminator.github.io   Version " NT_VERSION, 50, 698, 14, "#b9b2a4", Align::Left, 600);
  }
};
struct Guide : State {
  enum { BACK = 1, ROW = 10 };
  void enter(const Arg&) override { tidy(); theme(); focus(ROW); Main::setCursor(true); }
  void input(double) override { int c = clicked(); if (c == BACK || I::hit("back")) { A::sfx("button", 0.8f); Main::setState("title"); } else if (c >= ROW) { A::sfx("button", 0.8f); switchOn(c - ROW, false); } }
  void draw(Canvas& c) override {
    picture(c, "title"); c.fillStyle(rgba(8, 8, 18, 0.72f)); c.fillRect(0, 0, W, H); paper(c, 150, 24, 980, 612); c.fillStyle(RED); c.fillRect(150, 24, 980, 74); label(c, T("ALL NIGHT LONG", "DIE GANZE NACHT"), 180, 62, 38, "#fff4d6", Align::Left, 560); text(c, T("The magazine for people who cannot sleep", "Das Heft für alle, die nicht schlafen können"), 1104, 63, 19, "#ffe0cf", Align::Right, 600, 360);
    for (int i = 0; i < 8; i++) { const Programme& p = GUIDE[i]; float y = 110 + i * 65; bool on = open(i), hot = on && hovered() == ROW + i; region(ROW + i, 164, y, 952, 60, on); if (hot) { c.fillStyle("#ffe6a0"); c.beginPath(); c.roundRect(164, y, 952, 60, 6); c.fill(); } const char* ink = on ? INK : "#a79d90"; hand(c, p.time, 184, y + 30, 40, on ? RED : "#a79d90"); text(c, english ? p.en : p.de, 290, y + 20, 25, ink, Align::Left, 700, 540); text(c, english ? p.subEn : p.subDe, 290, y + 45, 18, on ? SOFT : "#b3a99c", Align::Left, 500, 560);
      if (on) { double best = Store::getNum("best" + std::to_string(i), 0); text(c, best > 0 ? viewers(best) + T(" viewers", " Zuschauer") : T("not seen yet", "noch nicht gesehen"), 1098, y + 20, 20, INK, Align::Right, 700, 250); int f = found(i); text(c, std::to_string(f) + T(" of ", " von ") + std::to_string(SECRETS[i]) + T(" surprises", " Überraschungen"), 1098, y + 45, 17, f >= SECRETS[i] ? RED : SOFT, Align::Right, f >= SECRETS[i] ? 700 : 500, 250); } else text(c, T("only for those who stay up", "nur für alle, die durchhalten"), 1098, y + 31, 18, "#a79d90", Align::Right, 600, 250); if (i) { c.fillStyle(rgba(60, 40, 30, 0.16f)); c.fillRect(176, y - 3, 928, 1.5); } }
    button(c, BACK, 540, 654, 200, 48, T("Back", "Zurück"), PRIMARY, true, 22);
  }
};
struct Options : State {
  void enter(const Arg&) override { focus(1); Main::setCursor(true); }
  void input(double) override {
    int c = clicked(); if (c == 1 || I::hit("back")) { A::sfx("button", 0.8f); Main::setState("title"); return; } auto step = [](float v, int d) { return U::clamp(std::round(v * 10 + d) / 10, 0, 1); };
    if (c == 2 || c == 3) A::setMusicVol(step(A::musicVol, c == 2 ? -1 : 1)); if (c == 4 || c == 5) { A::setSfxVol(step(A::sfxVol, c == 4 ? -1 : 1)); A::voice("gra_man"); } if (c == 6) { Main::toggleFullscreen(); A::sfx("button", 0.8f); } if (c == 7) { setEnglish(!english); A::voice("gra_never"); }
  }
  void draw(Canvas& c) override {
    picture(c, "title"); c.fillStyle(rgba(8, 8, 18, 0.6f)); c.fillRect(0, 0, W, H); paper(c, 340, 120, 600, 450); label(c, T("OPTIONS", "OPTIONEN"), 640, 170, 40, RED, Align::Center);
    auto bar = [&](int id, float y, const char* n, float v) { text(c, n, 380, y + 22, 21, INK, Align::Left, 600, 210); button(c, id, 600, y, 44, 42, "–", QUIET, v > 0.01f, 22); button(c, id + 1, 856, y, 44, 42, "+", QUIET, v < 0.99f, 22); for (int i = 0; i < 10; i++) { c.fillStyle(i < std::lround(v * 10) ? css(RED) : rgba(43, 42, 38, 0.18f)); c.fillRect(656 + i * 19.2f, y + 9, 14, 24); } };
    bar(2, 226, T("Music", "Musik"), A::musicVol); bar(4, 290, T("Voices and sounds", "Stimmen, Geräusche"), A::sfxVol); text(c, T("Full screen", "Vollbild"), 380, 376, 21); button(c, 6, 600, 354, 300, 42, Main::isFullscreen() ? T("On", "An") : T("Off", "Aus"), QUIET, true, 21); text(c, T("Language", "Sprache"), 380, 440, 21); button(c, 7, 600, 418, 300, 42, english ? "English" : "Deutsch", QUIET, true, 21); button(c, 1, 540, 496, 200, 50, T("Back", "Zurück"), PRIMARY, true, 23);
  }
};
/* ---------- how many were watching ---------- */
struct Quote { const char *en[5], *de[5]; };
const Quote QUOTE[CHANNELS] = {
  {{"“I have seen more life in a test card.”", "“A quiet film. Too quiet for a concert hall.”", "“My piano has been looking at me strangely since.”", "“We have now locked the piano away at night.”", "“The best thing since television was invented. I have sold the sofa and bought an elephant gun.”"}, {"„Im Testbild war mehr los.“", "„Ein stiller Film. Zu still für einen Konzertsaal.“", "„Mein Klavier sieht mich seitdem so komisch an.“", "„Wir schließen das Klavier jetzt nachts ein.“", "„Das Beste seit Erfindung des Fernsehens. Ich habe das Sofa verkauft und einen Flügel ausgewildert.“"}},
  {{"“My granny presents the weather better.”", "“I took an umbrella. It did not help.”", "“Since then my granny has been ringing every hour.”", "“I have knitted along. It is now nine metres long.”", "“At last a weather forecast that was right.”"}, {"„Meine Oma sagt das Wetter besser an.“", "„Ich hatte einen Schirm dabei. Es half nichts.“", "„Seitdem ruft meine Oma stündlich an.“", "„Ich habe mitgestrickt. Es sind jetzt neun Meter.“", "„Endlich ein Wetterbericht, der gestimmt hat.“"}},
  {{"“He died. So did my evening.”", "“I left after the ninth death. He did not.”", "“My wine glasses have not survived the high C.”", "“I wept. Then I wept again. Then I got hungry.”", "“Fourteen deaths, and not one too many. I have dyed my hair black and sing at the butcher’s.”"}, {"„Er starb. Mein Abend auch.“", "„Nach dem neunten Tod bin ich gegangen. Er nicht.“", "„Meine Weingläser haben das hohe C nicht überlebt.“", "„Ich weinte. Dann weinte ich wieder. Dann bekam ich Hunger.“", "„Vierzehn Tode, und keiner zu viel. Ich färbe mir die Haare schwarz und singe jetzt beim Metzger.“"}},
  {{"“I ordered nothing. They delivered it.”", "“The knife is sharp. The programme is not.”", "“I now own eleven banana slicers. I do not like bananas.”", "“The duck no longer fits through the door.”", "“I have bought everything. Then I bought the channel.”"}, {"„Ich habe nichts bestellt. Es wurde geliefert.“", "„Das Messer ist scharf. Die Sendung nicht.“", "„Ich besitze jetzt elf Bananenschneider. Ich mag keine Bananen.“", "„Die Ente passt nicht mehr durch die Tür.“", "„Ich habe alles gekauft. Danach habe ich den Sender gekauft.“"}},
  {{"“My grandson can do that, too. He did not want to.”", "“I understood it. That worries me.”", "“The frame was good.”", "“I looked at my wallpaper for two hours and gave it a prize.”", "“A masterpiece! I have thrown away the television and hung up the box.”"}, {"„Das kann mein Enkel auch. Er wollte nur nicht.“", "„Ich habe es verstanden. Das macht mir Sorgen.“", "„Der Rahmen war gut.“", "„Ich habe zwei Stunden meine Tapete angesehen und ihr einen Preis verliehen.“", "„Ein Meisterwerk! Ich habe den Fernseher weggeworfen und den Karton aufgehängt.“"}},
  {{"“I could see the strings.”", "“The cheese was real. The rest I doubt.”", "“The moon was not looking well.”", "“I have apologised to the moon. It nodded.”", "“One small step for me, one giant leap over the coffee table.”"}, {"„Ich habe die Fäden gesehen.“", "„Der Käse war echt. Beim Rest bin ich unsicher.“", "„Der Mond sah gar nicht gut aus.“", "„Ich habe mich beim Mond entschuldigt. Er hat genickt.“", "„Ein kleiner Schritt für mich, ein großer Sprung über den Couchtisch.“"}},
  {{"“I knew it was the gardener. There was no gardener.”", "“I fell asleep and was arrested.”", "“I have confessed, too. To be on the safe side.”", "“We are not having soup any more.”", "“So exciting that I have pulled the emergency brake. I was on the sofa.”"}, {"„Ich wusste, es war der Gärtner. Es gab keinen Gärtner.“", "„Ich bin eingeschlafen und wurde verhaftet.“", "„Ich habe auch gestanden. Sicher ist sicher.“", "„Bei uns gibt es keine Suppe mehr.“", "„So spannend, dass ich die Notbremse gezogen habe. Ich saß auf dem Sofa.“"}},
  {{"“The hen was better.”", "“I have found a feather in my tea.”", "“Who is going to clean the screen?”", "“I have moved out. The hen pays on time.”", "“I have not slept, I smell of egg, and I would do it all again.”"}, {"„Das Huhn war besser.“", "„In meinem Tee schwimmt eine Feder.“", "„Und wer putzt jetzt den Bildschirm?“", "„Ich bin ausgezogen. Das Huhn zahlt pünktlich.“", "„Ich habe nicht geschlafen, ich rieche nach Ei, und ich würde es wieder tun.“"}}};
std::string leftovers(int ch) {                               // what has got out of this programme into the next ones
  auto many = [](int n, const char* e1, const char* e, const char* d1, const char* d) { return std::to_string(n) + (n == 1 ? T(e1, d1) : T(e, d)); }; int pianos = (int)std::count_if(carry.begin(), carry.end(), [](int k) { return k != 4; });
  if (evening) { if (ch == STEPPE && pianos) return many(pianos, " piano has gone missing.", " pianos have gone missing.", " Klavier wird vermisst.", " Klaviere werden vermisst."); if (ch == WEATHER && luggage.grannies) return many(luggage.grannies, " granny is still in the air.", " grannies are still in the air.", " Oma ist noch in der Luft.", " Omas sind noch in der Luft."); if (ch == OPERA && luggage.deaths) return T("The tenor died ", "Der Tenor starb ") + std::to_string(luggage.deaths) + T(" times.", "-mal."); if (ch == SHOP && !luggage.goods.empty()) return many((int)luggage.goods.size(), " parcel is on its way.", " parcels are on their way.", " Paket ist unterwegs.", " Pakete sind unterwegs."); if (ch == ART && luggage.statues) return many(luggage.statues, " statue has walked off.", " statues have walked off.", " Statue ist weggelaufen.", " Statuen sind weggelaufen."); if (ch == MOON && luggage.cows) return many(luggage.cows, " cow is on its way home.", " cows are on their way home.", " Kuh ist auf dem Heimweg.", " Kühe sind auf dem Heimweg."); if (ch == TRAIN) return many(luggage.hens, " hen seen tonight.", " hens seen tonight.", " Huhn gesichtet.", " Hühner gesichtet."); }
  return T("All Night Long, page ", "Die ganze Nacht, Seite ") + std::to_string(3 + ch);
}
struct Result : State {
  float t = 0; bool record = false; enum { NEXT = 1, AGAIN, HOME };
  void enter(const Arg&) override { if (Test::level > 0) { channel = Test::seed; rating[channel].viewers = Test::level; } t = 0; tidy(); A::band(""); A::music("night_title", 0.6f); A::sfx("applause", 0.9f); Main::setCursor(true); focus(NEXT); std::string k = "best" + std::to_string(channel); double v = rating[channel].viewers; record = v > Store::getNum(k, 0) && v > 0; if (Test::autoplay) return; if (record) Store::set(k, v); if (evening) { Store::set("tonight" + std::to_string(channel), v); Store::set("evening", channel == FINALE ? 0.0 : channel + 1.0); Store::set("reach", std::max(Store::getNum("reach", 0), std::min((int)channel + 1.0, 7.0))); } }
  void update(double dt) override { t += (float)dt; }
  void input(double) override { int c = clicked(); if (I::hit("back")) { A::sfx("button", 0.8f); Main::setState("title"); return; } if (c < 0) return; A::sfx("button", 0.8f); if (c == NEXT) { if (!evening) Main::setState("title"); else if (channel == FINALE) Main::setState("morning"); else switchOn(channel + 1, true); } else if (c == AGAIN) switchOn(channel, evening); else if (c == HOME) Main::setState(evening ? "title" : "guide"); }
  void draw(Canvas& c) override {
    const Rating& r = rating[channel]; picture(c, "title"); c.fillStyle(rgba(8, 8, 18, 0.7f)); c.fillRect(0, 0, W, H); paper(c, 110, 30, 1060, 590);
    label(c, T("WHO WAS WATCHING?", "WER HAT DAS GESEHEN?"), 150, 76, 36, RED, Align::Left, 640); text(c, english ? GUIDE[channel].en : GUIDE[channel].de, 1130, 78, 22, SOFT, Align::Right, 600, 370);
    /* the curve */
    const float x0 = 150, y0 = 330, w = 560, h = 200; c.fillStyle("#fffaf0"); c.fillRect(x0, y0 - h, w, h); c.strokeStyle(rgba(60, 40, 30, 0.14f)); c.lineWidth(1); for (int i = 1; i < 4; i++) { c.beginPath(); c.moveTo(x0, y0 - h * i / 4); c.lineTo(x0 + w, y0 - h * i / 4); c.stroke(); }
    float top = 10; for (float v : r.curve) top = std::max(top, v); int n = (int)r.curve.size(), show = std::min(n, (int)(t * 60)); if (show > 1) { c.beginPath(); c.moveTo(x0, y0); for (int i = 0; i < show; i++) c.lineTo(x0 + w * i / (n - 1), y0 - (h - 14) * r.curve[i] / top); c.lineTo(x0 + w * (show - 1) / (n - 1), y0); c.closePath(); c.fillStyle(rgba(216, 56, 44, 0.18f)); c.fill(); c.beginPath(); for (int i = 0; i < show; i++) { float x = x0 + w * i / (n - 1), y = y0 - (h - 14) * r.curve[i] / top; i ? c.lineTo(x, y) : c.moveTo(x, y); } c.strokeStyle(RED); c.lineWidth(4); c.lineJoin(BL_STROKE_JOIN_ROUND); c.stroke(); }
    c.strokeStyle(INK); c.lineWidth(2.5); c.beginPath(); c.moveTo(x0, y0 - h); c.lineTo(x0, y0); c.lineTo(x0 + w, y0); c.stroke(); text(c, T("start", "Beginn"), x0, y0 + 16, 16, SOFT); text(c, T("everybody asleep", "alle eingeschlafen"), x0 + w, y0 + 16, 16, SOFT, Align::Right);
    label(c, viewers(r.viewers * std::min(1.f, t / 1.4f)), 940, 166, 56, INK, Align::Center, 400); text(c, T("viewers", "Zuschauer"), 940, 208, 24, SOFT, Align::Center); stamp(c, 940, 268, t - 1.4f, gradeName(grade(channel, r.viewers)));
    text(c, std::to_string(r.hits) + T(" hits with ", " Treffer mit ") + std::to_string(r.shots) + T(" presses of a button", " Knopfdrücken"), 940, 326, 20, INK, Align::Center, 600, 400); if (record) { text(c, T("New record!", "Neuer Rekord!"), 940, 352, 20, RED, Align::Center, 700); }
    /* the critics */
    text(c, T("Viewers also saw:", "Außerdem zu sehen:"), 150, 388, 21, INK, Align::Left, 700); text(c, std::to_string(found(channel)) + T(" of ", " von ") + std::to_string(SECRETS[channel]) + T(" surprises so far", " Überraschungen entdeckt"), 710, 388, 18, RED, Align::Right, 600, 300); int shown = std::min((int)r.notes.size(), 7); for (int i = 0; i < shown; i++) text(c, "·  " + r.notes[r.notes.size() - shown + i], 150, 418 + i * 26, 20, SOFT, Align::Left, 500, 560); if (!shown) text(c, T("·  nothing. Really, nothing.", "·  nichts. Wirklich nichts."), 150, 418, 20, SOFT, Align::Left, 500, 560);
    c.fillStyle("#ffe9a8"); c.beginPath(); c.roundRect(750, 388, 380, 206, 10); c.fill(); text(c, T("What the critics say", "Das sagt die Kritik"), 770, 412, 18, RED, Align::Left, 700); const Quote& q = QUOTE[channel]; box(c, (english ? q.en : q.de)[grade(channel, r.viewers)], 770, 428, 340, 130, 23, INK, Align::Left, true); text(c, leftovers(channel), 770, 577, 17, SOFT, Align::Left, 600, 340);
    button(c, NEXT, 110, 644, 400, 54, !evening ? T("Switch off", "Ausschalten") : channel == FINALE ? T("Go to bed", "Ins Bett gehen") : std::string(T("Next: ", "Gleich: ")) + (english ? NEXT_E : NEXT_D)[channel + 1], PRIMARY, true, 25); button(c, AGAIN, 530, 644, 310, 54, T("Show it again", "Noch mal zeigen"), NORMAL, true, 22); button(c, HOME, 860, 644, 310, 54, evening ? T("Living room", "Wohnzimmer") : T("Programme guide", "Programmheft"), QUIET, true, 22);
  }
};
/* ---------- five in the morning ---------- */
struct Morning : State {
  float t = 0; double sum = 0, mean = 0; int secrets = 0, all = 0; bool record = false; enum { BED = 1, BOOK };
  void enter(const Arg&) override { t = 0; tidy(); theme(); Main::setCursor(true); focus(BED); sum = mean = 0; secrets = all = 0; for (int i = 0; i < CHANNELS; i++) { double v = Test::autoplay ? rating[i].viewers : Store::getNum("tonight" + std::to_string(i), 0); rating[i].viewers = v; sum += v; mean += grade(i, v); secrets += found(i); all += SECRETS[i]; } mean /= CHANNELS; record = sum > Store::getNum("bestnight", 0); if (record && !Test::autoplay) Store::set("bestnight", sum); A::sfx("applause", 1); }
  void update(double dt) override { t += (float)dt; }
  void input(double) override { int c = clicked(); if (c == BED || I::hit("back")) { A::sfx("button", 0.8f); Main::setState("title"); } else if (c == BOOK) { A::sfx("button", 0.8f); Main::setState("guide"); } }
  void draw(Canvas& c) override {
    picture(c, "title"); c.fillStyle(linear(0, 0, 0, H).stop(0, rgba(255, 170, 90, 0.30f)).stop(1, rgba(40, 30, 60, 0.55f))); c.fillRect(0, 0, W, H); paper(c, 110, 24, 1060, 606);
    label(c, T("5:03 A.M. IT IS GETTING LIGHT.", "5:03 UHR. ES WIRD HELL."), 150, 72, 36, RED, Align::Left, 980);
    double top = 1; for (auto& r : rating) top = std::max(top, r.viewers); for (int i = 0; i < CHANNELS; i++) { float y = 130 + i * 44, u = U::clamp(t * 2.2f - i * 0.25f, 0, 1); text(c, english ? GUIDE[i].en : GUIDE[i].de, 150, y, 20, INK, Align::Left, 600, 290); c.fillStyle(rgba(60, 40, 30, 0.10f)); c.fillRect(452, y - 13, 180, 26); c.fillStyle(rgba(216, 56, 44, 0.75f)); c.fillRect(452, y - 13, 180 * u * (float)(rating[i].viewers / top), 26); text(c, viewers(rating[i].viewers * u), 752, y, 20, INK, Align::Right, 700, 116); }
    label(c, viewers(sum * std::min(1.f, t / 2.6f)), 965, 160, 50, INK, Align::Center, 380); text(c, T("viewers in one night", "Zuschauer in einer Nacht"), 965, 204, 22, SOFT, Align::Center, 500, 370); stamp(c, 965, 270, t - 2.6f, gradeName((int)std::lround(mean)), 340); if (record) text(c, T("The best night so far!", "Die beste Nacht bisher!"), 965, 330, 21, RED, Align::Center, 700, 370); text(c, std::to_string(secrets) + T(" of ", " von ") + std::to_string(all) + T(" surprises discovered", " Überraschungen entdeckt"), 965, 364, 20, INK, Align::Center, 600, 370);
    c.fillStyle("#ffe9a8"); c.beginPath(); c.roundRect(150, 488, 980, 118, 10); c.fill();
    static const char* ME[5] = {"The station apologises for the interruption. It was the only thing people enjoyed.", "The station thanks its one viewer. He has fallen asleep with his mouth open.", "The station reports: three sofas worn out, one hen missing.", "Half the country will be late for work today. The other half is calling in sick.", "Nobody slept. The whole country is standing on its balconies, applauding the television."}; static const char* MD[5] = {"Der Sender entschuldigt sich für die Störung. Sie war das Einzige, was den Leuten gefiel.", "Der Sender dankt seinem einzigen Zuschauer. Er ist mit offenem Mund eingeschlafen.", "Der Sender meldet: drei Sofas durchgesessen, ein Huhn vermisst.", "Das halbe Land kommt heute zu spät zur Arbeit. Die andere Hälfte meldet sich krank.", "Niemand hat geschlafen. Das ganze Land steht auf dem Balkon und klatscht für den Fernseher."};
    box(c, (english ? ME : MD)[(int)std::lround(mean)], 180, 494, 920, 106, 27, INK, Align::Center, true); button(c, BED, 300, 650, 400, 52, T("Go to bed at last", "Endlich ins Bett"), PRIMARY, true, 25); button(c, BOOK, 720, 650, 260, 52, T("Programme guide", "Programmheft"), NORMAL, true, 21);
  }
};
}  // namespace
void initMenus() { registerState("title", new Title); registerState("guide", new Guide); registerState("options", new Options); registerState("result", new Result); registerState("morning", new Morning); }
}  // namespace NT
