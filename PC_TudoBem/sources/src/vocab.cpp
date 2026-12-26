// TUDO BEM?: the words of the player – the entries of the notebook, the words added by hand, the memory for practice,
// and sentences in which every word can be tapped
#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include "audio.h"
#include "game.h"
#include "store.h"

namespace TB {
namespace Vocab {
static double now() { SDL_Time t = 0; SDL_GetCurrentTime(&t); return t / 1e9; }
static std::string key(const std::string& w) { return lower(bare(w)); }
/* ---------- words added by hand: m_<word> = number in the order of adding ---------- */
bool own(const std::string& w) { return Store::getNum("m_" + key(w), 0) > 0; }
bool canAdd(const std::string& w) { auto* q = Content::gloss(w); return q && q->de.find(tr("(Name)", "(name)")) == std::string::npos && q->de.find(tr("(Kurzform", "(nickname")) == std::string::npos; }
bool inBook(const std::string& w) { auto* e = Content::entryFor(w); return own(w) || (e && Progress::wordOpen(*e)); }
void add(const std::string& w) { if (own(w) || !canAdd(w)) return; double n = Store::getNum("ownWords", 0) + 1; Store::set("ownWords", n); Store::set("m_" + key(w), n); }
void remove(const std::string& w) { Store::set("m_" + key(w), 0.0); }
std::vector<std::string> ownWords() {
  std::vector<std::pair<double, std::string>> v;
  for (auto& k : Store::keys("m_")) { double n = Store::getNum(k, 0); if (n > 0) v.push_back({n, k.substr(2)}); }
  std::sort(v.begin(), v.end());
  std::vector<std::string> o; for (auto& p : v) o.push_back(p.second);
  return o;
}
/* ---------- practice: every word sits in a box, 0 (new) to 5 (safe); the higher the box, the later it comes back ---------- */
// the first version counted the entries of the notebook: w_<number>, d_<number>
static std::string old(const Card& c) { return !c.own && c.index < 70 ? std::to_string(c.index) : ""; }
int box(const Card& c) { std::string o = old(c); return (int)Store::getNum("b_" + c.key, o.empty() ? 0 : Store::getNum("w_" + o, 0)); }
static double due(const Card& c) { std::string o = old(c); return Store::getNum("t_" + c.key, o.empty() ? 0 : Store::getNum("d_" + o, 0)); }
bool ready(const Card& c) { return due(c) <= now(); }
void answered(const Card& c, bool right) {
  static const double WAIT[6] = {0, 600, 86400, 3 * 86400, 10 * 86400, 30 * 86400};
  int b = right ? std::min(5, box(c) + 1) : 0;
  Store::set("b_" + c.key, (double)b);
  Store::set("t_" + c.key, std::floor((now() + WAIT[b]) / 60) * 60);
}
Card cardOf(const Word& w) { return {w.pt, w.pt, w.de, w.hint, w.pt, false, w.index}; }
Card cardOf(const std::string& w) {
  auto* q = Content::gloss(w);
  return {"+" + w, w, q ? q->de : "?", q && !q->base.empty() ? tr("von: ", "from: ") + q->base : "", Content::recordingOf(w), true, -1};
}
std::vector<Card> cards() {
  std::vector<Card> v;
  for (auto& w : Content::words) if (Progress::wordOpen(w)) v.push_back(cardOf(w));
  for (auto& w : ownWords()) v.push_back(cardOf(w));
  return v;
}
}  // namespace Vocab

/* ---------- sentences in which every word can be tapped ---------- */
namespace Lex {
using namespace UI;
struct Spot { std::string w; float x, y, ww, h; };
static std::vector<Spot> spots;
static Spot sel; static bool isOpen = false;
static constexpr int FIRST = 500, LAST = 680, PANEL = 690, ADD = 691, HEAR = 692;
void begin() { spots.clear(); }
void close() { isOpen = false; }
bool open() { return isOpen; }
float sentence(Canvas& ctx, const std::string& s, float x, float y, float w, float maxH, float size, Align align, bool middle) {
  auto ws = wordsOf(s);
  float lh = 0;
  size_t first = spots.size();
  std::vector<float> rowW;
  for (;; size -= 1) {
    ctx.font(800, size, Family::Sans);
    lh = size * 1.36f;
    float xx = 0, sp = (float)ctx.measureText(" ");
    spots.resize(first); rowW.assign(1, 0.f);
    for (auto& q : ws) {
      float ww = (float)ctx.measureText(q);
      if (xx > 0 && xx + ww > w) { xx = 0; rowW.push_back(0); }
      spots.push_back({q, xx, (float)(rowW.size() - 1), ww, lh});
      rowW.back() = xx + ww; xx += ww + sp;
    }
    if (rowW.size() * lh <= maxH || size < 16) break;
  }
  if (middle) y += std::max(0.f, (maxH - rowW.size() * lh) / 2);
  int hov = hovered();
  for (size_t i = first; i < spots.size(); i++) {
    auto& p = spots[i];
    size_t row = (size_t)p.y;
    p.x += x + (align == Align::Center ? (w - rowW[row]) / 2 : 0); p.y = y + row * lh;
    int id = FIRST + (int)i;
    if (id < LAST) region(id, p.x - 3, p.y, p.ww + 6, lh);
    bool on = hov == id || (isOpen && std::fabs(sel.x - p.x) < 1 && std::fabs(sel.y - p.y) < 1), mine = Vocab::own(p.w);
    if (on || mine) { ctx.fillStyle(on ? "rgba(226,160,52,0.45)" : "rgba(109,128,56,0.35)"); ctx.fillRect(p.x - 2, p.y + lh * (on ? 0.62f : 0.8f), p.ww + 4, lh * (on ? 0.26f : 0.1f)); }
    ctx.font(800, size, Family::Sans); ctx.textAlign(Align::Left); ctx.textBaseline(Baseline::Middle);
    ctx.fillStyle(INK); ctx.fillText(p.w, p.x, p.y + lh / 2);
  }
  return y + rowW.size() * lh;
}
bool click(int c) {
  if (c >= FIRST && c < FIRST + (int)spots.size()) {
    Spot& p = spots[c - FIRST];
    if (isOpen && std::fabs(sel.x - p.x) < 1 && std::fabs(sel.y - p.y) < 1) { isOpen = false; A::sfx("tap", 0.4f); return true; }
    sel = p; isOpen = !bare(p.w).empty(); A::sfx("tap", 0.4f); return true;
  }
  if (!isOpen) return false;
  if (c == PANEL) return true;
  if (c == HEAR) { std::string r = Content::recordingOf(sel.w); if (A::has("vok", r)) A::say("vok", r); return true; }
  if (c == ADD) { if (Vocab::own(sel.w)) { Vocab::remove(sel.w); A::sfx("back", 0.6f); } else { Vocab::add(sel.w); A::sfx("found", 0.5f); } return true; }
  if (c >= 0) isOpen = false;
  return false;
}
void popup(Canvas& ctx) {
  if (!isOpen) return;
  // the sentence may have changed meanwhile
  bool there = false; for (auto& p : spots) there |= p.w == sel.w && std::fabs(sel.x - p.x) < 1 && std::fabs(sel.y - p.y) < 1;
  if (!there) { isOpen = false; return; }
  auto* q = Content::gloss(sel.w);
  std::string word = lower(bare(sel.w)), de = q ? q->de : "?", base = q && !q->base.empty() ? tr("Grundform: ", "Basic form: ") + q->base : "";
  bool can = Vocab::canAdd(sel.w), mine = Vocab::own(sel.w), book = Vocab::inBook(sel.w);
  if (!can) word = bare(sel.w);
  ctx.font(800, 21, Family::Sans); float dw = (float)ctx.measureText(de);
  ctx.font(700, 17, Family::Sans); float bw = (float)ctx.measureText(base);
  float w = std::min(620.f, std::max({can ? 390.f : 230.f, dw + 40, bw + 40})), h = 74 + (base.empty() ? 0 : 24) + (can ? 60 : 0);
  float x = U::clamp(sel.x + sel.ww / 2 - w / 2, 12, W - w - 18), y = sel.y - h - 8;
  if (y < 6) y = sel.y + sel.h + 8;
  region(PANEL, x, y, w, h);
  paper(ctx, x, y, w, h, "rgba(226,160,52,0.35)", 6, 3);
  title(ctx, word, x + 20, y + 24, 23, RED, Align::Left);
  plain(ctx, de, x + 20, y + 54, 21, INK, Align::Left, 800, w - 40);
  float yy = y + 78;
  if (!base.empty()) { plain(ctx, base, x + 20, yy, 17, SOFT, Align::Left, 700, w - 40); yy += 24; }
  if (can) {
    bool rec = A::has("vok", Content::recordingOf(sel.w));
    button(ctx, HEAR, x + 18, yy - 8, 64, 48, "", QUIET, rec); speakerIcon(ctx, x + 50, yy + 16, 24, INK, A::speaker() == "vok");
    if (mine) button(ctx, ADD, x + 96, yy - 8, w - 118, 48, tr("WIEDER HERAUSNEHMEN", "TAKE OUT AGAIN"), QUIET, true, 18);
    else if (book) { plain(ctx, tr("Steht schon in Hildes Heft.", "Already in Hilde’s notebook."), x + 128, yy + 17, 18, "#4f6026", Align::Left, 800, w - 146); tick(ctx, x + 108, yy + 16, 20, LEAF); }
    else button(ctx, ADD, x + 96, yy - 8, w - 118, 48, tr("+ IN MEIN HEFT", "+ TO MY NOTEBOOK"), PRIMARY, true, 19);
  }
}
}  // namespace Lex
}  // namespace TB
