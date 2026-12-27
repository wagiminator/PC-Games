// TUDO BEM?: the verbs – their tables in Hilde's notebook and the exercise that asks for the forms
#include <algorithm>
#include <cmath>
#include <set>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "store.h"

namespace I = Input;

namespace TB {
using namespace UI;
using Content::tables;

namespace Verbs {
/* ---------- which verb, how it is said, how well it is known ---------- */
int of(const std::string& word) {
  std::string w = lower(bare(word));
  for (size_t i = 0; i < tables.size(); i++) if (tables[i].inf == w) return (int)i;
  auto* g = Content::gloss(w);
  if (!g || g->base.empty()) return -1;
  std::string b = g->base.substr(0, g->base.find(','));
  for (size_t i = 0; i < tables.size(); i++) if (tables[i].inf == b) return (int)i;
  return -1;
}
// the verbs of the player: first the words added by hand, then those of the pages that are open
static std::vector<int> mine() {
  std::vector<int> v;
  for (auto& c : [] { auto a = Vocab::cards(); std::stable_partition(a.begin(), a.end(), [](const Vocab::Card& k) { return k.own; }); return a; }()) {
    std::string w = c.pt.rfind("eu ", 0) == 0 ? c.pt.substr(3) : c.pt;
    int i = w.find(' ') == std::string::npos ? of(w) : -1;
    if (i >= 0 && std::find(v.begin(), v.end(), i) == v.end()) v.push_back(i);
  }
  return v;
}
static std::set<int> ownSet;                      // counted when a page is opened or a word comes or goes, not for every picture
static void countOwn() { ownSet.clear(); for (auto& w : Vocab::ownWords()) { int i = of(w); if (i >= 0) ownSet.insert(i); } }
static bool ownVerb(int i) { return ownSet.count(i) > 0; }
static std::vector<int> group(int g) {            // 0 mine, 1 important, 2 regular, 3 all
  if (g == 0) return mine();
  std::vector<int> v;
  for (int i = 0; i < (int)tables.size(); i++) {
    auto& c = tables[i]; bool reg = c.kind == 0; for (int t = 0; t < 3; t++) for (int p = 0; p < 4; p++) reg &= c.regular(t, p);
    if (g == 3 || (g == 1 && (c.kind == 1 || c.inf == "haver")) || (g == 2 && reg)) v.push_back(i);
  }
  if (g == 3) std::sort(v.begin(), v.end(), [](int a, int b) { return tables[a].inf < tables[b].inf; });
  return v;
}
static std::string slot(int v, int t) { return "vb_" + tables[v].inf + "_" + std::to_string(t); }
static int level(int v, int t) { return (int)U::clamp((float)Store::getNum(slot(v, t), 0), 0, 5); }
static const char* tenseName(int t) { const char* N[3] = {tr("HEUTE", "TODAY"), tr("GESTERN", "YESTERDAY"), tr("FRÜHER IMMER", "IN THE OLD DAYS")}; return N[t]; }
static const char* tensePt(int t) { static const char* N[3] = {"presente", "pretérito perfeito", "imperfeito"}; return N[t]; }
static const char* COL[3] = {TEAL, RED, "#a86a10"};
static const char* PRON[4] = {"eu", "você, ele, ela, a gente", "nós", "vocês, eles, elas"};
static const char* pronDe(int p) { const char* N[4] = {tr("ich", "I"), tr("du, er, sie, wir", "you, he, she, we"), tr("wir", "we"), tr("ihr, sie", "you all, they")}; return N[p]; }
static std::string text(int v, int t, int p) { return tables[v].form[t][p]; }
// some forms sound different from the noun that is written the same way: they were recorded with "eu"
static std::string sound(int v, int t, int p) {
  std::string f = text(v, t, p);
  if (t == 0 && p == 0 && A::has("vok", "eu " + f)) return "eu " + f;
  std::string r = Content::recordingOf(f);
  return A::has("vok", f) ? f : r;
}
static void say(const std::string& r, bool next = false) { if (!A::has("vok", r)) { if (!next) A::hush(); return; } if (next) A::sayNext("vok", r); else A::say("vok", r); }
// the form with its ending in colour; returns its width
static float form(Canvas& ctx, int v, int t, int p, float x, float y, float size, float maxW, Align al = Align::Left) {
  const Conj& c = tables[v]; const std::string& f = c.form[t][p];
  size = fit(ctx, f, maxW, size, 800, "verb");
  size_t n = c.stem(t, p); std::string a = f.substr(0, n), b = f.substr(n);
  ctx.font(800, size, Family::Sans); float wa = (float)ctx.measureText(a), w = (float)ctx.measureText(f);
  if (al == Align::Center) x -= w / 2;
  plain(ctx, a, x, y, size, INK, Align::Left, 800); plain(ctx, b, x + wa, y, size, COL[t], Align::Left, 800);
  return w;
}

/* ---------- the pages in the notebook ---------- */
static int filter = 1, page = 0, sel = 0;
static std::vector<int> list;
static constexpr int PER = 8, FILTER = 2200, ROW = 2300, CELL = 2400, HEAR = 2430, GER = 2431, ADD = 2432, TRAIN = 2433;
static void fill() {
  countOwn();
  list = group(filter == 0 ? 0 : filter == 1 ? 1 : 3);
  auto it = std::find(list.begin(), list.end(), sel);
  if (it != list.end()) page = (int)(it - list.begin()) / PER; else { page = 0; if (!list.empty()) sel = list[0]; }
}
void show(int table) { if (table < 0) return; countOwn(); sel = table; filter = ownVerb(table) ? 0 : tables[table].kind == 1 ? 1 : 2; fill(); }
void tabEnter() { if (sel >= (int)tables.size()) sel = 0; if (filter == 0 && mine().empty()) filter = 1; fill(); }
bool tabInput(int c, const std::string& back, int from) {
  int n = std::max(1, ((int)list.size() + PER - 1) / PER);
  if (c >= FILTER && c < FILTER + 3) { filter = c - FILTER; fill(); A::sfx("page"); return true; }
  if (c == 7 || c == 8) { page = (page + (c == 7 ? n - 1 : 1)) % n; A::sfx("page"); return true; }
  if (c >= ROW && c < ROW + (int)list.size()) { sel = list[c - ROW]; say(tables[sel].inf); return true; }
  if (c >= CELL && c < CELL + 12) { say(sound(sel, (c - CELL) / 4, (c - CELL) % 4)); return true; }
  if (c == HEAR) { say(tables[sel].inf); return true; }
  if (c == GER) { say(tables[sel].ger); return true; }
  if (c == ADD) { auto& w = tables[sel].inf; if (Vocab::own(w)) { Vocab::remove(w); A::sfx("back", 0.6f); } else { Vocab::add(w); A::sfx("found", 0.5f); } { int s = sel, g = page; fill(); if (s != sel) sel = s; else if (filter != 0) page = g; } return true; }
  if (c == TRAIN) { A::sfx("ok"); Main::setState("verben", {tables[sel].inf, back, from}); return true; }
  return false;
}
static void dots(Canvas& ctx, float x, float y, int n) { for (int b = 0; b < 5; b++) { ctx.beginPath(); ctx.arc(x + b * 13, y, 4.6f, 0, U::TAU); ctx.fillStyle(b < n ? LEAF : "rgba(107,85,64,0.25)"); ctx.fill(); } }
void tabDraw(Canvas& ctx) {
  // the list
  const char* F[3] = {tr("MEINE", "MINE"), tr("WICHTIGE", "KEY"), tr("ALLE", "ALL")};
  static const float FX[3] = {60, 142, 252}, FW[3] = {78, 106, 76};
  for (int i = 0; i < 3; i++) button(ctx, FILTER + i, FX[i], 108, FW[i], 48, F[i], filter == i ? PRIMARY : QUIET, true, 16);
  if (list.empty()) box(ctx, tr("Hier stehen die Verben aus deinem Heft. Tippe im Gespräch auf ein Verb und dann auf „+ In mein Heft“, oder nimm hier unter ALLE eines dazu.", "The verbs from your notebook appear here. In a conversation, tap a verb and then “+ To my notebook”, or add one from ALL."), 66, 176, 260, 260, 19, SOFT, Align::Left, 700);
  for (int i = page * PER; i < std::min((page + 1) * PER, (int)list.size()); i++) {
    float y = 166 + (i - page * PER) * 56.f; auto& v = tables[list[i]];
    region(ROW + i, 60, y, 268, 54, true);
    if (list[i] == sel || hovered() == ROW + i) shape(ctx, 60, y, 268, 52, list[i] == sel ? "rgba(226,160,52,0.55)" : "rgba(226,160,52,0.25)", list[i] == sel ? INK : nullptr, 2.5f);
    plain(ctx, v.inf, 74, y + 17, 20, INK, Align::Left, 800, 230);
    plain(ctx, v.de, 74, y + 39, 15, SOFT, Align::Left, 700, 244);
    if (ownVerb(list[i])) tick(ctx, 308, y + 18, 16, LEAF);
  }
  int n = std::max(1, ((int)list.size() + PER - 1) / PER);
  if (n > 1) { button(ctx, 7, 60, 628, 60, 50, "<", QUIET, true, 24); button(ctx, 8, 268, 628, 60, 50, ">", QUIET, true, 24); plain(ctx, tr("Seite ", "Page ") + std::to_string(page + 1) + tr(" von ", " of ") + std::to_string(n), 194, 654, 18, INK, Align::Center, 800); }
  // the table
  const Conj& v = tables[sel];
  region(HEAR, 350, 104, 430, 60, true);
  speakerIcon(ctx, 376, 134, 26, hovered() == HEAR ? RED : SOFT, false);
  title(ctx, v.inf, 404, 134, 40, RED, Align::Left);
  ctx.font(700, 40, Family::Display); float iw = (float)ctx.measureText(v.inf);
  plain(ctx, v.de, 404 + iw + 22, 138, 21, INK, Align::Left, 800, 806 - iw - 22);
  static const float X0 = 556, CW = 224;
  for (int t = 0; t < 3; t++) {
    float x = X0 + t * CW;
    shape(ctx, x, 174, CW - 8, 54, t == 0 ? "rgba(31,100,102,0.18)" : t == 1 ? "rgba(178,66,40,0.16)" : "rgba(226,160,52,0.30)", nullptr, 0);
    plain(ctx, tenseName(t), x + 12, 192, 18, COL[t], Align::Left, 800, CW - 30); plain(ctx, tensePt(t), x + 12, 214, 14.5f, SOFT, Align::Left, 700, CW - 92);
    dots(ctx, x + CW - 74, 214, level(sel, t));
  }
  for (int p = 0; p < 4; p++) {
    float y = 234 + p * 68.f;
    if (v.kind == 2 && p != 1) continue;
    if (v.kind == 2) y = 234;
    if (v.kind == 2) { plain(ctx, tr("ohne Person", "no person"), 362, y + 22, 20, INK, Align::Left, 800, 186); plain(ctx, tr("es …", "it …"), 362, y + 45, 15, SOFT, Align::Left, 700, 186); }
    else { plain(ctx, PRON[p], 362, y + 22, p % 2 ? 16.f : 22.f, INK, Align::Left, 800, 188); plain(ctx, pronDe(p), 362, y + 45, 15, SOFT, Align::Left, 700, 186); }
    for (int t = 0; t < 3; t++) {
      int id = CELL + t * 4 + p; float x = X0 + t * CW;
      region(id, x, y + 2, CW - 8, 60, true);
      if (hovered() == id) shape(ctx, x, y + 2, CW - 8, 60, "rgba(226,160,52,0.35)", nullptr, 0);
      form(ctx, sel, t, p, x + 12, y + 32, 25, CW - 28);
    }
    ctx.strokeStyle("rgba(34,28,24,0.16)"); ctx.lineWidth(1.5); ctx.beginPath(); ctx.moveTo(354, y + 65); ctx.lineTo(1220, y + 65); ctx.stroke();
  }
  // what can be built without a table of its own
  float y = v.kind == 2 ? 330 : 520;
  plain(ctx, tr("MORGEN", "TOMORROW"), 362, y, 16, "#4f6026", Align::Left, 800, 180);
  plain(ctx, v.kind == 2 ? "vai " + v.inf : "vou, vai, vamos, vão + " + v.inf, X0 + 12, y, 20, INK, Align::Left, 800, 640);
  plain(ctx, tr("GERADE JETZT", "RIGHT NOW"), 362, y + 34, 16, "#4f6026", Align::Left, 800, 180);
  region(GER, X0, y + 16, 664, 44, true); if (hovered() == GER) shape(ctx, X0, y + 16, 656, 40, "rgba(226,160,52,0.35)", nullptr, 0);
  plain(ctx, (v.kind == 2 ? "tá " : "tô, tá, estamos, tão + ") + v.ger, X0 + 12, y + 36, 20, INK, Align::Left, 800, 640);
  if (v.kind == 2) box(ctx, v.inf == "haver" ? tr("Im Alltag sagt man meist „tem“ statt „há“: Tem café? Bei Zeitangaben bleibt „há“: há três dias, seit drei Tagen.", "In everyday speech people mostly say “tem” instead of “há”: Tem café? For time, “há” stays: há três dias, for three days.") : tr("Dieses Verb gibt es fast nur in dieser einen Form.", "This verb is almost only used in this one form."), 362, 410, 850, 90, 20, SOFT, Align::Left, 700);
  plain(ctx, tr("Tippe auf eine Form, um sie zu hören. Farbig ist, was sich ändert.", "Tap a form to hear it. The colored part is what changes."), 362, 590, 17, SOFT, Align::Left, 700, 850);
  bool own = Vocab::own(v.inf);
  button(ctx, ADD, 356, 620, 330, 58, own ? tr("AUS MEINEM HEFT NEHMEN", "TAKE OUT OF MY NOTEBOOK") : tr("+ IN MEIN HEFT", "+ TO MY NOTEBOOK"), QUIET, true, 18);
  button(ctx, TRAIN, 880, 620, 340, 58, tr("DIESES VERB ÜBEN", "PRACTICE THIS VERB"), PRIMARY, true, 20);
}

/* ---------- the exercise ---------- */
struct Build : State {
  enum { PICK, ASK, OVER } screen = PICK;
  enum { FORM, ENDING, GAP };
  struct Q { int v, t, p, kind; const Gap* gap; std::string pron, right; std::vector<std::string> opt; };
  std::string back, only; int from = 0, src = 1; bool on[3] = {true, true, true};
  std::vector<Q> qs; std::vector<std::pair<int, int>> missed; int at = 0, right = 0, picked = -1; float t = 0, shake = 0; int count[4] = {};
  void enter(const Arg& a) override {
    back = a.back; from = a.level; only = a.id; screen = PICK; t = 0;
    src = (int)U::clamp((float)Store::getNum("vq_src", 1), 0, 3); int m = (int)Store::getNum("vq_t", 7); if (!(m & 7)) m = 7; for (int i = 0; i < 3; i++) on[i] = m >> i & 1;
    if (src == 0 && mine().empty()) src = 1;
    for (int i = 0; i < 4; i++) count[i] = (int)group(i).size();
    A::hush(); A::music("cafe_colonial", 0.4f);
    if (!only.empty()) { if (of(only) < 0) only.clear(); else { on[0] = on[1] = on[2] = true; begin(); } }
  }
  void home() { A::hush(); Main::setState("heft", {"verben", back, from}); }
  void begin() {
    std::vector<int> vs = only.empty() ? group(src) : std::vector<int>{of(only)};
    struct Cand { int v, t; float w; };
    std::vector<Cand> c;
    for (int v : vs) for (int i = 0; i < 3; i++) if (on[i]) c.push_back({v, i, level(v, i) + U::rand(1.8f)});       // the shaky ones first
    std::sort(c.begin(), c.end(), [](const Cand& a, const Cand& b) { return a.w < b.w; });
    qs.clear(); missed.clear(); at = right = 0;
    std::set<std::string> asked; std::vector<int> perVerb(tables.size(), 0);
    for (int cap = vs.size() >= 10 ? 1 : vs.size() >= 5 ? 2 : 12, round = 0; round < 14 && (int)qs.size() < 10; round++, cap += round > 1) for (auto& k : c) {
      if ((int)qs.size() >= 10) break;
      if (perVerb[k.v] >= cap) continue;
      Q q = make(k.v, k.t);
      if (!asked.insert(tables[q.v].inf + (q.gap ? q.gap->whole() : q.right + std::to_string(q.t) + std::to_string(q.p))).second) continue;
      perVerb[k.v]++; qs.push_back(q);
    }
    std::shuffle(qs.begin(), qs.end(), U::rngEngine);
    screen = ASK; ask();
  }
  Q make(int v, int te) {
    const Conj& c = tables[v];
    Q q{v, te, c.kind == 2 ? 1 : U::randi(0, 3), FORM, nullptr, "", "", {}};
    std::vector<const Gap*> gs; for (auto& g : Content::gaps) if (g.verb == v && g.tense == te) gs.push_back(&g);
    if (!gs.empty() && U::random() < 0.62f) { q.kind = GAP; q.gap = U::pick(gs); q.p = q.gap->person; }
    q.right = c.form[te][q.p];
    static const std::vector<std::string> P1 = {"você", "ele", "ela", "a gente"}, P3 = {"vocês", "eles", "elas"};
    q.pron = c.kind == 2 ? "" : q.p == 0 ? "eu" : q.p == 1 ? U::pick(P1) : q.p == 2 ? "nós" : U::pick(P3);
    std::vector<std::string> o;
    auto put = [&](const std::string& s, size_t max) { if (o.size() < max && !s.empty() && s != q.right && std::find(o.begin(), o.end(), s) == o.end()) o.push_back(s); };
    size_t stem = c.inf.size() - 2;
    if (q.kind == FORM && c.kind == 0 && c.regular(te, q.p) && U::random() < 0.6f) {
      // the ending is missing: the endings of this verb in all persons and times
      q.kind = ENDING; std::string whole = q.right; q.right = whole.substr(stem);
      std::vector<std::string> e; for (int i = 0; i < 3; i++) for (int p = 0; p < 4; p++) if (c.regular(i, p)) e.push_back(c.form[i][p].substr(stem));
      std::shuffle(e.begin(), e.end(), U::rngEngine);
      for (int p = 0; p < 4; p++) if (c.regular(te, p)) put(c.form[te][p].substr(stem), 3);
      for (auto& s : e) put(s, 5);
    } else {
      std::vector<int> p = {0, 1, 2, 3}; std::shuffle(p.begin(), p.end(), U::rngEngine);
      if (c.kind == 2) { for (int i = 0; i < 3; i++) put(c.form[i][1], 3); put(c.inf, 3); }
      else { put(c.form[(te + U::randi(1, 2)) % 3][q.p], 1); for (int i : p) put(c.form[te][i], 3); for (int i : p) put(c.form[(te + 1) % 3][i], 3); }
    }
    o.push_back(q.right); std::shuffle(o.begin(), o.end(), U::rngEngine); q.opt = o;
    return q;
  }
  void ask() { picked = -1; t = 0; A::hush(); Lex::close(); }
  void sayIt() {
    const Q& q = qs[at];
    if (q.gap) { std::string w = q.gap->who; if (w == "m" && fem() && A::has("f", q.gap->whole())) w = "f"; if (A::has(w, q.gap->whole())) { A::say(w, q.gap->whole()); return; } }
    say(sound(q.v, q.t, q.p));
  }
  void pick(int i) {
    const Q& q = qs[at]; picked = i; t = 0; bool ok = q.opt[i] == q.right; right += ok;
    int l = level(q.v, q.t); Store::set(slot(q.v, q.t), (double)(ok ? std::min(5, l + 1) : std::max(0, l - 2)));
    if (!ok) { shake = 0.4f; missed.push_back({at, i}); }
    A::sfx(ok ? "right" : "wrong", 0.55f); sayIt();
  }
  void next() { if (++at >= (int)qs.size()) { screen = OVER; t = 0; A::hush(); A::sfx("found", 0.7f); } else ask(); }
  void input(double) override {
    int c = clicked();
    if (Test::autoplay && t > 0.5f) {
      if (screen == PICK) begin();
      else if (screen == ASK) { if (picked < 0) { int k = 0; if (at % 3) while (qs[at].opt[k] != qs[at].right) k++; pick(k); } else next(); }
      return;
    }
    if (screen == ASK && Lex::click(c)) return;
    if (backPressed(c)) { A::sfx("back"); if (screen == ASK && only.empty()) { A::hush(); screen = PICK; } else home(); return; }
    if (screen == PICK) {
      if (c >= 20 && c < 24) { src = c - 20; Store::set("vq_src", (double)src); A::sfx("tap", 0.5f); }
      if (c >= 30 && c < 33) { bool two = on[0] + on[1] + on[2] > 1; if (!on[c - 30] || two) on[c - 30] = !on[c - 30]; Store::set("vq_t", (double)(on[0] + 2 * on[1] + 4 * on[2])); A::sfx("tap", 0.5f); }
      if (c == 1) { A::sfx("ok"); begin(); }
    } else if (screen == ASK) {
      if (c == 10) sayIt();
      if (picked < 0) {
        for (int i = 0; i < (int)qs[at].opt.size(); i++) if (c == 40 + i || I::pressed.count("Digit" + std::to_string(i + 1))) { pick(i); return; }
      } else if (c == 1) { A::sfx("ok", 0.5f); next(); }
      else if (c == 11) { A::sfx("page"); show(qs[at].v); home(); }
    } else { if (c == 1) { A::sfx("ok"); begin(); } if (c == 2) { A::sfx("ok"); if (only.empty()) screen = PICK; else home(); } }
  }
  void update(double dt) override { t += (float)dt; shake = std::max(0.f, shake - (float)dt); }
  // the rule behind the form
  std::string why(const Q& q) const {
    const Conj& c = tables[q.v]; const std::string& f = c.form[q.t][q.p];
    std::string when;
    if (en()) when = q.t == 0 ? "today" : q.t == 1 ? "yesterday" : "in the old days"; else when = q.t == 0 ? "heute" : q.t == 1 ? "gestern" : "früher immer";
    std::string who = c.kind == 2 ? "" : std::string(PRON[q.p]) + ", ";
    if (c.regular(q.t, q.p)) return std::string(tr("Verben auf -", "Verbs ending in -")) + c.inf.substr(c.inf.size() - 2) + " (" + who + when + "): -" + f.substr(c.inf.size() - 2);
    if (c.kind == 1) return std::string(tr("Unregelmäßig, auswendig lernen: ", "Irregular, learn it by heart: ")) + (c.kind == 2 ? "" : q.pron + " ") + f + " (" + when + ")";
    return std::string(tr("Hier ändert sich der Stamm: ", "The stem changes here: ")) + c.inf + " → " + f + " (" + who + when + ")";
  }
  void draw(Canvas& ctx) override {
    beginFrame();
    Gfx::scenery(ctx, "cozinha", 0.4f);
    paper(ctx, 150, 84, 980, 606, nullptr, 9);
    if (screen == PICK) drawPick(ctx); else if (screen == OVER) drawOver(ctx); else drawAsk(ctx);
    if (screen != OVER) backButton(ctx);
    if (screen == ASK) Lex::popup(ctx);
    cursor(ctx);
  }
  void drawPick(Canvas& ctx) {
    title(ctx, tr("Verben bilden", "Building Verbs"), W / 2, 134, 42, RED);
    plain(ctx, tr("Zehn Aufgaben: die richtige Form, die richtige Endung oder die Lücke im Satz.", "Ten tasks: the right form, the right ending or the gap in a sentence."), W / 2, 180, 20, INK, Align::Center, 700, 920);
    plain(ctx, tr("WELCHE VERBEN?", "WHICH VERBS?"), 190, 228, 18, SOFT, Align::Left, 800);
    const int* n = count;
    const char* N[4] = {tr("Meine Verben", "My verbs"), tr("Wichtige unregelmäßige", "Important irregular"), tr("Regelmäßige", "Regular"), tr("Alle gemischt", "All mixed")};
    const char* D[4] = {tr("aus meinem Heft", "from my notebook"), "ser, ter, ir, fazer …", "falar, comer, abrir …", tr("alles aus dem Spiel", "everything in the game")};
    for (int i = 0; i < 4; i++) {
      float x = 190 + (i % 2) * 456, y = 246 + (i / 2) * 92;
      button(ctx, 20 + i, x, y, 444, 80, "", TILE, n[i] > 0, 22); if (src == i) shape(ctx, x, y, 444, 80, "rgba(109,128,56,0.32)", LEAF, 5);
      plain(ctx, N[i], x + 22, y + 29, 23, n[i] ? INK : SOFT, Align::Left, 800, 330); plain(ctx, n[i] ? D[i] : tr("noch keine", "none yet"), x + 22, y + 57, 17, SOFT, Align::Left, 700, 330);
      plain(ctx, std::to_string(n[i]), x + 420, y + 40, 26, src == i ? INK : SOFT, Align::Right, 800);
    }
    plain(ctx, tr("WANN?", "WHEN?"), 190, 452, 18, SOFT, Align::Left, 800);
    for (int i = 0; i < 3; i++) {
      float x = 190 + i * 304; button(ctx, 30 + i, x, 470, 292, 84, "", TILE, true, 21); if (on[i]) shape(ctx, x, 470, 292, 84, "rgba(109,128,56,0.32)", LEAF, 5);
      shape(ctx, x + 18, 496, 32, 32, "#fffaf0", INK, 2.5f); if (on[i]) tick(ctx, x + 34, 512, 22, LEAF);
      plain(ctx, tenseName(i), x + 64, 499, 20, INK, Align::Left, 800, 216); plain(ctx, i == 0 ? "eu falo" : i == 1 ? "eu falei" : "eu falava", x + 64, 527, 18, COL[i], Align::Left, 800, 216);
    }
    button(ctx, 1, 440, 592, 400, 72, tr("LOS GEHT’S", "LET’S GO"), PRIMARY, true, 26);
  }
  void drawOver(Canvas& ctx) {
    int n = (int)qs.size();
    title(ctx, right >= n - 1 ? "Perfeito!" : right * 2 >= n ? "Muito bem!" : "Devagar e sempre!", W / 2, 142, 46, RED);
    plain(ctx, std::to_string(right) + tr(" von ", " of ") + std::to_string(n) + tr(" Aufgaben richtig.", " tasks right."), W / 2, 200, 25, INK, Align::Center, 800);
    if (missed.empty()) {
      box(ctx, tr("Kein einziger Fehler. Beim nächsten Mal kommen andere Formen dran.", "Not a single mistake. Next time you will get other forms."), 340, 240, 600, 80, 22, INK, Align::Center, 600, true);
      Gfx::picture(ctx, Gfx::image("fig/dog_jump.png"), W / 2, 450, 220, 190);
    } else {
      plain(ctx, tr("Diese Formen schaust du dir am besten noch einmal an:", "Take another look at these forms:"), W / 2, 244, 20, SOFT, Align::Center, 700);
      int k = std::min(6, (int)missed.size());
      for (int i = 0; i < k; i++) {
        const Q& q = qs[missed[i].first]; float x = 200 + (i % 2) * 450, y = 270 + (i / 2) * 84;
        shape(ctx, x, y, 430, 74, "rgba(226,160,52,0.25)", nullptr, 0);
        std::string pr = tables[q.v].kind == 2 ? "" : q.pron + " "; plain(ctx, pr, x + 18, y + 26, 24, INK, Align::Left, 800); ctx.font(800, 24, Family::Sans); float pw = pr.empty() ? 0 : (float)ctx.measureText(pr + ".") - (float)ctx.measureText(".");
        form(ctx, q.v, q.t, q.p, x + 18 + pw, y + 26, 24, 390 - pw);
        plain(ctx, tables[q.v].inf + ", " + (en() ? (q.t == 0 ? "today" : q.t == 1 ? "yesterday" : "in the old days") : (q.t == 0 ? "heute" : q.t == 1 ? "gestern" : "früher immer")) + ": " + tables[q.v].de, x + 18, y + 54, 16, SOFT, Align::Left, 700, 398);
      }
    }
    button(ctx, 2, 300, 594, 320, 68, only.empty() ? tr("ANDERE AUSWAHL", "CHANGE SELECTION") : tr("ZUM HEFT", "TO THE NOTEBOOK"), QUIET, true, 21);
    button(ctx, 1, 660, 594, 320, 68, tr("NOCH EINE RUNDE", "ANOTHER ROUND"), PRIMARY, true, 21);
  }
  void drawAsk(Canvas& ctx) {
    const Q& q = qs[at]; const Conj& c = tables[q.v]; bool sol = picked >= 0, ok = sol && q.opt[picked] == q.right;
    float sx = shake > 0 ? std::sin(shake * 60) * 7 * shake : 0;
    plain(ctx, tr("Aufgabe ", "Task ") + std::to_string(at + 1) + tr(" von ", " of ") + std::to_string(qs.size()), W / 2, 112, 18, SOFT, Align::Center, 800);
    // the verb and the time
    title(ctx, c.inf, 190, 154, 34, RED, Align::Left); ctx.font(700, 34, Family::Display); float iw = (float)ctx.measureText(c.inf);
    plain(ctx, c.de, 190 + iw + 18, 158, 20, INK, Align::Left, 800, 640 - iw);
    static const char* TINT[3] = {"rgba(31,100,102,0.22)", "rgba(178,66,40,0.2)", "rgba(226,160,52,0.42)"};
    shape(ctx, 868, 130, 224, 50, TINT[q.t], INK, 2.5f); plain(ctx, tenseName(q.t), 980, 156, 20, INK, Align::Center, 800, 204);
    int n = (int)q.opt.size();
    if (q.gap) {
      const Gap& g = *q.gap;
      if (!sol) {
        // the sentence with a line in it
        std::string s = g.before + "_____" + g.after;
        box(ctx, s, 200 + sx, 200, 880, 92, 31, INK, Align::Center, 800, true);
      } else Lex::sentence(ctx, g.whole(), 200, 200, 880, 92, 31, Align::Center, true);
      box(ctx, g.de, 220, 296, 840, 54, 20, SOFT, Align::Center, 700, true);
    } else {
      std::string pr = c.kind == 2 ? "" : q.pron;
      ctx.font(800, 46, Family::Sans); float sp = (float)ctx.measureText("n") * 0.55f, pw = pr.empty() ? 0 : (float)ctx.measureText(pr) + sp;
      std::string st = q.kind == ENDING ? c.inf.substr(0, c.inf.size() - 2) : ""; float sw = st.empty() ? 0 : (float)ctx.measureText(st), gap = 150;
      const std::string& f = c.form[q.t][q.p]; float fw = (float)ctx.measureText(f), total = pw + (sol ? fw : sw + gap), x = W / 2 - total / 2 + sx, y = 258;
      if (!pr.empty()) plain(ctx, pr, x, y, 46, INK, Align::Left, 800);
      x += pw;
      if (sol) form(ctx, q.v, q.t, q.p, x, y, 46, 700);
      else { if (!st.empty()) plain(ctx, st, x, y, 46, INK, Align::Left, 800); shape(ctx, x + sw + 6, y - 30, gap - 12, 58, "rgba(255,250,240,0.8)", INK, 2.5f); plain(ctx, "?", x + sw + gap / 2, y + 1, 32, SOFT, Align::Center, 800); }
      plain(ctx, q.kind == ENDING ? tr("Welche Endung passt?", "Which ending fits?") : tr("Welche Form passt?", "Which form fits?"), W / 2, 322, 20, SOFT, Align::Center, 700);
    }
    // the answers
    float bw = n > 4 ? 288 : 440, gx = n > 4 ? 18 : 20; int col = n > 4 ? 3 : 2;
    for (int i = 0; i < n; i++) {
      int row = i / col, inRow = std::min(col, n - row * col); float x = W / 2 - (inRow * bw + (inRow - 1) * gx) / 2 + (i % col) * (bw + gx), y = 364 + row * 86;
      int st = !sol ? TILE : q.opt[i] == q.right ? RIGHT : i == picked ? WRONGS : TILE;
      button(ctx, 40 + i, x, y, bw, 74, (q.kind == ENDING ? "-" : "") + q.opt[i], st, !sol, 27);
    }
    if (sol) {
      shape(ctx, 180, 544, 920, 46, ok ? "rgba(109,128,56,0.28)" : "rgba(226,160,52,0.35)", nullptr, 0);
      plain(ctx, why(q), 196, 567, 19, INK, Align::Left, 800, 888);
      button(ctx, 10, 180, 602, 180, 54, tr("   Noch mal", "   Again"), QUIET, true, 18); speakerIcon(ctx, 208, 630, 22, INK, A::speaking());
      button(ctx, 11, 374, 602, 220, 54, tr("ZUR TABELLE", "TO THE TABLE"), QUIET, true, 18);
      button(ctx, 1, 880, 598, 220, 62, tr("WEITER", "NEXT"), PRIMARY, true, 23);
    } else for (int i = 0; i < (int)qs.size(); i++) { ctx.beginPath(); ctx.arc(W / 2 - (qs.size() - 1) * 15 + i * 30.f, 630, 9, 0, U::TAU); ctx.fillStyle(i < at ? OCHRE : i == at ? RED : "rgba(107,85,64,0.25)"); ctx.fill(); ctx.strokeStyle(INK); ctx.lineWidth(2); ctx.stroke(); }
  }
};
}  // namespace Verbs
void initVerbs() { registerState("verben", new Verbs::Build()); }
}  // namespace TB
