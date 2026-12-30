// ODD STEPS: the crossings and what is known about them
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>
#include "game.h"
#include "store.h"

namespace OS {
static const Stage STAGES[9] = {
  {{"The First Dunes", "Die ersten Dünen"}, {"Thirty-six paces to the next rock. The listener is still half asleep.", "Sechsunddreißig Schritte bis zum nächsten Fels. Der Lauscher ist noch halb im Schlaf."}, 36, 5, 0.110f, 0.31f, 30, 0, 0, 0, 0, "listening_sand", 0.30f},
  {{"Booming Sand", "Dröhnender Sand"}, {"Where the sand shines, it booms under every step. Take a thumper with you.", "Wo der Sand glänzt, dröhnt er bei jedem Schritt. Nimm einen Klopfer mit."}, 48, 6, 0.110f, 0.29f, 40, 0.20f, 0, 1, 1, "listening_sand", 0.26f},
  {{"The Goat", "Die Ziege"}, {"A goat has decided to come along. Nobody asked it, and its hooves can be heard as well.", "Eine Ziege hat beschlossen mitzukommen. Gefragt hat sie keiner, und ihre Hufe hört man auch."}, 44, 5, 0.105f, 0.29f, 42, 0, 0, 1, 3, "two_moons", 0.34f, true},
  {{"The Feast", "Das Fest"}, {"They are dancing over there, and quicksand lies before it. Do not listen to the drums, and do not stand still.", "Drüben wird getanzt, und davor liegt Treibsand. Hör nicht auf die Trommeln, und bleib nicht stehen."}, 56, 6, 0.115f, 0.30f, 47, 0.10f, 0.14f, 1, 2, "the_feast", 0.62f},
  {{"Sandstorm", "Sandsturm"}, {"In a gust the listener hardly hears a thing. But you hardly see a thing.", "In einer Böe hört der Lauscher fast nichts mehr. Dafür siehst du fast nichts mehr."}, 52, 7, 0.112f, 0.33f, 48, 0.06f, 0, 0, 4, "listening_sand", 0.20f, false, true},
  {{"Echo Canyon", "Echoschlucht"}, {"The walls repeat every step. Whoever steps into his own echo has never been there.", "Die Wände wiederholen jeden Schritt. Wer in sein eigenes Echo tritt, ist nie da gewesen."}, 54, 7, 0.118f, 0.34f, 52, 0, 0, 0, 5, "two_moons", 0.34f, false, false, true},
  {{"The Great Plain", "Die große Ebene"}, {"Seventy-two paces, and everything at once. The goat is looking forward to it.", "Zweiundsiebzig Schritte, und alles auf einmal. Die Ziege freut sich schon."}, 72, 7, 0.112f, 0.31f, 68, 0.07f, 0.06f, 2, 6, "listening_sand", 0.26f, true, true, true},
  {{"The Call", "Der Ruf"}, {"All this time it only wanted to know how the tune goes on. So walk in time, and call it.", "Die ganze Zeit wollte er nur wissen, wie das Lied weitergeht. Also geh im Takt, und ruf ihn."}, 35, 5, 0.110f, 0.30f, 60, 0, 0, 0, 7, "", 0, true, false, false, true},
  {{"Open Desert", "Offene Wüste"}, {"From rock to rock, as far as the water lasts. The listener learns faster at every one.", "Von Fels zu Fels, solange das Wasser reicht. An jedem lernt der Lauscher schneller."}, 9999, 5, 0.110f, 0.28f, 25, 0.10f, 0.08f, 1, 3, "listening_sand", 0.26f}};
int today() { if (Test::day) return Test::day; std::time_t n = std::time(nullptr); std::tm* d = std::localtime(&n); return d ? (d->tm_year + 1900) * 10000 + (d->tm_mon + 1) * 100 + d->tm_mday : 20270101; }
// the desert of the day: drawn anew every day, the same for everybody
static const Stage& daily() {
  static Stage D; static std::string en, de; static int day = 0; int now = today(); if (day == now) return D; day = now;
  U::Rng r((uint32_t)now * 2654435761u); for (int k = 0; k < 7; k++) r(); int kind = (int)(r() * 6); bool goat = kind == 0 || kind == 4, storm = kind == 1 || kind == 5, echo = kind == 2 || kind == 4, drums = r() < 0.6, sink = r() < 0.5;
  char a[24], b[24]; std::snprintf(a, sizeof a, "%d-%02d-%02d", now / 10000, now / 100 % 100, now % 100); std::snprintf(b, sizeof b, "%d.%d.%d", now % 100, now / 100 % 100, now / 10000);
  auto list = [&](bool E) { std::string s = E ? "dunes" : "Dünen"; if (drums) s += E ? ", booming sand" : ", dröhnender Sand"; if (sink) s += E ? ", quicksand" : ", Treibsand"; if (goat) s += E ? ", a goat" : ", eine Ziege"; if (storm) s += E ? ", a sandstorm" : ", Sandsturm"; if (echo) s += E ? ", echoes" : ", Echos"; return s; };
  en = std::string(a) + ": " + list(true) + ". Today everybody gets this desert, and tomorrow it has blown away."; de = std::string(b) + ": " + list(false) + ". Heute bekommt jeder diese Wüste, und morgen ist sie verweht.";
  D = {{"Desert of the Day", "Wüste des Tages"}, {en.c_str(), de.c_str()}, 60, 6, 0.110f, 0.30f, 54, drums ? 0.12f : 0, sink ? 0.10f : 0, 1, (int)(r() * 8) & 7, r() < 0.5 ? "two_moons" : "listening_sand", 0.30f, goat, storm, echo}; return D;
}
const Stage& stageOf(int i) { return i == DAILY ? daily() : STAGES[std::max(0, std::min(8, i))]; }

int chosen = 0, sight = 0, ease = 1;
bool opened(int s) { return s == 0 || (s == OPEN ? done(1) : s == DAILY ? done(2) : done(s - 1)); }
bool done(int s) { return Store::getNum("done" + std::to_string(s), 0) > 0; }
static std::string bestKey(int s) { return (s == DAILY ? "day" + std::to_string(today()) + "." : "best" + std::to_string(s)) + std::to_string(ease) + std::to_string(sight); }
static std::string petalKey(int s) { return s == DAILY ? "daypetals" + std::to_string(today()) : "petals" + std::to_string(s); }
double best(int s) { return Store::getNum(bestKey(s), 0); }
int petals(int s) { return (int)U::clamp((float)Store::getNum(petalKey(s), 0), 0, 3); }
bool keep(int s, double value, int flowers, bool across) {
  double was = best(s); bool more = value > was; if (more) Store::set(bestKey(s), value); if (flowers > petals(s)) Store::set(petalKey(s), (double)flowers); if (across && s < CROSSINGS) Store::set("done" + std::to_string(s), 1.0);
  if (s == DAILY) { std::string now = std::to_string(today()); for (const char* p : {"day2", "daypetals"}) for (auto& k : Store::keys(p)) if (k.find(now) == std::string::npos) Store::drop(k); }   // yesterday's desert has blown away
  return more && was > 0;
}
}  // namespace OS
