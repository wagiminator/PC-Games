// NOTHING ON TONIGHT: aiming, shooting, slapping the remote control, and the three buttons nobody should have pressed
#include <SDL3/SDL_stdinc.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include "audio.h"
#include "show.h"
#include "store.h"

namespace I = Input;

namespace NT {
using namespace UI;
std::vector<Crack> cracks; std::vector<int> carry; bool evening = false; Rating rating[CHANNELS]; int channel = 0; Show* onAir = nullptr; Luggage luggage; std::vector<Splat> splats; Show* shows[CHANNELS] = {};
const char* const STATE[CHANNELS] = {"steppe", "weather", "opera", "shop", "art", "moon", "train", "finale"}; const char* const WALL[CHANNELS] = {"steppe", "studio", "opera", "shop", "gallery", "moon", "train", "sofa"};
namespace Test { int level = 0, seed = 0, power = -1, carry = -1; float from = 0; bool autoplay = false; double sizes[3] = {}, frames = 0; float most = 0; std::function<std::string()> info; }

/* ---------- what is said ---------- */
struct Line { const char *en, *de; };
static const std::map<std::string, Line> LINES = {
  {"nar_intro", {"Here, where no film crew has ever been, live the shy giants of the steppe.", "Hier, wo noch nie ein Filmteam war, leben die scheuen Riesen der Steppe."}},
  {"nar_herd", {"Look. A whole herd. They can hear a wrong note from miles away.", "Sehen Sie. Eine ganze Herde. Einen falschen Ton hören sie kilometerweit."}},
  {"nar_hit", {"Oh dear. He was only two and a half octaves old.", "Oh je. Er war erst zweieinhalb Oktaven alt."}},
  {"nar_calf", {"No! Not the little one!", "Nein! Nicht das Kleine!"}},
  {"nar_movers", {"The natural enemy of the piano. They always hunt in pairs.", "Der natürliche Feind des Klaviers. Sie jagen immer zu zweit."}},
  {"nar_sun", {"Who switched off the sun?", "Wer hat die Sonne ausgemacht?"}},
  {"nar_fall", {"Aaaaah! … I am all right. Keep filming.", "Aaaaah! … Mir geht es gut. Weiterdrehen."}},
  {"nar_run", {"They are running! Nobody knows where. Perhaps to a concert.", "Sie rennen! Niemand weiß, wohin. Vielleicht in ein Konzert."}},
  {"nar_organ", {"There! The great organ! I have waited forty years for this!", "Da! Die große Orgel! Vierzig Jahre habe ich darauf gewartet!"}},
  {"nar_tuba", {"A tuba, at the waterhole. It drinks a hundred litres, and gives every one of them back.", "Eine Tuba, am Wasserloch. Sie trinkt hundert Liter, und jeden einzelnen gibt sie zurück."}},
  {"nar_elise", {"Did you hear that? They know Beethoven!", "Haben Sie das gehört? Sie kennen Beethoven!"}},
  {"nar_end", {"And so the day ends. I need a different job.", "Und so geht der Tag zu Ende. Ich brauche einen anderen Beruf."}},
  {"pre_intro", {"Good evening! And now the weather. Tomorrow will be mostly grannies.", "Guten Abend! Und nun das Wetter. Morgen wird es überwiegend Omas geben."}},
  {"pre_pianos", {"Later on, scattered … pianos?!", "Später vereinzelt … Klaviere?!"}},
  {"pre_hair", {"My hair! I mean … my hat!", "Meine Haare! Ich meine … mein Hut!"}},
  {"pre_sun", {"Sunny spells! The ladies are asking for ice cream.", "Sonnige Abschnitte! Die Damen wünschen Eis."}},
  {"pre_snow", {"Snow, all the way down to the living room!", "Schnee, bis runter ins Wohnzimmer!"}},
  {"pre_bolt", {"Thunderstorms, with a good chance of perms!", "Gewitter, mit Aussicht auf Dauerwelle!"}},
  {"pre_wind", {"Gusts from the left! Hold on to your hair!", "Böen von links! Halten Sie Ihre Haare fest!"}},
  {"pre_warn", {"This is a severe granny warning! Please stay indoors!", "Das ist eine amtliche Omawarnung! Bitte bleiben Sie im Haus!"}},
  {"pre_uroma", {"Oh no. That is a great-grandmother front!", "Oh nein. Das ist eine Uroma-Front!"}},
  {"pre_knit", {"Ladies, please, no knitting in front of the camera!", "Meine Damen, bitte nicht vor der Kamera stricken!"}},
  {"pre_flat", {"And back … to the studio …", "Und zurück … ins Studio …"}},
  {"pre_end", {"That was the weather. I resign.", "Das war das Wetter. Ich kündige."}},
  {"gra_never", {"Well, I never!", "Na, also so was!"}}, {"gra_man", {"Young man!", "Junger Mann!"}}, {"gra_whee", {"Wheeeee!", "Huiiiii!"}}, {"gra_hip", {"Oh, my hip!", "Au, meine Hüfte!"}},
  {"gra_again", {"Again! Again!", "Noch mal! Noch mal!"}}, {"gra_jacket", {"Put a jacket on!", "Zieh dir eine Jacke an!"}}, {"gra_eaten", {"Have you eaten?", "Hast du schon gegessen?"}},
  {"gra_umbrella", {"Not the umbrella!", "Doch nicht den Schirm!"}}, {"gra_channel", {"In my day, we only had one channel!", "Zu meiner Zeit gab es nur ein Programm!"}},
  {"gra_uroma", {"I am the great-grandmother. Who wants to know?", "Ich bin die Uroma. Wer will das wissen?"}},
  {"ten_intro", {"Silence! I am about to die. It will take a while.", "Ruhe! Ich sterbe jetzt. Das kann dauern."}},
  {"ten_die", {"I am dyyying!", "Ich steeerbe!"}},
  {"ten_farewell", {"Farewell, cruel world! … One moment.", "Leb wohl, grausame Welt! … Moment noch."}},
  {"ten_verse", {"Not yet! There is a second verse!", "Noch nicht! Es gibt eine zweite Strophe!"}},
  {"ten_mean", {"This time I mean it!", "Diesmal meine ich es ernst!"}},
  {"ten_side", {"Whoever is shooting: from the left, please! That is my good side!", "Wer da schießt: bitte von links! Das ist meine Schokoladenseite!"}},
  {"ten_swan", {"Who let the swan in?", "Wer hat den Schwan reingelassen?"}},
  {"ten_highc", {"Not the high C! Hold on to your glasses!", "Nicht das hohe C! Haltet die Gläser fest!"}},
  {"ten_lustre", {"The chandelier was rented!", "Der Kronleuchter war gemietet!"}},
  {"ten_encore", {"Encore? I will gladly die again!", "Zugabe? Ich sterbe gern noch einmal!"}},
  {"ten_end", {"Now I am dead. Tell Mamma I was magnificent.", "Jetzt bin ich tot. Sagt Mama, ich war großartig."}},
  {"pro_dead", {"Psst! You are already dead!", "Psst! Du bist schon tot!"}}, {"pro_text", {"Psst! Your line is: Aaaaah!", "Psst! Dein Text ist: Aaaaah!"}}, {"pro_verses", {"We have run out of verses!", "Wir haben keine Strophen mehr!"}},
  {"hos_intro", {"Hello, night owls! Put down that remote, pick up the phone!", "Hallo, Nachteulen! Fernbedienung weg, Telefon her!"}},
  {"hos_two", {"Now you get two for the price of one!", "Jetzt gibt es zwei zum Preis von einem!"}},
  {"hos_wait", {"But wait, there is more!", "Aber das ist noch nicht alles!"}},
  {"hos_only", {"Only three left! … Only forty left!", "Nur noch drei Stück! … Nur noch vierzig Stück!"}},
  {"hos_price", {"Even cheaper? You are ruining me!", "Noch billiger? Sie ruinieren mich!"}},
  {"hos_zero", {"Now WE are paying YOU!", "Jetzt zahlen WIR Ihnen was!"}},
  {"hos_duck", {"Please stop inflating the duck!", "Bitte nicht weiter aufblasen, die Ente!"}},
  {"hos_vac", {"Who switched on the vacuum cleaner?", "Wer hat den Staubsauger angemacht?"}},
  {"hos_phone", {"Sold! To a lady in a nightgown!", "Verkauft! An eine Dame im Nachthemd!"}},
  {"hos_tenor", {"One tenor, slightly used, dies by himself!", "Ein Tenor, leicht gebraucht, stirbt von allein!"}},
  {"hos_robot", {"The All-in-One Nine Thousand! It can do everything. We do not know why.", "Der Alles-in-Einem Neuntausend! Er kann alles. Wir wissen nicht, warum."}},
  {"hos_cry", {"I only wanted to be an actor!", "Ich wollte doch nur Schauspieler werden!"}},
  {"hos_end", {"Order now … or adopt me.", "Bestellen Sie jetzt … oder adoptieren Sie mich."}},
  {"cri_intro", {"Good evening. Tonight we ask: what is the artist trying to say, and can anybody stop him?", "Guten Abend. Heute fragen wir: Was will uns der Künstler sagen, und kann ihn jemand aufhalten?"}},
  {"cri_blot", {"This blot! It speaks to me. It says: blot.", "Dieser Klecks! Er spricht zu mir. Er sagt: Klecks."}},
  {"cri_four", {"Four million! And it is still wet!", "Vier Millionen! Und es ist noch nass!"}},
  {"cri_arm", {"An arm has come off. Now it is antique.", "Ein Arm ist ab. Jetzt ist es antik."}},
  {"cri_style", {"Ah! A new creative period!", "Ah! Eine neue Schaffensphase!"}},
  {"cri_stop", {"Stop! That was not dirt, that was a retrospective!", "Halt! Das war kein Schmutz, das war eine Retrospektive!"}},
  {"cri_part", {"Now I am part of the work.", "Jetzt bin ich Teil des Werks."}},
  {"cri_slicer", {"A banana slicer. Finally, somebody dares.", "Ein Bananenschneider. Endlich traut sich einer."}},
  {"cri_move", {"Did that just move?", "Hat die sich gerade bewegt?"}},
  {"cri_master", {"The masterpiece! It is leaving the frame!", "Das Meisterwerk! Es läuft aus dem Rahmen!"}},
  {"cri_end", {"Conclusion: it can go.", "Fazit: Kann weg."}},
  {"cle_go", {"Can this go?", "Kann das weg?"}}, {"cle_mop", {"I have just mopped here!", "Ich hab hier gerade gewischt!"}}, {"cle_kid", {"My grandson can do that, too!", "Das kann mein Enkel auch!"}},
  {"com_step", {"One small step for me, one giant … oops!", "Ein kleiner Schritt für mich, ein großer … hoppla!"}}, {"com_look", {"Mission control, the moon is looking at me.", "Bodenstation, der Mond guckt mich an."}}, {"com_cow", {"We have found a cow. I repeat: cow.", "Wir haben eine Kuh gefunden. Ich wiederhole: Kuh."}},
  {"moo_ow", {"Ow! Who is shooting there?", "Au! Wer schießt denn da?"}}, {"moo_object", {"Objection!", "Einspruch!"}}, {"moo_rubbish", {"Last time you already left your rubbish here!", "Ihr habt beim letzten Mal schon euren Müll liegen lassen!"}},
  {"moo_sleep", {"I have been asleep for four billion years!", "Ich habe vier Milliarden Jahre geschlafen!"}}, {"moo_real", {"I am real! Ask the tide!", "Ich bin echt! Fragt die Flut!"}}, {"moo_eye", {"Not in the eye!", "Nicht ins Auge!"}}, {"moo_end", {"Good night. I am on shift.", "Gute Nacht. Ich habe Schicht."}},
  {"dir_cut", {"Cut! Cut! Who let the sky down?", "Schnitt! Schnitt! Wer hat den Himmel runtergelassen?"}}, {"dir_grav", {"Gravity back on, please!", "Schwerkraft wieder an, bitte!"}}, {"dir_again", {"And once more from the top! The moon was out of focus!", "Und noch mal von vorn! Der Mond war unscharf!"}},
  {"ins_intro", {"There is a murderer on this train. I can smell it. And liver sausage.", "In diesem Zug ist ein Mörder. Ich rieche es. Und Leberwurst."}},
  {"ins_dark", {"Nobody move! Who switched off the light?", "Keiner rührt sich! Wer hat das Licht ausgemacht?"}}, {"ins_corpse", {"The body was lying over there a moment ago!", "Die Leiche lag doch eben noch da drüben!"}},
  {"ins_you", {"It was you!", "Sie waren es!"}}, {"ins_oryou", {"Or you!", "Oder Sie!"}}, {"ins_one", {"Just one confession, please! Not everybody at once!", "Bitte nur ein Geständnis! Nicht alle auf einmal!"}},
  {"ins_brake", {"Who pulled the emergency brake?", "Wer hat die Notbremse gezogen?"}}, {"ins_confess", {"I confess. I ate the evidence.", "Ich gestehe. Ich habe die Beweise gefressen."}}, {"ins_soup", {"The soup! Of course! It was so quiet the whole time!", "Die Suppe! Natürlich! Sie war die ganze Zeit so still!"}}, {"ins_end", {"Case closed. Everybody did it. Walkies.", "Fall gelöst. Alle waren es. Gassi."}},
  {"cou_me", {"It was me! And I enjoyed it!", "Ich war es! Und es hat Spaß gemacht!"}}, {"cou_chew", {"He chewed too loudly!", "Er hat zu laut gekaut!"}}, {"cou_stab", {"I only stabbed him, I did not poison him!", "Ich habe ihn nur erstochen, nicht vergiftet!"}},
  {"but_me", {"Very good. It was me.", "Sehr wohl. Ich war es."}}, {"but_always", {"It is always me.", "Immer bin ich es."}}, {"but_tuesday", {"I have also stolen Tuesday.", "Ich habe auch den Dienstag gestohlen."}},
  {"ann_intro", {"Dear viewers, that was our programme. Please go to bed. … Somebody is still sitting there.", "Liebe Zuschauer, das war unser Programm. Bitte gehen Sie ins Bett. … Da sitzt ja noch einer."}},
  {"ann_set", {"Do not adjust your set. Your set is adjusting you.", "Bitte nicht am Gerät drehen. Das Gerät dreht an Ihnen."}}, {"ann_feathers", {"We have a disturbance. It has feathers.", "Wir haben eine Bildstörung. Sie hat Federn."}}, {"ann_sofa", {"It is sitting on your sofa.", "Sie sitzt auf Ihrem Sofa."}}, {"ann_off", {"Not the off switch!", "Nicht auf den Ausschalter!"}}, {"ann_end", {"Good night.", "Gute Nacht."}},
};
static float lengthOf(const std::string& who) {               // of the recording
  static std::map<std::string, float> t; if (t.empty()) { auto d = loadBytes(dataDir + "/voice/times.txt"); std::istringstream in(std::string((const char*)d.data(), d.size())); std::string k; float v; while (in >> k >> v) t[k] = v; if (t.empty()) t["-"] = 0; }
  auto it = t.find(std::string(english ? "en/" : "de/") + who); return it == t.end() ? 2.5f : it->second;
}
void Show::say(const std::string& who, int p) {
  if (host || (talk > 0 && p <= prio)) return; auto it = LINES.find(who); if (it == LINES.end()) return; auto old = spoken.find(who); if (old != spoken.end() && now - old->second < 30) return; spoken[who] = now;   // nobody repeats himself at once
  prio = p; talk = lengthOf(who) + 0.25f; line = english ? it->second.en : it->second.de; if (power != MUTE) A::voice(who);
}
void Show::fx(const char* n, float vol, float x, float pitch) {
  if (power == MUTE || (host && host->power == MUTE)) return; if (host) { if (host->ch != FINALE) vol *= 0.4f; vol *= host->talk > 0 ? 0.6f : 0.9f; } else if (talk > 0) vol *= 0.75f;
  A::sfx(n, vol, x < -1e8f ? 0 : U::clamp((x - cam - W / 2) / W, -0.7f, 0.7f), pitch * (power == FORWARD ? 1.5f : 1));
}

/* ---------- helpers ---------- */
std::string viewers(double p) { return U::fmt(std::max(0.0, p) * 1000); }
Act& Show::add(int kind, float x, float y, float s) { acts.emplace_back(); Act& a = acts.back(); a.kind = kind; a.x = x; a.y = y; a.s = s; a.id = nextId++; a.depth = y; return a; }
Act* Show::find(int id) { for (auto& a : acts) if (a.id == id && !a.dead) return &a; return nullptr; }
void Show::points(float x, float y, double v, const char* col) {
  if (v > 0) v = std::round(v * worth);
  if (host) { if (v < 0) return; if (host->ch == FINALE) host->award(x - cam + host->cam, y, v, col); else host->award(host->cam + INX + (x - cam) * INW / W, INY + y * INW / W, v, col); } else award(x, y, v, col);
}
void Show::award(float x, float y, double v, const char* col) {
  if (v > 0) v *= gun(); if (power == MUTE) v *= 2; if (power == FORWARD) v = std::round(v * 1.5); rating[ch].viewers = std::max(0.0, rating[ch].viewers + v); std::string s = (v < 0 ? "–" : "+") + viewers(std::fabs(v)); pops.push_back({x, y, 0, s, v < 0 ? "#ff6a5a" : col, std::fabs(v) >= 100 ? 40.f : std::fabs(v) >= 30 ? 32.f : 25.f});
}
static std::string seenKey(int ch) { return "seen" + std::to_string(ch); }
int found(int ch) { std::string s = Store::getStr(seenKey(ch), ""); return std::min(SECRETS[ch], (int)std::count(s.begin(), s.end(), ';')); }
void Show::smash(float x, float y) { if (host && host->ch != FINALE) return; crack(x, y); }
void splat(float x, float y, int type) { splats.push_back({x, y, type, 0, U::rand(0.85f, 1.25f)}); if (splats.size() > 7) splats.erase(splats.begin()); }
void Show::note(const char* en, const char* de, bool secret) {
  if (host) return; if (Test::autoplay && SDL_getenv("NT_CHECK_TEXT")) std::fprintf(stderr, "NOTE %d %d %s\n", ch, (int)secret, en); if (secret && !Test::autoplay) { unsigned h = 5381; for (const char* p = en; *p; p++) h = h * 33 + (unsigned char)*p; char b[12]; std::snprintf(b, sizeof b, "%05x;", h & 0xFFFFF); std::string k = Store::getStr(seenKey(ch), ""); if (k.find(b) == std::string::npos) Store::set(seenKey(ch), k + b); }
  std::string s = T(en, de); auto& n = rating[ch].notes; if (std::find(n.begin(), n.end(), s) == n.end()) n.push_back(s); }
void Show::burst(float x, float y, int n, int shape, BLRgba32 c, float speed, float up) {
  for (int i = 0; i < n && bits.size() < 420; i++) { float a = U::rand(U::TAU), v = speed * U::rand(0.3f, 1); bits.push_back({x + U::rand(-8, 8), y + U::rand(-8, 8), std::cos(a) * v, std::sin(a) * v - up * U::random(), 0, U::rand(0.6f, 1.3f), U::rand(0.7f, 1.3f), shape == 5 ? -60.f : 900.f, c, shape, U::rand(U::TAU), U::rand(-9, 9)}); }
}
float Show::offscreen(float m) const { float a = cam - m, b = WORLD - (cam + W) - m; if (a < 0) a = 0; if (b < 0) b = 0; if (a + b <= 0) return U::random() < 0.5f ? -m : WORLD + m; float r = U::rand(a + b); return r < a ? r : cam + W + m + (r - a); }

/* ---------- beginning ---------- */
void Show::enter(const Arg&) {
  tidy(); forget(); onAir = this; channel = ch; host = nullptr; if (guest) { guest->leave(); guest = nullptr; } splats.clear(); drift = 0; henAt = 0; henT = U::rand(24, 62); henSide = U::random() < 0.5f ? 1 : -1; acts.clear(); bits.clear(); pops.clear(); words.clear(); tape.clear(); line.clear();
  cam = 800; left = LENGTH; now = over = slap = kick = shake = wet = card = powerT = wordT = talk = second = botT = beamT = back = 0; shells = 6; power = NONE; powers = (int)U::rand((float)POWERS); nextId = 1; prio = 0; paused = false; beam = false; opening = 1.1f; spoken.clear();
  rating[ch] = Rating(); if (!evening || ch == 0 || cracks.size() > 2) cracks.clear();
  A::music(""); A::band(tune); A::mix(0, 0, 1); A::sfx("switch", 1); Main::setCursor(false); focus(1); begin();
  for (float t = 0; t < Test::from; t += 1 / 60.f) { left -= 1 / 60.f; now += 1 / 60.f; step(1 / 60.f); }
  other = ch; while (other == ch || other == FINALE) other = U::randi(0, CHANNELS - 1); if (ch != FINALE) ahead(WALL[other]);
  if (Test::power >= 0) start(Test::power);
}
/* ---------- one programme inside another ---------- */
void Show::visit(Show* h, float at) {
  host = h; guest = nullptr; acts.clear(); bits.clear(); pops.clear(); words.clear(); tape.clear(); line.clear(); cam = h->ch == FINALE ? h->cam : U::rand(300, WORLD - W - 300); left = at; now = over = slap = kick = shake = wet = card = powerT = wordT = talk = second = drift = 0; opening = 0; power = NONE; nextId = 1; henAt = 9;
  const bool q = A::quiet; A::quiet = true; begin(); visited(); for (int i = 0; i < 420; i++) visitStep(1 / 60.f); bits.clear(); pops.clear(); A::quiet = q;
}
void Show::leave() { host = nullptr; acts.clear(); bits.clear(); pops.clear(); }
void Show::visitStep(float dt) {
  now += dt; left -= dt; if (left < 4) left = 58; shake = std::max(0.f, shake - dt * 1.6f); cam = U::clamp(cam + drift * dt, 0, WORLD - W); drift *= std::exp(-1.5f * dt); step(dt);
  for (auto& b : bits) { b.life += dt; b.vy += b.g * dt; b.x += b.vx * dt; b.y += b.vy * dt; b.rot += b.spin * dt; } bits.erase(std::remove_if(bits.begin(), bits.end(), [](const Bit& b) { return b.life > b.max || b.y > H + 40; }), bits.end());
  if (host && host->ch == FINALE) for (auto& p : pops) { Pop q = p; q.x += host->cam - cam; host->pops.push_back(q); } pops.clear(); wet = 0; talk = 0;
}
void Show::start(int p) {
  if (host) { host->start(p); return; }                       // a beetle in the small picture presses the buttons of the big one
  if (p == INSET && ch == FINALE) p = FORWARD; if (guest && ch != FINALE) { guest->leave(); guest = nullptr; }
  power = p; fx("button", 1); powerT = p == MUTE ? 9.f : p == REWIND ? 0 : 9.f; wordT = 0;
  if (p == MUTE) { card = 2.0f; A::voice(""); talk = 0; note("the silent version", "die Stummfilmfassung", false); }
  if (p == REWIND) { A::sfx("rewind", 0.9f); note("the same shot twice", "zweimal dieselbe Einstellung", false); if (tape.size() < 20) power = NONE; }
  if (p == WORDS) note("several heavy words", "mehrere schwere Wörter", false);
  if (p == FORWARD) { powerT = 7; A::sfx("rewind", 0.6f, 0, 1.5f); note("everything three times as fast", "alles dreimal so schnell", false); }
  if (p == INSET) { powerT = 12; guest = shows[other]; guest->visit(this, U::rand(50, 70)); note("two programmes at once", "zwei Sendungen gleichzeitig", false); }
}

/* ---------- shooting ---------- */
bool Show::look(const Act& a, Pose& p) {
  if (a.kind != HEN) return pose(a, p); p = Pose(); p.img = "hen_peek"; p.k = 0.62f; p.stand = false; p.flip = a.dir < 0; p.rot = a.dir * 0.05f * std::sin(a.age * 2.3f); return true;
}
void Show::hen(float dt) {                                    // once in every programme somebody looks in who should not be there
  if (!henAt && over <= 0 && left < henT) { henAt = 1; henY = U::rand(230, 430); Act& a = add(HEN, 0, henY, 1); a.dir = henSide; a.depth = 2400; fx("cluck", 0.4f); }
  for (auto& a : acts) if (a.kind == HEN) { a.age += dt; float u = U::clamp(a.age / 0.5f, 0, 1) * U::clamp((4.2f - a.age) / 0.4f, 0, 1); a.x = cam + (a.dir > 0 ? W - 88 + 200 * (1 - u) : 88 - 200 * (1 - u)); if (a.age > 4.2f) a.dead = true; }
}
bool Show::covers(const Act& a, float x, float y, float r) {
  Pose p; if (!look(a, p)) return false; Img& im = pic(p.img); float w = im.w * p.k * p.sx, h = im.h * p.k * p.sy, cx = a.x, cy = a.y + p.dy - (p.stand ? h / 2 : 0), dx = x - cx, dy = y - cy; if (std::fabs(dx) > w + r || std::fabs(dy) > w + h + r) return false;
  float c = std::cos(-p.rot), s = std::sin(-p.rot); auto at = [&](float ox, float oy) { float u = (dx + ox) * c - (dy + oy) * s, v = (dx + ox) * s + (dy + oy) * c; if (p.flip) u = -u; return alphaAt(im, (u / w + 0.5f) * im.w, (v / h + 0.5f) * im.h) > 50; };
  if (at(0, 0)) return true; for (int i = 0; i < 8; i++) { float q = i * U::TAU / 8; if (at(std::cos(q) * r, std::sin(q) * r)) return true; } return false;   // a finger's breadth beside it still counts
}
void Show::reload() { if (slap > 0 || shells == 6) return; slap = 0.52f; A::sfx("slap", power == MUTE ? 0 : 1, 0, U::rand(0.94f, 1.06f)); }
void Show::shoot(float sx, float sy) {
  if (slap > 0 || card > 0 || power == REWIND) return; if (shells <= 0) { fx("empty", 1); kick = 0.3f; return; }
  shells--; kick = 1; beamT = 0.12f; beamX = sx; beamY = sy; rating[ch].shots++; fx("zap", 0.8f, sx + cam, U::rand(0.95f, 1.06f)); if (style() == FLIP) sy = H - sy;
  if (fire(sx, sy)) rating[ch].hits++;
}
bool Show::fire(float sx, float sy) {                         // on the screen of this programme, which may be a small one
  const float x = sx + cam, y = sy; if (power == INSET && guest && sx > INX && sx < INX + INW && sy > INY && sy < INY + INW * H / W) return guest->fire((sx - INX) * W / INW, (sy - INY) * W / INW);
  if (veil(x, y)) return true;
  std::vector<int> order(acts.size()); for (size_t i = 0; i < order.size(); i++) order[i] = (int)i; std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return acts[a].depth > acts[b].depth; });
  for (int i : order) {
    Act& a = acts[i]; if (a.dead || !hittable(a) || !covers(a, x, y, 7)) continue; burst(x, y, 5, 0, BLRgba32(0xFFFFFFFF), 220);
    if (a.kind == HEN) { a.dead = true; points(a.x - a.dir * 60, y - 30, 77, "#ffd0a0"); luggage.hens++; burst(x, y, 22, 3, rgba(176, 90, 40, 1), 330, 160); fx("cluck", 1, x, 1.25f); note("a hen that has no business here", "ein Huhn, das hier nichts zu suchen hat"); return true; }
    { Pose p; if (ch != STEPPE && look(a, p)) { Img& im = pic(p.img); float z = std::sqrt(im.w * p.k * im.h * p.k); worth = z > 260 ? 1 : U::clamp(std::sqrt(115 / z), 0.85f, 1.8f); } }   // small things are harder to hit, and worth more
    struck(a, x, y); worth = 1; if (power != MUTE) bang(x, y, true); return true;
  }
  if (scenery(x, y)) return true;
  burst(x, y, 6, 0, BLRgba32(0xFFFFD0A0), 130, 80); bang(x, y, false); return false;
}

/* ---------- one step ---------- */
void Show::input(double ddt) {
  float dt = (float)ddt;
  if (I::hit("pause") || I::hit("back")) { paused = !paused; focus(1); Main::setCursor(paused); A::sfx("button", 0.6f); return; }
  if (paused) { int c = clicked(); if (c == 1) { paused = false; Main::setCursor(false); A::sfx("button", 0.6f); } if (c == 2) { A::band(""); A::sfx("switch"); Main::setState("title"); } if (c == 3) Main::toggleFullscreen(); return; }
  if (over > 0) return;
  if (Test::autoplay) { bot(dt); return; }
  float go = 0; if (I::held("left")) go -= 1; if (I::held("right")) go += 1;
  if (I::mouse.inside || padUsed) { if (I::mouse.x < 110) go -= 1 - std::max(0.f, I::mouse.x) / 110 * 0.8f; if (I::mouse.x > W - 110) go += 1 - std::max(0.f, W - I::mouse.x) / 110 * 0.8f; }
  if (steers()) cam = U::clamp(cam + U::clamp(go, -1.2f, 1.2f) * 1050 * dt, 0, WORLD - W);
  if (I::mouse.clicked) shoot(I::mouse.x, I::mouse.y); if (I::mouse.rclicked || I::keyHit({"Space", "KeyR"}) || (!I::pads.empty() && I::pads[0].pressed.count(2))) reload(); if (I::mouse.wheel) reload();
}
void Show::bot(float dt) {                                    // plays the tests: aims at something it can see, now and then badly
  botT -= dt; if (shells == 0) reload(); if (botT > 0) return; botT = U::rand(0.3f, 0.7f); Show* o = this; std::vector<const Act*> v;
  auto list = [&](Show* w) { v.clear(); for (auto& a : w->acts) if (!a.dead && w->hittable(a) && a.y < 740 && a.y > 20) v.push_back(&a); }; if (guest && U::random() < 0.55f) { list(guest); if (!v.empty()) o = guest; } if (o == this) list(this); if (v.empty()) return;
  const Act* a = U::pick(v); if (U::random() < 0.45f) for (auto* b : v) if (b->hp > 2 && b->hp < 99) a = b; const bool small = o != this && ch != FINALE;
  if (!o->seen(a->x, -60)) { if (!small && steers()) cam = U::clamp(a->x - W / 2 + U::rand(-300, 300), 0, WORLD - W); return; }
  Pose p; if (!o->look(*a, p)) return; float h = pic(p.img).h * p.k * p.sy, x = a->x - o->cam, y = a->y + p.dy - (p.stand ? h * 0.45f : 0); if (small) x = INX + x * INW / W, y = INY + y * INW / W; if (style() == FLIP) y = H - y; I::mouse.x = x + U::rand(-16, 16) * (small ? 0.4f : 1); I::mouse.y = y + U::rand(-14, 14) * (small ? 0.4f : 1); shoot(I::mouse.x, I::mouse.y);
}
void Show::step(float dt) {
  plan(dt); for (size_t i = 0; i < acts.size(); i++) if (!acts[i].dead && acts[i].kind < HEN) { Act a = acts[i]; a.age += dt; a.t += dt; move(a, dt); acts[i] = a; }   // (move() may add others, hence the copy)
  acts.erase(std::remove_if(acts.begin(), acts.end(), [](const Act& a) { return a.dead; }), acts.end());
}
void Show::update(double ddt) {
  float dt = (float)ddt; if (paused) return;
  slap = std::max(0.f, slap - dt); if (slap < 0.3f && slap + dt >= 0.3f) shells = 6; kick = std::max(0.f, kick - dt * 5); beamT = std::max(0.f, beamT - dt); shake = std::max(0.f, shake - dt * 1.6f); wet = std::max(0.f, wet - dt / 4); opening = std::max(0.f, opening - dt); talk = std::max(0.f, talk - dt); if (talk <= 0) { line.clear(); prio = 0; }
  for (auto& k : cracks) k.age += dt; for (auto& k : splats) k.age += dt; splats.erase(std::remove_if(splats.begin(), splats.end(), [](const Splat& k) { return k.age > 6; }), splats.end()); for (auto& p : pops) p.t += dt; pops.erase(std::remove_if(pops.begin(), pops.end(), [](const Pop& p) { return p.t > 1.3f; }), pops.end());
  { float big = loudness(), m = talk > 0 && over <= 0 ? 0.6f : 1; if (power == MUTE) A::mix(0, 0.9f, 0); else A::mix(big * m * 0.72f, 0, (1 - big) * m); }   // quieter while somebody speaks
  if (card > 0) { card -= dt; return; }
  if (power == REWIND) {                                      // the tape runs back at twice the speed, and everybody stands up again
    back += dt; for (int i = 0; i < 2 && !tape.empty(); i++) { std::vector<Act> was = tape.back(); tape.pop_back(); for (auto& a : acts) if (a.hp > 1 && !a.dead && a.st < 8 && a.kind < HEN && std::none_of(was.begin(), was.end(), [&](const Act& b) { return b.id == a.id; })) was.push_back(a); acts.swap(was); }   // whoever is big enough does not disappear again bits.clear(); if (tape.empty()) { power = NONE; back = 0; nextId += 1000; } return;
  }
  for (auto& b : bits) { b.life += dt; b.vy += b.g * dt; b.x += b.vx * dt; b.y += b.vy * dt; b.rot += b.spin * dt; } bits.erase(std::remove_if(bits.begin(), bits.end(), [](const Bit& b) { return b.life > b.max || b.y > H + 40; }), bits.end());
  if (power != NONE) { powerT -= dt; if (powerT <= 0) { if (power == MUTE) fx("button"); if (power == INSET && guest) { guest->leave(); guest = nullptr; } power = NONE; } }
  if (power == WORDS && powerT > 1.5f && (wordT -= dt) <= 0) {                                       // heavy words
    wordT = 0.34f; if (words.size() > 400) words.clear(); static std::vector<std::string> say; if (say.empty() || U::random() < 0.05f) { say.clear(); for (auto& l : script()) { std::istringstream in(l); std::string w; while (in >> w) if (w.size() > 2) say.push_back(w); } }
    Act& a = add(WORD, cam + U::rand(120, W - 120), -40, U::rand(0.9f, 1.5f)); a.type = (int)words.size(); words.push_back(U::pick(say)); a.vy = 260; a.rot = U::rand(-0.25f, 0.25f); a.spin = U::rand(-0.8f, 0.8f); a.depth = 3000; a.wait = U::rand(585, 690);
  }
  if (over <= 0) { now += dt; left -= dt; second += dt; while (second >= 1) { second -= 1; rating[ch].curve.push_back((float)rating[ch].viewers); } if (left < 10.05f && left > 0 && std::floor(left) != std::floor(left + dt)) A::sfx("tick", 0.8f); }
  if (Test::autoplay && over <= 0 && card <= 0) {              // for the tests: how much there is to hit, and how big it is
    float n[3] = {}; for (auto& a : acts) { Pose p; if (a.dead || a.kind >= HEN || !seen(a.x, 20) || !hittable(a) || !look(a, p)) continue; Img& im = pic(p.img); float z = std::sqrt(im.w * p.k * p.sx * im.h * p.k * p.sy); float y = a.y - (p.stand ? z / 2 : 0); if (y < -20 || y > H) continue; n[z < 75 ? 0 : z < 150 ? 1 : 2]++; } for (int i = 0; i < 3; i++) Test::sizes[i] += n[i]; Test::frames++; Test::most = std::max(Test::most, n[0] + n[1] + n[2]);
  }
  step(dt); hen(dt); if (power == FORWARD && over <= 0) { step(dt); step(dt); } if (guest) guest->visitStep(dt);
  cam = U::clamp(cam + drift * dt, 0, WORLD - W); drift *= std::exp(-1.5f * dt);
  for (size_t i = 0; i < acts.size(); i++) if (acts[i].kind == WORD && !acts[i].dead) {
    Act w = acts[i]; if (w.st == 0) { w.vy += 700 * dt; w.y += w.vy * dt; w.rot += w.spin * dt; w.vx = std::max(0.f, w.vx - dt); for (size_t j = 0; w.vx <= 0 && w.mult < 4 && j < acts.size(); j++) { Act& o = acts[j]; if (o.dead || o.kind == WORD || !hittable(o) || o.kind == HEN || std::fabs(o.x - w.x) > 190 || !covers(o, w.x, w.y, 16)) continue; fx("thud", 0.7f, w.x); struck(acts[j], w.x, w.y); w.vx = 0.4f; w.mult++; w.vy = -w.vy * 0.45f; w.spin = -w.spin * 2; break; }
      if (w.y > w.wait) { w.y = w.wait; w.st = 1; w.t = 0; fx("thud", 0.35f, w.x, 1.2f); } } else if (w.t > 3.5f) w.dead = true; else { w.t += dt; w.a = U::clamp((w.t - 2.7f) / 0.8f, 0, 1); }
    acts[i] = w; }
  static int beat = 0; if (beat % 150 == 0) trimCopies(); if (++beat % 4 == 0) { tape.push_back(acts); if (tape.size() > 75) tape.pop_front(); }
  if (left <= 0 && over <= 0) { over = 0.01f; A::sfx("bell"); finish(); }
  if (over > 0) { over += dt; if (over > 5.2f) { if (guest) { guest->leave(); guest = nullptr; } while (rating[ch].curve.size() < 2) rating[ch].curve.push_back((float)rating[ch].viewers); A::band(""); A::sfx("switch"); Main::setState("result"); } }
}

/* ---------- drawing ---------- */
void Show::act(Canvas& c, const Act& a) {
  if (a.kind == WORD) { c.save(); c.globalAlpha(1 - a.a); c.translate(a.x - cam, a.y); c.rotate(a.rot); outlined(c, words[a.type % std::max<size_t>(1, words.size())], 0, 0, 40 * a.s, "#ffffff", Align::Center); c.restore(); return; }
  Pose p; if (!look(a, p)) return; Img& probe = pic(p.img); float w = probe.w * p.k * p.sx, h = probe.h * p.k * p.sy, x = a.x - cam, y = a.y + p.dy - (p.stand ? h / 2 : 0), reach = std::max(w, h); if (x < -reach || x > W + reach || y < -reach || y > H + reach) return;
  if (p.alpha < 1) c.globalAlpha(p.alpha); const double q = c.scale();
  if (p.rot == 0 && p.sx == p.sy) {                           // upright: a copy at this size, on whole pixels
    char use[24]; std::snprintf(use, sizeof use, "%.3f", p.k); Img& im = pic(p.flip ? p.img + "~" : p.img, use); double dw = std::max(1.0, std::round(w * q)) / q, dh = std::max(1.0, std::round(h * q)) / q; c.drawImage(im, std::round((x - w / 2) * q) / q, std::round((y - h / 2) * q) / q, dw, dh);
  } else { c.save(); c.translate(x, y); c.rotate(p.rot); if (p.flip) c.scale(-1, 1); c.drawImage(probe, -w / 2, -h / 2, w, h); c.restore(); }
  if (p.alpha < 1) c.globalAlpha(1);
}
void crack(float x, float y) { for (auto& k : cracks) k.age = std::max(k.age, 6.f); cracks.push_back({x, y, U::randi(0, 3), 0}); if (cracks.size() > 3) cracks.erase(cracks.begin()); }
void drawCracks(Canvas& c) {                                  // copies of one picture on whole pixels: fresh ones shine, old ones one gets used to
  const double q = c.scale();
  for (auto& k : cracks) { float size = k.look & 2 ? 560 : 430, a = k.age < 0.12f ? 1 : U::clamp(0.95f - (k.age - 3) * 0.13f, 0.34f, 0.95f); char use[12]; std::snprintf(use, sizeof use, "%d", k.look); Img& im = pic(k.look & 1 ? "crack" : "crack~", use); double d = std::round(size * q) / q; c.globalAlpha(a); c.drawImage(im, std::round((k.x - size / 2) * q) / q, std::round((k.y - size / 2) * q) / q, d, d); }
  c.globalAlpha(1);
}
void Show::world(Canvas& c) {
  behind(c); std::vector<const Act*> v; for (auto& a : acts) v.push_back(&a); std::stable_sort(v.begin(), v.end(), [](const Act* a, const Act* b) { return a->depth < b->depth; });
  bool done = false; for (auto* a : v) { if (!done && a->depth >= 900) { before(c); done = true; } act(c, *a); } if (!done) before(c);
  for (auto& b : bits) { float x = b.x - cam, f = 1 - b.life / b.max; if (x < -20 || x > W + 20) continue; c.globalAlpha(U::clamp(f * 2, 0, 1)); c.fillStyle(b.c);
    if (b.shape == 0 || b.shape == 5) { float r = b.shape ? 10 + 26 * (1 - f) * b.size : 2.6f * b.size; if (b.shape) c.globalAlpha(f * 0.35f); c.beginPath(); c.arc(x, b.y, r, 0, U::TAU); c.fill(); }
    else if (b.shape == 4) { c.beginPath(); c.ellipse(x, b.y, 2.2f * b.size, 5 * b.size, std::atan2(b.vx, -b.vy), 0, U::TAU); c.fill(); }
    else { c.save(); c.translate(x, b.y); c.rotate(b.rot); if (b.shape == 1) { c.fillRect(-4 * b.size, -13 * b.size, 8 * b.size, 26 * b.size); c.fillStyle(rgba(0, 0, 0, 0.4f)); c.fillRect(-4 * b.size, 9 * b.size, 8 * b.size, 4 * b.size); } else if (b.shape == 2) { c.strokeStyle(b.c); c.lineWidth(3); c.beginPath(); c.moveTo(-11, 0); c.quadraticCurveTo(0, 9 * b.size, 11, -3); c.stroke(); } else c.fillRect(-7 * b.size, -5 * b.size, 14 * b.size, 10 * b.size); c.restore(); } }
  c.globalAlpha(1); front(c);
}
static void drawSplats(Canvas& c) {                           // what is thrown at the glass runs down it
  for (auto& k : splats) { float in = U::backOut(U::clamp(k.age / 0.16f, 0, 1)), out = U::clamp((6 - k.age) / 1.4f, 0, 1), y = k.y + 14 * k.age * k.age * 0.6f, r = (k.type == 1 ? 96 : 112) * k.size * in; c.globalAlpha(out);
    if (k.type == 0) { char use[16]; std::snprintf(use, sizeof use, "s%.2f", k.size); Img& im = pic("egg_flat", use); float w = im.w * 0.64f * k.size * in, h = im.h * 0.64f * k.size * in; c.drawImage(im, std::round(k.x - w / 2), std::round(y - h / 2), std::round(w), std::round(h)); continue; }
    BLRgba32 a = k.type == 1 ? rgba(232, 74, 36, 0.95f) : rgba(190, 62, 40, 0.94f), b = k.type == 1 ? rgba(255, 138, 84, 0.95f) : rgba(224, 92, 60, 0.9f); int s = (int)(k.x * 7 + k.y); c.fillStyle(a); c.beginPath(); c.arc(k.x, y, r * 0.62f, 0, U::TAU); c.fill();
    for (int i = 0; i < 16; i++) { float q = i * U::TAU / 16 + (float)U::hash(i, s), l = r * (0.5f + 0.75f * (float)U::hash(i, s + 3)), z = r * (0.08f + 0.17f * (float)U::hash(i, s + 5)); c.beginPath(); c.ellipse(k.x + std::cos(q) * l, y + std::sin(q) * l, z * 1.5f, z, q, 0, U::TAU); c.fill(); }
    for (int i = 0; i < 4; i++) { float x = k.x + (i - 1.5f) * r * 0.3f, l = r * 0.5f + k.age * 46 * (0.5f + (float)U::hash(i, s + 8)); c.beginPath(); c.roundRect(x - 6, y, 12, l, 6); c.fill(); }
    c.fillStyle(b); for (int i = 0; i < 9; i++) { c.beginPath(); c.arc(k.x + ((float)U::hash(i, s + 11) - 0.5f) * r, y + ((float)U::hash(i, s + 13) - 0.5f) * r, r * 0.09f, 0, U::TAU); c.fill(); }
    if (k.type == 1) { c.fillStyle("#ffe9a0"); for (int i = 0; i < 17; i++) { float q = U::TAU * (float)U::hash(i, s + 21), l = r * 0.8f * std::sqrt((float)U::hash(i, s + 23)); c.beginPath(); c.ellipse(k.x + std::cos(q) * l, y + std::sin(q) * l, r * 0.055f, r * 0.032f, q, 0, U::TAU); c.fill(); } c.fillStyle("#4d9a34"); for (int i = 0; i < 5; i++) { float q = i * U::TAU / 5 + (float)U::hash(1, s); c.beginPath(); c.ellipse(k.x - r * 0.3f + std::cos(q) * r * 0.17f, y - r * 0.28f + std::sin(q) * r * 0.17f, r * 0.19f, r * 0.055f, q, 0, U::TAU); c.fill(); } }
    else { c.fillStyle("#f4d98c"); for (int i = 0; i < 7; i++) { float q = U::TAU * (float)U::hash(i, s + 21), l = r * 0.6f * (float)U::hash(i, s + 23); c.save(); c.translate(k.x + std::cos(q) * l, y + std::sin(q) * l); c.rotate(q * 3); c.beginPath(); c.roundRect(-r * 0.16f, -r * 0.035f, r * 0.32f, r * 0.07f, r * 0.03f); c.fill(); c.restore(); } } }
  c.globalAlpha(1);
}
void Show::scene(Canvas& c) {
  const double q = c.scale(); c.save(); if (shake > 0) c.translate(std::round(std::sin(now * 61 + back) * shake * 11 * q) / q, std::round(std::cos(now * 47) * shake * 8 * q) / q);
  world(c); c.restore();
  if (power == INSET && guest) {                              // the small picture
    const float ih = INW * H / W; c.fillStyle("#0a0a0e"); c.fillRect(INX - 6, INY - 6, INW + 12, ih + 12); c.save(); c.clipRect(INX, INY, INW, ih); c.translate(INX, INY); c.scale(INW / W, INW / W); picAlso = "i"; guest->world(c); picAlso.clear(); c.restore(); c.strokeStyle("#e8e4d8"); c.lineWidth(3); c.strokeRect(INX - 2, INY - 2, INW + 4, ih + 4);
  }
  if (int st = style()) paint(c, st, now);
  if (wet > 0) for (int i = 0; i < 26; i++) { float s = (float)U::hash(i, 3), x = (float)U::hash(i, 5) * W, y = (float)U::hash(i, 9) * H * 0.8f + (1 - wet) * (60 + 380 * s), r = 9 + 26 * (float)U::hash(i, 7); c.globalAlpha(U::clamp(wet * 2.2f, 0, 1)); c.beginPath(); c.ellipse(x, y, r, r * 1.35f, 0, 0, U::TAU); c.fillStyle(radial(x - r * 0.3f, y - r * 0.5f, 1, x, y, r * 1.4f).stop(0, rgba(255, 255, 255, 0.62f)).stop(0.35, rgba(190, 220, 245, 0.16f)).stop(0.9, rgba(40, 70, 110, 0.34f)).stop(1, rgba(20, 40, 70, 0.0f))); c.fill(); } c.globalAlpha(1);
  drawCracks(c); drawSplats(c);
  if (power == MUTE) { grey(c, 0.93f + 0.07f * (float)U::hash((int)(now * 18), 4)); c.fillStyle(rgba(230, 226, 205, 0.5f)); for (int i = 0; i < 3; i++) if (U::hash((int)(now * 9) + i * 50, 2) > 0.45) c.fillRect((float)U::hash((int)(now * 9), i + 20) * W, 0, 1.2, H); c.fillStyle(rgba(20, 18, 12, 0.7f)); for (int i = 0; i < 7; i++) { int k = (int)(now * 14) * 11 + i; c.fillRect((float)U::hash(k, 1) * W, (float)U::hash(k, 2) * H, 2 + 4 * (float)U::hash(k, 3), 2 + 3 * (float)U::hash(k, 4)); } }
  if (power == REWIND) tracking(c, back);
  if (power == FORWARD) { c.fillStyle(rgba(255, 255, 255, 0.5f)); for (int i = 0; i < 3; i++) { float y = std::fmod(now * 900 + i * 260, 760.f); for (int k = 0; k < 9; k++) c.fillRect(k * 150 + 60 * (float)U::hash(k, (int)(now * 20) + i), y + 5 * (float)U::hash(k, i), 90 * (float)U::hash(k, (int)(now * 30)), 3); } }
  if (opening > 0) noise(c, opening > 0.5f ? 1 : opening * 2); if (over > 4.5f && ch != FINALE) noise(c, (over - 4.5f) / 0.5f);
}
/* how the hand holds the remote control; the beam leaves it at the front edge, above the red light */
struct Grip { float x, y, w, h, r; }; static const float LED = -0.25f;
static float lift = 0;
static Grip grip() { const float mx = I::mouse.x, my = I::mouse.y, low = U::clamp((my - 400) / 220, 0, 1); Img& im = pic("hold"); Grip g; g.h = 330; g.w = g.h * im.w / im.h; g.x = mx * 0.86f + 130; g.y = H - 148 + low * 96 + std::max(0.f, my - 600) * 0.9f + lift * 16; g.r = U::clamp((mx - g.x) * 0.0016f, -0.5f, 0.3f) - lift * 0.05f; return g; }
void Show::hands(Canvas& c) {
  float mx = I::mouse.x, my = I::mouse.y, low = U::clamp((my - 400) / 220, 0, 1); if (slap > 0) { float k = std::sin(slap / 0.52f * U::PI), hit = slap > 0.24f && slap < 0.36f ? 9 : 0; fit(c, "slap", mx * 0.8f + 128, H + 100 - 90 * k + hit, 420, 330, "slap"); if (slap < 0.3f) fit(c, "cells", mx * 0.8f + 250, H - 90 - 260 * std::sin((0.3f - slap) * 5), 60, 60, "cells", slap * 14); return; }
  const Grip g = grip(); Img& im = pic("hold"); c.save(); c.translate(g.x, g.y + g.h); c.rotate(g.r); c.drawImage(im, -g.w / 2, -g.h, g.w, g.h); if (beamT > 0) { c.comp(Comp::Lighter); c.fillStyle(radial(LED * g.w, -g.h + 14, 1, LED * g.w, -g.h + 14, 20).stop(0, rgba(255, 120, 90, 1)).stop(1, rgba(255, 50, 30, 0))); c.fillRect(LED * g.w - 20, -g.h - 6, 40, 40); c.comp(Comp::SourceOver); } c.restore();
}
void Show::draw(Canvas& c) {
  if (beamT > 0) { float k = beamT / 0.12f; c.strokeStyle(rgba(255, 70, 50, 0.55f * k)); c.lineWidth(3); c.beginPath(); lift = kick; const Grip g = grip(); const float ax = LED * g.w, ay = -g.h + 5, tx = g.x + ax * std::cos(g.r) - ay * std::sin(g.r), ty = g.y + g.h + ax * std::sin(g.r) + ay * std::cos(g.r); c.moveTo(tx, ty); c.lineTo(beamX, beamY); c.stroke(); c.strokeStyle(rgba(255, 240, 220, 0.9f * k)); c.lineWidth(2); c.beginPath(); c.arc(beamX, beamY, 8 + 26 * (1 - k), 0, U::TAU); c.stroke(); }
  for (auto& p : pops) { float pt = std::max(0.f, p.t), u = pt / 1.3f; c.font(700, p.size, Family::Sans); float half = std::min(600.f, (float)c.measureText(p.s) / 2); c.globalAlpha(U::clamp((1 - u) * 2.4f, 0, 1)); outlined(c, p.s, U::clamp(p.x - cam, 30 + half, W - 30 - half), std::max(70.f, p.y - 60 * std::sqrt(u)), p.size * (p.t >= 0 && p.t < 0.12f ? 0.6f + p.t / 0.3f : 1), p.col, Align::Center, 0, Family::Sans); } c.globalAlpha(1);
  lift = kick; if (over <= 0 && card <= 0 && !paused) hands(c);
  /* the corners of the tube */
  static BLPath corner; if (corner.is_empty()) { for (int i = 0; i < 4; i++) { double x = i & 1 ? W : 0, y = i & 2 ? H : 0, dx = i & 1 ? -1 : 1, dy = i & 2 ? -1 : 1; corner.move_to(x, y); corner.line_to(x + dx * 46, y); corner.quad_to(x + dx * 4, y + dy * 4, x, y + dy * 46); corner.close(); } } c.fillStyle("#000"); c.c.fill_path(corner);
  /* what the set writes on the screen */
  auto osd = [&](const std::string& s, float x, float y, float z, const char* col, Align al, float mw = 0) { hand(c, s, x + 2, y + 2, z, "#00200a", al, mw); hand(c, s, x, y, z, col, al, mw); };
  { float u = ch == TRAIN || style() == SKETCH ? 0.72f : 0.42f; c.fillStyle(linear(0, 0, 0, 124).stop(0, rgba(0, 0, 0, u)).stop(0.55, rgba(0, 0, 0, u * 0.75f)).stop(1, rgba(0, 0, 0, 0))); c.fillRect(0, 0, W, 124); }   // otherwise nobody can read it on a white ceiling
  const Programme& pr = GUIDE[ch]; osd(std::string(T("CH ", "PR ")) + std::to_string(pr.number), 44, 40, 46, SCREEN, Align::Left); osd(english ? pr.osdEn : pr.osdDe, pr.number > 9 ? 150 : 130, 40, 32, SCREEN, Align::Left, 330); if (over <= 0) hud(c);
  osd(viewers(rating[ch].viewers), W - 44, 38, 46, SCREEN, Align::Right); osd(T("viewers", "Zuschauer"), W - 44, 72, 27, SCREEN, Align::Right);
  float f = U::clamp(left / LENGTH, 0, 1); c.fillStyle(rgba(0, 0, 0, 0.45f)); c.beginPath(); c.roundRect(500, 32, 280, 14, 7); c.fill(); c.fillStyle(left < 10 && std::fmod(left, 0.5f) > 0.25f ? RED : SCREEN); c.beginPath(); c.roundRect(502, 34, std::max(10.f, 276 * f), 10, 5); c.fill();
  for (int i = 0; i < 6; i++) { float x = 48 + i * 24, y = H - 72; c.fillStyle(rgba(0, 0, 0, 0.45f)); c.beginPath(); c.roundRect(x, y, 18, 40, 4); c.fill(); if (i < shells) { c.fillStyle(shells <= 2 ? "#ff8a4a" : SCREEN); c.beginPath(); c.roundRect(x + 2, y + 2, 14, 36, 3); c.fill(); } } if (shells == 0 && slap <= 0 && over <= 0 && std::fmod(now, 0.6f) < 0.4f) osd(T("BATTERY! RIGHT CLICK: SLAP IT", "BATTERIE! RECHTSKLICK: DRAUFHAUEN"), 48, H - 96, 30, "#ffb08a", Align::Left);
  if (now < 11 && opening <= 0 && card <= 0 && (ch == 0 || !evening)) { static const char* EN[3] = {"LEFT CLICK: ZAP", "RIGHT CLICK: SLAP IT, NEW BATTERIES", "SCREEN EDGE: LOOK AROUND"}; static const char* DE[3] = {"LINKSKLICK: ZAPPEN", "RECHTSKLICK: DRAUFHAUEN, NEUE BATTERIEN", "BILDSCHIRMRAND: UMSEHEN"}; for (int i = 0; i < 3; i++) if (now > i * 0.8f) osd(english ? EN[i] : DE[i], 44, 122 + i * 30, 30, "#ffffff", Align::Left, 700); }
  if (power == MUTE && card <= 0) osd(T("MUTE  x2", "STUMM  x2"), W - 44, H - 52, 40, "#f0ead0", Align::Right); if (power == REWIND) osd("<< REW", 44, 92, 54, "#ffffff", Align::Left);
  if (power == FORWARD) osd(T(">> FORWARD  x1.5", ">> VORSPULEN  x1,5"), W - 44, H - 52, 40, "#ffffff", Align::Right);
  if (power == WORDS) osd(T("SUBTITLES: ON", "UNTERTITEL: EIN"), W - 44, H - 52, 40, SCREEN, Align::Right);
  if (!line.empty() && power != MUTE && card <= 0) { c.font(700, 30, Family::Sans); float w = (float)c.measureText(line); if (w < 900) outlined(c, line, W / 2, H - 46, 30, "#fff27a", Align::Center); else { size_t m = line.size() / 2, a = line.rfind(' ', m), b = line.find(' ', m), k = b == std::string::npos || (a != std::string::npos && m - a < b - m) ? a : b; outlined(c, line.substr(0, k), W / 2, H - 82, 30, "#fff27a", Align::Center, 1000); outlined(c, line.substr(k + 1), W / 2, H - 46, 30, "#fff27a", Align::Center, 1000); } }
  if (card > 0) { c.fillStyle("#0b0a09"); c.fillRect(0, 0, W, H); c.strokeStyle("#d9d2bd"); c.lineWidth(3); c.beginPath(); c.roundRect(110, 90, W - 220, H - 180, 26); c.stroke(); c.lineWidth(1.5); c.beginPath(); c.roundRect(124, 104, W - 248, H - 208, 18); c.stroke(); box(c, silentCard(), 230, 180, W - 460, H - 360, 58, "#eee6cf", Align::Center, true, Family::Film); }
  if (over <= 0 && card <= 0 && !paused) { float x = I::mouse.x, y = I::mouse.y, r = 21 + kick * 9; const char* col = shells ? "#ff4a36" : "#9a9a9a"; for (int pass = 0; pass < 2; pass++) { c.strokeStyle(pass ? css(col) : rgba(0, 0, 0, 0.6f)); c.lineWidth(pass ? 2.6 : 5.5); c.beginPath(); c.arc(x, y, r, 0, U::TAU); for (int i = 0; i < 4; i++) { float a = i * U::PI / 2; c.moveTo(x + std::cos(a) * (r - 7), y + std::sin(a) * (r - 7)); c.lineTo(x + std::cos(a) * (r + 9), y + std::sin(a) * (r + 9)); } c.stroke(); } c.fillStyle(col); c.beginPath(); c.arc(x, y, 3, 0, U::TAU); c.fill(); }
  if (over > 0.5f && over < (ch == FINALE ? 2.5f : 4.6f)) { float k = U::backOut(U::clamp((over - 0.5f) / 0.4f, 0, 1)); c.save(); c.translate(W / 2, 300); c.scale(k, k); const char* bye = ch == FINALE ? T("GOOD NIGHT!", "GUTE NACHT!") : T("END OF PROGRAMME", "SENDUNG ZU ENDE"); label(c, bye, 4, 5, 66, "#000000", Align::Center, 1100); label(c, bye, 0, 0, 66, "#ffe27a", Align::Center, 1100); c.restore(); }
  if (paused) { c.fillStyle(rgba(8, 8, 16, 0.66f)); c.fillRect(0, 0, W, H); label(c, T("FREEZE FRAME", "STANDBILD"), W / 2, 190, 60, "#ffe27a", Align::Center, 900); button(c, 1, 480, 270, 320, 62, T("Carry on", "Weiter"), PRIMARY, true, 28); button(c, 3, 480, 350, 320, 50, Main::isFullscreen() ? T("Window", "Fenster") : T("Full screen", "Vollbild"), NORMAL, true, 23); button(c, 2, 480, 418, 320, 50, T("Switch off", "Ausschalten"), QUIET, true, 23); }
}
void pauseGame() { if (Test::autoplay || !onAir || Main::current() != onAir || onAir->over > 0) return; if (!onAir->paused) { onAir->paused = true; focus(1); Main::setCursor(true); } }
int onTonight() { return (int)Store::getNum("evening", 0); }
void switchOn(int ch, bool whole) {
  evening = whole; if (ch == 0 || !whole) { cracks.clear(); if (ch == 0 || !whole) carry.clear(); luggage = Luggage(); } if (whole && ch == 0) for (int i = 0; i < CHANNELS; i++) Store::drop("tonight" + std::to_string(i)); if (whole) Store::set("evening", (double)ch); Main::setState(STATE[ch]);
}
void evenOn(int ch) {                                         // after a break: who had been watching so far
  for (int i = 0; i < ch; i++) { rating[i] = Rating(); rating[i].viewers = Store::getNum("tonight" + std::to_string(i), 0); } if (ch > 1) { luggage.grannies = 3; luggage.deaths = 6; } evening = true; cracks.clear(); Main::setState(STATE[ch]);
}
void initShows() {
  Show* (*const make[CHANNELS])() = {makeSteppe, makeWeather, makeOpera, makeShop, makeArt, makeMoon, makeTrain, makeFinale}; for (int i = 0; i < CHANNELS; i++) { shows[i] = make[i](); registerState(STATE[i], shows[i]); }
  Test::info = [] { char b[240]; if (!onAir) return std::string("no programme"); std::snprintf(b, sizeof b, "ch %d left %.0f viewers %.0f shots %d hits %d acts %d power %d notes %d hens %d cracks %d", onAir->ch, onAir->left, rating[onAir->ch].viewers, rating[onAir->ch].shots, rating[onAir->ch].hits, (int)onAir->acts.size(), onAir->power, (int)rating[onAir->ch].notes.size(), luggage.hens, (int)cracks.size()); std::string o = b; if (Test::frames > 0) { std::snprintf(b, sizeof b, " | in sight small %.1f medium %.1f big %.1f, most %.0f", Test::sizes[0] / Test::frames, Test::sizes[1] / Test::frames, Test::sizes[2] / Test::frames, Test::most); o += b; } return o; };
}
}  // namespace NT
