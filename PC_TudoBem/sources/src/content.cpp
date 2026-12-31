// TUDO BEM?: reads the text files (tools/content.py follows the same rules for the checks and the recordings)
#include "content.h"
#include <SDL3/SDL.h>
#include <cstdlib>
#include <algorithm>
#include <cstdio>
#include <map>
#include <set>
#include <sstream>
#include "canvas.h"
#include "store.h"

namespace TB {
// chosen in the main menu; at the very first start the language of the system. Progress from before there was a choice
// was made in German and stays so
static bool firstEnglish() {
  std::string l = Store::getStr("lang", "");
  if (l.empty()) {
    bool played = false;
    for (const char* k : {"b_", "vb_", "t_", "m_", "hearts_", "st"}) played = played || !Store::keys(k).empty();
    int n = 0;
    SDL_Locale** v = played ? nullptr : SDL_GetPreferredLocales(&n);
    l = played || (v && n > 0 && v[0]->language && std::string(v[0]->language) == "de") ? "de" : "en";
    SDL_free(v);
    Store::set("lang", l);
  }
  return l == "en";
}
static int enState = -1;
static std::string textDir;
bool en() {
  if (enState < 0) enState = firstEnglish();
  return enState == 1;
}
void setEnglish(bool on) { enState = on; Store::set("lang", std::string(on ? "en" : "de")); if (!textDir.empty()) Content::load(textDir); }
static int femState = -1;
bool fem() { if (femState < 0) femState = Store::getBool("fem", false); return femState == 1; }
void setFem(bool f) { femState = f; Store::setBool("fem", f); }
std::string g(const std::string& s) {
  std::string o;
  for (size_t i = 0; i < s.size(); i++) {
    if (s[i] != '{') { o += s[i]; continue; }
    size_t bar = s.find('|', i), end = s.find('}', i);
    if (bar == std::string::npos || end == std::string::npos || bar > end) { o += s[i]; continue; }
    o += fem() ? s.substr(bar + 1, end - bar - 1) : s.substr(i + 1, bar - i - 1);
    i = end;
  }
  return o;
}
std::string shown(const std::string& s) { std::string o = s; std::replace(o.begin(), o.end(), '_', ' '); return o; }
std::string lower(const std::string& s) {
  std::string o;
  for (size_t i = 0; i < s.size(); i++) {
    unsigned char c = s[i];
    if (c >= 'A' && c <= 'Z') o += (char)(c + 32);
    else if (c == 0xC3 && i + 1 < s.size() && (unsigned char)s[i + 1] >= 0x80 && (unsigned char)s[i + 1] <= 0x9E && (unsigned char)s[i + 1] != 0x97) { o += (char)c; o += (char)((unsigned char)s[++i] + 0x20); }
    else o += (char)c;
  }
  return o;
}
std::string bare(const std::string& w) {
  auto letter = [&](size_t i) { unsigned char c = w[i]; if (std::isalnum(c) || c == '_') return true; return c == 0xC3 || (c >= 0x80 && c < 0xC0 && i > 0 && (unsigned char)w[i - 1] == 0xC3); };
  size_t a = 0, b = w.size();
  while (a < b && !letter(a)) a++;
  while (b > a && !letter(b - 1)) b--;
  return w.substr(a, b - a);
}
std::vector<std::string> wordsOf(const std::string& s) { std::vector<std::string> v; std::istringstream in(s); std::string w; while (in >> w) v.push_back(w); return v; }
std::string ptNumber(int n) {
  static const char* A[20] = {"zero", "um", "dois", "três", "quatro", "cinco", "seis", "sete", "oito", "nove", "dez", "onze", "doze", "treze", "quatorze", "quinze", "dezesseis", "dezessete", "dezoito", "dezenove"};
  static const char* T[10] = {"", "", "vinte", "trinta", "quarenta", "cinquenta", "sessenta", "setenta", "oitenta", "noventa"};
  static const char* H[10] = {"", "cento", "duzentos", "trezentos", "quatrocentos", "quinhentos", "seiscentos", "setecentos", "oitocentos", "novecentos"};
  if (n < 20) return A[std::max(0, n)];
  if (n == 100) return "cem";
  if (n > 100) return n % 100 ? std::string(H[n / 100 % 10]) + " e " + ptNumber(n % 100) : H[n / 100 % 10];
  return n % 10 ? std::string(T[n / 10 % 10]) + " e " + A[n % 10] : T[n / 10 % 10];
}

namespace Content {
std::vector<Scene> scenes;
std::vector<Ware> wares;
std::vector<Order> orders;
std::vector<Thanks> thanks;
std::vector<Pair> pairs;
std::vector<Level> earLevels, drumLevels, verseLevels, weekLevels;
std::vector<Station> stations;
std::vector<Recipe> recipes;
std::vector<Thing> things, animals;
std::vector<Task> tasks, clues;
std::vector<Verb> verbs;
std::vector<Conj> tables;
std::vector<Gap> gaps;
std::vector<Verse> verses;
std::vector<Plan> plans;
std::vector<Sticker> stickers;
std::vector<Word> words;
static std::map<std::string, Gloss> glosses;
static std::map<std::string, int> entries;
static std::map<std::string, std::string> names;
static std::set<std::string> proper;

static std::string trim(const std::string& s) { size_t a = s.find_first_not_of(" \t"), b = s.find_last_not_of(" \t"); return a == std::string::npos ? "" : s.substr(a, b - a + 1); }
// cells between | , but not those inside {..|..}
static std::vector<std::string> cells(const std::string& s) {
  std::vector<std::string> o(1);
  int d = 0;
  for (char c : s) { if (c == '{') d++; if (c == '}') d--; if (c == '|' && d == 0) o.emplace_back(); else o.back() += c; }
  for (auto& c : o) c = trim(c);
  return o;
}
static std::vector<std::string> linesOf(const std::string& path) {
  std::vector<std::string> v;
  BLArray<uint8_t> a = loadBytes(path);
  if (a.is_empty()) std::fprintf(stderr, "missing text %s\n", path.c_str());
  std::istringstream in(std::string((const char*)a.data(), a.size()));
  std::string l;
  while (std::getline(in, l)) { if (!l.empty() && l.back() == '\r') l.pop_back(); if (!trim(l).empty() && l[0] != '#') v.push_back(l); }
  return v;
}
static std::string at(const std::vector<std::string>& c, size_t i) { return i < c.size() ? c[i] : std::string(); }
static Answer answer(const std::string& r) {
  Answer a;
  size_t p = r.find("||");
  auto c = cells(p == std::string::npos ? r : r.substr(0, p));
  a.pts = std::atoi(at(c, 0).c_str()); a.pt = at(c, 1); a.de = at(c, 2); a.mood = at(c, 3); a.note = at(c, 4);
  if (p != std::string::npos) { auto q = cells(r.substr(p + 2)); a.reply = true; a.rpt = at(q, 0); a.rde = at(q, 1); }
  return a;
}
// "key rest" of a line
static std::pair<std::string, std::string> keyed(const std::string& l) { size_t sp = l.find(' '); return {l.substr(0, sp), sp == std::string::npos ? "" : trim(l.substr(sp + 1))}; }
static void loadStation(const std::string& path) {
  stations.emplace_back();
  Station& st = stations.back();
  const int no = (int)stations.size() - 1;
  bool in = false; Answer before;
  for (auto& l : linesOf(path)) {
    auto [k, r] = keyed(l);
    auto c = cells(r);
    if (k == "station") { st.title = at(c, 1); st.bg = at(c, 2); st.game = at(c, 3); st.gameLabel = at(c, 4); st.music = at(c, 5); st.gameCall = at(c, 6); continue; }
    if (k == "person") { st.people.push_back({at(c, 0), at(c, 1), std::atoi(at(c, 2).c_str())}); names[at(c, 0)] = at(c, 1); continue; }
    if (k == "names") { for (auto& w : wordsOf(r)) proper.insert(w); continue; }
    if (k == "scene") { Scene s; s.id = at(c, 0); s.title = at(c, 1); s.bg = at(c, 2); s.who = at(c, 3); s.goal = at(c, 4); s.station = no; st.scenes.push_back((int)scenes.size()); scenes.push_back(s); in = true; continue; }
    if (!in) continue;
    Scene& s = scenes.back();
    auto add = [&](Item::Kind kind) -> Item& { s.items.emplace_back(); s.items.back().kind = kind; return s.items.back(); };
    if (k == "view") std::sscanf(r.c_str(), "%f %f %f", &s.vx, &s.vy, &s.zoom);
    else if (k == "call") s.call = r;
    else if (k == "evening") s.evening = true;
    else if (k == "finale") s.finale = true;
    else if (k == "needs") s.needs = wordsOf(r);
    else if (k == "stickers") s.stickers = wordsOf(r);
    else if (k == "unlock") s.unlock = r;
    else if (k == "recipe") s.recipe = r;
    else if (k == "intro") add(Item::INTRO).de = r;
    else if (k == "say" || k == "hear" || k == "mumble") { Item& i = add(k == "say" ? Item::SAY : k == "hear" ? Item::HEAR : Item::MUMBLE); i.mood = at(c, 0); i.pt = at(c, 1); i.de = at(c, 2); }
    else if (k == "tip") { Item& i = add(Item::TIP); i.pt = at(c, 0); i.de = at(c, 1); }
    else if (k == "build") add(Item::BUILD).de = r;
    else if (k == "choose") add(Item::CHOOSE).de = r;
    else if (s.items.empty()) continue;
    else if (k == "ask") s.items.back().ask = r;
    else if (k == "yes") s.items.back().options.insert(s.items.back().options.begin(), r);
    else if (k == "no") s.items.back().options.push_back(r);
    else if (k == "ok" || k == "opt") {
      Answer a = answer(r);
      if (a.note == "=") {   // the note, and unless there is another one the reply, of the answer before
        a.note = before.note;
        if (!a.reply) { a.reply = before.reply; a.rpt = before.rpt; a.rde = before.rde; }
      }
      before = a;
      s.items.back().ok.push_back(a);
    }
    else if (k == "extra") s.items.back().extra = wordsOf(r);
    else if (k == "wrong") s.items.back().wrong.push_back({at(c, 0), at(c, 1)});
    else std::fprintf(stderr, "text: unknown line %s\n", l.c_str());
  }
}
static int find(const std::vector<Thing>& v, const std::string& id) { for (size_t i = 0; i < v.size(); i++) if (v[i].id == id) return (int)i; std::fprintf(stderr, "text: unknown thing %s\n", id.c_str()); return 0; }
static std::string withoutArticle(const std::string& s) { for (const char* a : {"o ", "a ", "os ", "as ", "um ", "uma ", "eu "}) if (s.rfind(a, 0) == 0) return s.substr(std::string(a).size()); return s; }
bool load(const std::string& base) {
  textDir = base;
  const std::string dir = en() ? base + "/en" : base;
  scenes.clear(); wares.clear(); orders.clear(); thanks.clear(); pairs.clear(); earLevels.clear(); drumLevels.clear(); verseLevels.clear(); weekLevels.clear(); stations.clear(); recipes.clear();
  things.clear(); animals.clear(); tasks.clear(); clues.clear(); verbs.clear(); tables.clear(); gaps.clear(); verses.clear(); plans.clear(); stickers.clear(); words.clear(); glosses.clear(); entries.clear(); names.clear(); proper.clear();
  for (int i = 1; i <= 8; i++) loadStation(dir + "/station" + std::to_string(i) + ".txt");
  for (auto& l : linesOf(dir + "/padaria.txt")) {
    size_t sp = l.find(' ');
    std::string k = l.substr(0, sp);
    auto c = cells(l.substr(sp + 1));
    if (k == "ware") wares.push_back({at(c, 0), at(c, 1), at(c, 2), at(c, 3) == "f", std::atoi(at(c, 4).c_str()), at(c, 5)});
    if (k == "order") {
      Order o; o.level = std::atoi(at(c, 0).c_str()); o.who = at(c, 1); o.pt = at(c, 3); o.de = at(c, 4);
      std::string w = at(c, 2); std::replace(w.begin(), w.end(), ',', ' ');
      auto v = wordsOf(w);
      for (size_t i = 0; i + 1 < v.size(); i += 2) for (size_t j = 0; j < wares.size(); j++) if (wares[j].id == v[i]) o.want.push_back({(int)j, std::atoi(v[i + 1].c_str())});
      orders.push_back(o);
    }
    if (k == "danke" || k == "falsch") thanks.push_back({at(c, 0), at(c, 1), at(c, 2), k == "danke"});
  }
  for (auto& l : linesOf(dir + "/ohr.txt")) {
    size_t sp = l.find(' ');
    auto c = cells(l.substr(sp + 1));
    if (l.compare(0, sp, "level") == 0) earLevels.push_back({at(c, 0), at(c, 1)});
    else pairs.push_back({std::atoi(at(c, 0).c_str()), at(c, 1), at(c, 2), at(c, 3), at(c, 4), at(c, 5)});
  }
  for (auto& l : linesOf(dir + "/sticker.txt")) { auto c = cells(l.substr(l.find(' ') + 1)); stickers.push_back({at(c, 0), at(c, 1), at(c, 2), stickers.size() < 12 ? 0 : (int)(stickers.size() - 6) / 6}); }   // twelve of the first station, then six each
  for (auto& l : linesOf(dir + "/woerter.txt")) { auto c = cells(l); words.push_back({at(c, 0), at(c, 1), at(c, 2), at(c, 3), (int)words.size()}); }
  for (auto& l : linesOf(dir + "/glossar.txt")) { auto c = cells(l); glosses[lower(at(c, 0))] = {at(c, 1), at(c, 2)}; }
  for (auto& l : linesOf(dir + "/verben.txt")) {
    auto [k, r] = keyed(l);
    auto c = cells(r);
    if (k == "verb") {
      Conj v; v.kind = std::atoi(at(c, 0).c_str()); v.inf = at(c, 1); v.de = at(c, 2); v.ger = at(c, 6);
      for (int t = 0; t < 3; t++) { auto f = wordsOf(at(c, 3 + t)); for (size_t p = 0; p < 4 && p < f.size(); p++) v.form[t][p] = f[p]; }
      tables.push_back(v);
    }
    if (k == "gap") {
      Gap q; q.verb = -1; for (size_t i = 0; i < tables.size(); i++) if (tables[i].inf == at(c, 0)) q.verb = (int)i;
      q.tense = std::atoi(at(c, 1).c_str()); q.person = std::atoi(at(c, 2).c_str()); q.who = at(c, 3); q.de = at(c, 5);
      std::string s = at(c, 4); size_t a = s.find('['), b = s.find(']');
      if (q.verb < 0 || a == std::string::npos || b == std::string::npos) continue;
      q.before = s.substr(0, a); q.form = s.substr(a + 1, b - a - 1); q.after = s.substr(b + 1); gaps.push_back(q);
    }
  }
  // forms of the tables that never occur in a conversation get a meaning, too
  static const char* WHO[4] = {"eu", "você", "nós", "vocês"};
  for (auto& v : tables) {
    std::map<std::string, std::string> say;
    const char* when[3] = {tr("heute", "today"), tr("gestern", "yesterday"), tr("früher immer", "in the old days")};
    for (int t = 0; t < 3; t++) for (int p = 0; p < 4; p++) {
      if (v.kind == 2 && p != 1) continue;
      std::string& q = say[v.form[t][p]];
      if (q.empty()) q = std::string(v.kind == 2 ? "" : WHO[p]) + (v.kind == 2 ? "" : ", ") + when[t];
      else if (q.find(when[t]) == std::string::npos) q += std::string(tr(" oder ", " or ")) + when[t];
      else if (v.kind != 2 && t == 2) q = std::string("eu, você, ") + when[t];
    }
    say[v.ger] = tr("gerade dabei", "right now"); say[v.inf] = "";
    for (auto& [f, q] : say) if (!glosses.count(f)) glosses[f] = {v.de + (q.empty() ? "" : " (" + q + ")"), f == v.inf ? "" : v.inf};
  }
  // which entry of the notebook stands for which word
  for (auto& w : words) {
    std::string s = w.pt + " /";
    for (size_t i = 0, e; (e = s.find(" /", i)) != std::string::npos; i = e + 2) {
      std::string p = lower(trim(s.substr(i, e - i)));
      while (!p.empty() && (std::string(".!?").find(p.back()) != std::string::npos)) p.pop_back();
      for (auto& q : {p, withoutArticle(p)}) if (q.find(' ') == std::string::npos && !entries.count(q)) entries[q] = w.index;
    }
  }
  for (auto& l : linesOf(dir + "/rezepte.txt")) {
    auto [k, r] = keyed(l);
    auto c = cells(r);
    if (k == "recipe") { Recipe q; q.id = at(c, 0); q.title = at(c, 1); q.what = at(c, 2); q.from = at(c, 3); q.word = at(c, 4); recipes.push_back(q); }
    else if (recipes.empty()) continue;
    else if (k == "zutat") recipes.back().parts.push_back({at(c, 0), at(c, 1)});
    else if (k == "schritt") recipes.back().steps.push_back(r);
    else if (k == "hilde") recipes.back().hilde = r;
  }
  for (auto& l : linesOf(dir + "/kueche.txt")) {
    auto [k, r] = keyed(l);
    auto c = cells(r);
    if (k == "thing") things.push_back({at(c, 0), at(c, 1), at(c, 2)});
    if (k == "task") { Task t; t.level = std::atoi(at(c, 0).c_str()); t.pt = at(c, 1); t.de = at(c, 2); for (auto& w : wordsOf(at(c, 3))) t.want.push_back(find(things, w)); tasks.push_back(t); }
  }
  for (auto& l : linesOf(dir + "/safari.txt")) {
    auto [k, r] = keyed(l);
    auto c = cells(r);
    if (k == "animal") animals.push_back({at(c, 0), at(c, 1), at(c, 2)});
    if (k == "clue") { Task t; t.level = std::atoi(at(c, 0).c_str()); t.want = {find(animals, at(c, 1))}; t.pt = at(c, 2); t.de = at(c, 3); clues.push_back(t); }
  }
  for (auto& l : linesOf(dir + "/trommeln.txt")) {
    auto [k, r] = keyed(l);
    auto c = cells(r);
    if (k == "level") drumLevels.push_back({at(c, 0), at(c, 1)});
    if (k == "verb") { Verb v; v.level = std::atoi(at(c, 0).c_str()); v.inf = at(c, 1); v.de = at(c, 2); for (int i = 0; i < 4; i++) v.form[i] = at(c, 3 + i); verbs.push_back(v); }
  }
  for (auto& l : linesOf(dir + "/cordel.txt")) {
    auto [k, r] = keyed(l);
    auto c = cells(r);
    if (k == "level") verseLevels.push_back({at(c, 0), at(c, 1)});
    if (k == "verse") {
      Verse v; v.level = std::atoi(at(c, 0).c_str()); v.right = at(c, 2); v.de = at(c, 4);
      std::string s = at(c, 1) + " /";
      size_t i = 0;
      for (auto& q : v.lines) { size_t e = s.find('/', i); if (e == std::string::npos) break; q = trim(s.substr(i, e - i)); i = e + 1; }
      auto w = wordsOf(at(c, 3)); for (size_t j = 0; j < 2 && j < w.size(); j++) v.wrong[j] = w[j];
      verses.push_back(v);
    }
  }
  for (auto& l : linesOf(dir + "/woche.txt")) {
    auto [k, r] = keyed(l);
    auto c = cells(r);
    if (k == "level") weekLevels.push_back({at(c, 0), at(c, 1)});
    if (k == "plan") { Plan p; p.level = std::atoi(at(c, 0).c_str()); p.pt = at(c, 1); p.de = at(c, 2); p.day = std::atoi(at(c, 3).c_str()); p.part = at(c, 4) == "-" ? -1 : std::atoi(at(c, 4).c_str()); p.note = at(c, 5); plans.push_back(p); }
  }
  return !scenes.empty() && !wares.empty();
}
const Scene* scene(const std::string& id) { for (auto& s : scenes) if (s.id == id) return &s; return nullptr; }
const Sticker* sticker(const std::string& id) { for (auto& s : stickers) if (s.id == id) return &s; return nullptr; }
const Recipe* recipe(const std::string& id) { for (auto& r : recipes) if (r.id == id) return &r; return nullptr; }
int stationOf(const std::string& id) {
  if (id == "radio") return 0;
  if (auto* s = scene(id)) return s->station;
  for (size_t i = 0; i < stations.size(); i++) if (stations[i].game == id) return (int)i;
  return -1;
}
std::string nameOf(const std::string& p) { auto it = names.find(p); return it == names.end() ? p : it->second; }
bool properName(const std::string& t) { return proper.count(t) > 0; }
const Gloss* gloss(const std::string& w) { auto it = glosses.find(lower(bare(w))); return it == glosses.end() ? nullptr : &it->second; }
const Word* entryFor(const std::string& w) { auto it = entries.find(lower(bare(w))); return it == entries.end() ? nullptr : &words[it->second]; }
std::string recordingOf(const std::string& w) { const Word* e = entryFor(w); return e ? e->pt : lower(bare(w)); }
}  // namespace Content
size_t Conj::stem(int t, int p) const {
  static const std::string OE = "\u00f4r";
  std::string s = inf.substr(0, inf.size() - (inf.size() > 3 && inf.compare(inf.size() - 3, 3, OE) == 0 ? 3 : 2));
  const std::string& f = form[t][p];
  size_t n = 0; while (n < s.size() && n < f.size() && s[n] == f[n]) n++;
  while (n > 0 && n < f.size() && ((unsigned char)f[n] & 0xC0) == 0x80) n--;            // not in the middle of a letter
  return n;
}
bool Conj::regular(int t, int p) const {
  static const char* E[3][3][4] = {{{"o", "a", "amos", "am"}, {"ei", "ou", "amos", "aram"}, {"ava", "ava", "\u00e1vamos", "avam"}},
                                   {{"o", "e", "emos", "em"}, {"i", "eu", "emos", "eram"}, {"ia", "ia", "\u00edamos", "iam"}},
                                   {{"o", "e", "imos", "em"}, {"i", "iu", "imos", "iram"}, {"ia", "ia", "\u00edamos", "iam"}}};
  size_t i = std::string("aei").find(inf[inf.size() - 2]);
  return i != std::string::npos && form[t][p] == inf.substr(0, inf.size() - 2) + E[i][t][p];
}
// the verse as it was recorded: the same rules as verse() in tools/content.py
std::string Verse::spoken() const {
  std::string s;
  for (int i = 0; i < 4; i++) {
    if (i) { char e = s.empty() ? ' ' : s.back(); bool quote = s.size() > 3 && s.compare(s.size() - 3, 3, "”") == 0; s += e == ',' || e == '.' || e == ':' || quote ? " " : ", "; }
    s += lines[i];
  }
  return s + " " + right + ".";
}
}  // namespace TB
