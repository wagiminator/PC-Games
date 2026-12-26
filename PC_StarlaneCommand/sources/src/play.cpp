// STARLANE COMMAND (native): the tactical map – drawing the sector, the command panel, and orders with mouse,
// keyboard and gamepad (js/play.js)
#include "audio.h"
#include "game.h"
#include "input.h"
#include "jssort.h"
#include "states.h"

namespace SL {
namespace I = Input;
static const double MAPW = 952, PX = 960, PW = 312;
static const int SPEEDS[3] = {1, 2, 4};
static bool inR(const Input::Mouse& m, const Btn& b) { return m.x >= b.x && m.x <= b.x + b.w && m.y >= b.y && m.y <= b.y + b.h; }

/* ================= drawing the sector ================= */
namespace View {
const std::map<Str, double> RAD = {{"ind", 22}, {"res", 18}, {"rep", 18}, {"out", 15}, {"ruin", 14}};
static double rad(const Str& t) { return RAD.at(t); }
struct Slot { G::Fleet* f; double a, x, y; };
// where stationary fleets sit around their system: an arc above the system, centred, with a second ring when it gets crowded
static std::vector<Slot> fleetSlots(G::Sim& s, int sysId) {
  const G::Sys& sys = s.sys[sysId];
  std::vector<G::Fleet*> list;
  for (auto& f : s.fleets) if (f.at == sysId) list.push_back(&f);
  AG::jsSort<G::Fleet*>(list, [](G::Fleet* const& a, G::Fleet* const& b) {
    double r = (a->o == 0 ? -1 : 0) - (b->o == 0 ? -1 : 0);
    if (r) return r;
    r = a->o - b->o;
    if (r) return r;
    auto ix = [](char t) { return t == 'B' ? 0 : t == 'S' ? 1 : 2; };
    return (double)(ix(a->t) - ix(b->t));
  });
  std::vector<Slot> out;
  const int per = 6, n = (int)list.size();
  for (int k = 0; k < n; k++) {
    int ring = k / per, idx = k % per, cnt = std::min(per, n - ring * per);
    double r = rad(sys.type) + 21 + ring * 30, step = 34 / r;
    double a = -U::PI / 2 + (idx - (cnt - 1) / 2.0) * step;
    out.push_back({list[k], a, sys.x + std::cos(a) * r, sys.y + std::sin(a) * r});
  }
  return out;
}
struct Pt { double x, y; };
static Pt lanePos(G::Sim& s, int from, int to, double d, double len) {
  const G::Sys &a = s.sys[from], &b = s.sys[to];
  double t = U::clamp(d / len, 0, 1);
  return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t};
}
static Pt stationPos(const G::Sys& sys, double t) {
  double a = t * 0.9 + sys.id, r = rad(sys.type) + 9;
  return {sys.x + std::cos(a) * r, sys.y + std::sin(a) * r};
}
static D::TextOpt w700() { D::TextOpt o; o.weight = 700; return o; }
static void drawSystem(Canvas& c, G::Sim& s, G::Sys& sys, double t, const Opt& opt) {
  double r = rad(sys.type);
  Str col = D::col(sys.owner);
  double x = sys.x, y = sys.y;
  // glow
  if (sys.owner >= 0) {
    Grad g = radial(x, y, r * 0.4, x, y, r * 2.4);
    g.stop(0, css(D::rgba(col, 0.22))).stop(1, css(D::rgba(col, 0)));
    c.fillStyle(g); c.beginPath(); c.arc(x, y, r * 2.4, 0, U::TAU); c.fill();
  }
  // combat ring
  if (sys.fight > 0) {
    double p = 0.5 + 0.5 * std::sin(t * 12);
    D::circle(c, x, y, r + 13 + p * 3, nullptr, D::rgba(C::warn, 0.5 + p * 0.4), 2.5);
  }
  // body
  if (sys.type == "ruin") {
    c.save(); c.lineDash({4, 5});
    D::circle(c, x, y, r, "rgba(20,14,10,0.9)", "#7a5b45", 2);
    c.restore();
  } else {
    D::circle(c, x, y, r, "rgba(6,14,26,0.95)", col, sys.owner >= 0 ? 3 : 2);
    if (sys.type == "ind") D::circle(c, x, y, r - 5, nullptr, D::rgba(col, 0.35), 1);
  }
  D::sysIcon(c, sys.type, x, y, r, sys.type == "ruin" ? Str("#7a5b45") : sys.owner >= 0 ? col : Str("#b8c4d2"));
  // garrison: a ring inside the border
  if (sys.cap > 0 && sys.type != "ruin") {
    double f = sys.troops / sys.cap;
    D::arc(c, x, y, r + 4, -U::PI / 2, -U::PI / 2 + U::TAU * f, D::rgba(sys.owner >= 0 ? col : "#c8d2de", 0.75), 2);
  }
  // production progress of shipyards and stock of mines
  if (sys.owner >= 0 && sys.type == "ind" && sys.mode != 'o') {
    double f = sys.buildT / R::BUILD_TIME;
    D::arc(c, x, y, r - 9, -U::PI / 2, -U::PI / 2 + U::TAU * f, "rgba(255,255,255,0.5)", 2);
  }
  if (sys.type == "res" && sys.stock > 0) for (int i = 0; i < sys.stock; i++) D::circle(c, x - 6 + i * 6, y + r + 9, 2, col, nullptr);
  // defences
  if (sys.shield.on) {
    c.save(); c.lineDash({10, 6}); c.lineDashOffset(t * 20);
    D::circle(c, x, y, r + 8, nullptr, D::rgba("#9fe8ff", 0.25 + 0.6 * (sys.shield.hp / R::SHIELD_HP)), 2);
    c.restore();
  }
  if (sys.station.on) {
    Pt p = stationPos(sys, t);
    Str sc = sys.owner >= 0 ? col : Str("#d0d8e2");
    D::circle(c, p.x, p.y, 4.5, "#081322", sc, 2);
    D::circle(c, p.x, p.y, 1.6, sc, nullptr);
  }
  // raze progress
  if (sys.strct < R::STRUCT) D::arc(c, x, y, r + 16, -U::PI / 2, -U::PI / 2 + U::TAU * (1 - sys.strct / R::STRUCT), "#ffb060", 3);
  // selection brackets
  if (opt.sel == sys.id || opt.target == sys.id) {
    double k = r + 22, q = 8;
    c.strokeStyle(opt.target == sys.id ? C::ok : "#ffffff"); c.lineWidth(2);
    const int SG[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
    for (auto& sg : SG) {
      double sx = sg[0], sy = sg[1];
      c.beginPath(); c.moveTo(x + sx * k, y + sy * (k - q)); c.lineTo(x + sx * k, y + sy * k); c.lineTo(x + sx * (k - q), y + sy * k); c.stroke();
    }
  }
  if (opt.hover == sys.id && opt.sel != sys.id) D::circle(c, x, y, r + 6, nullptr, "rgba(255,255,255,0.35)", 1.5);
  // label
  if (opt.labels) D::text(c, sys.name, x, y + r + (sys.type == "res" && sys.stock ? 22 : 15), 13, sys.owner >= 0 ? D::rgba(col, 0.85) : Str(C::dim), Align::Center);
}

void drawWorld(Canvas& c, G::Sim& s, const Opt& opt) {
  G::Sim* prev = G::s;
  G::s = &s;  // the colours of the parties come from this simulation
  double t = opt.time;
  // lanes
  c.lineCap(BL_STROKE_CAP_ROUND);
  for (auto& l : s.lanes) {
    const G::Sys &a = s.sys[l.a], &b = s.sys[l.b];
    bool same = a.owner >= 0 && a.owner == b.owner;
    c.beginPath(); c.moveTo(a.x, a.y); c.lineTo(b.x, b.y);
    c.lineWidth(same ? 2.5 : 1.6);
    c.strokeStyle(same ? D::rgba(D::col(a.owner), 0.35) : Str(C::lane));
    c.stroke();
  }
  // highlighted path (planned order)
  if (opt.path && opt.path->size() > 1) {
    const auto& p = *opt.path;
    c.save();
    c.lineDash({8, 6}); c.lineDashOffset(-t * 30);
    c.lineWidth(3); c.strokeStyle(D::rgba(D::OWNER[0], 0.9));
    c.beginPath(); c.moveTo(s.sys[p[0]].x, s.sys[p[0]].y);
    for (size_t i = 1; i < p.size(); i++) c.lineTo(s.sys[p[i]].x, s.sys[p[i]].y);
    c.stroke(); c.restore();
  }
  // routes of own moving fleets
  c.save(); c.lineDash({3, 7}); c.lineWidth(1.5);
  for (auto& f : s.fleets) {
    if (f.at != -1 || f.o != 0) continue;
    Pt p = lanePos(s, f.from, f.to, f.d, f.len);
    c.strokeStyle(D::rgba(D::OWNER[0], 0.45));
    c.beginPath(); c.moveTo(p.x, p.y); c.lineTo(s.sys[f.to].x, s.sys[f.to].y);
    for (int n : f.path) c.lineTo(s.sys[n].x, s.sys[n].y);
    c.stroke();
  }
  c.restore();
  // convoys
  for (auto& cv : s.convoys) {
    Pt p = lanePos(s, cv.from, cv.to, cv.d, cv.len);
    c.save(); c.translate(p.x, p.y); c.rotate(U::PI / 4);
    c.fillStyle(D::col(cv.o)); c.fillRect(-3.5, -3.5, 7, 7);
    c.restore();
  }
  // systems
  for (auto& sys : s.sys) drawSystem(c, s, sys, t, opt);
  // stationary fleets
  for (auto& sys : s.sys) {
    for (auto& sl : fleetSlots(s, sys.id)) {
      G::Fleet& f = *sl.f;
      Str col = D::col(f.o);
      D::FleetOpt fo;
      fo.sel = opt.selTypes && opt.sel == sys.id && f.o == 0 && opt.selTypes[f.t == 'B' ? 0 : f.t == 'S' ? 1 : 2];
      D::fleet(c, sl.x, sl.y, 9, -U::PI / 2, f.t, col, fo);
      bool dmg = f.hp < f.n * UNIT_HP - 0.5;
      D::text(c, std::to_string(f.n), sl.x + std::cos(sl.a) * 17, sl.y + std::sin(sl.a) * 17, 14, dmg ? Str("#ffb4b4") : col, Align::Center, w700());
    }
  }
  // fleets in flight
  for (auto& f : s.fleets) {
    if (f.at != -1) continue;
    Pt p = lanePos(s, f.from, f.to, f.d, f.len);
    Str col = D::col(f.o);
    double k = ((f.t == 'B' ? 0 : f.t == 'S' ? 1 : 2) - 1) * 10;
    double x = p.x - std::sin(f.ang) * k, y = p.y + std::cos(f.ang) * k;
    D::fleet(c, x, y, 9, f.ang, f.t, col);
    D::text(c, std::to_string(f.n), x + 10, y - 10, 14, col, Align::Left, w700());
  }
  // combat: laser lines between the parties
  for (auto& sys : s.sys) {
    if (sys.fight <= 0) continue;
    std::vector<Slot> sl = fleetSlots(s, sys.id);
    if (U::random() < 0.6) {
      for (int k = 0; k < 2; k++) {
        size_t ia = (size_t)std::floor(U::random() * sl.size());
        if (ia >= sl.size()) break;
        const Slot& a = sl[ia];
        std::vector<const Slot*> foes;
        for (auto& b : sl) if (b.f->o != a.f->o) foes.push_back(&b);
        double tx, ty;
        if (!foes.empty()) { const Slot* b = foes[(size_t)std::floor(U::random() * foes.size())]; tx = b->x; ty = b->y; }
        else { tx = sys.x + U::rand(-8, 8); ty = sys.y + U::rand(-8, 8); }
        c.globalAlpha(0.85);
        D::line(c, a.x, a.y, tx, ty, D::col(a.f->o), 1.5);
        c.globalAlpha(1);
        D::circle(c, tx, ty, 2.5, "#fff", nullptr);
      }
      if (sys.station.on && !sl.empty()) {
        Pt st = stationPos(sys, t);
        std::vector<const Slot*> foes;
        for (auto& q : sl) if (q.f->o != sys.owner) foes.push_back(&q);
        size_t ib = (size_t)std::floor(U::random() * foes.size());
        if (ib < foes.size()) D::line(c, st.x, st.y, foes[ib]->x, foes[ib]->y, D::col(sys.owner), 1.5);
      }
    }
  }
  // effects
  for (auto& fx : s.fx) {
    double k = fx.t / fx.life;
    if (fx.kind == "boom") {
      D::circle(c, fx.x, fx.y, 4 + k * 14, D::rgba("#ffffff", 0.0), D::rgba(fx.col, 1 - k), 2);
      D::circle(c, fx.x, fx.y, 3 * (1 - k), "#fff", nullptr);
    } else if (fx.kind == "bigboom") {
      D::circle(c, fx.x, fx.y, 10 + k * 50, nullptr, D::rgba(fx.col, 1 - k), 3);
      D::circle(c, fx.x, fx.y, 6 + k * 26, D::rgba("#ffe0a0", (1 - k) * 0.5), nullptr);
    } else if (fx.kind == "ring") {
      D::circle(c, fx.x, fx.y, 24 + k * 60, nullptr, D::rgba(fx.col, 1 - k), 3);
    }
  }
  c.lineCap(BL_STROKE_CAP_BUTT);
  G::s = prev;
}

static const G::Sys* sysAt(G::Sim& s, double x, double y) {
  const G::Sys* best = nullptr;
  double bd = INFINITY;
  for (auto& sys : s.sys) {
    double d = U::hypot(sys.x - x, sys.y - y);
    if (d < rad(sys.type) + 26 && d < bd) { bd = d; best = &sys; }
  }
  return best;
}
}  // namespace View

/* ================= the play state ================= */
struct Toast { Str text, col; double t = 0, life; };
struct Play : State {
  bool paused = false, wasPaused = false, targeting = false, half = false, menu = false;
  int speed = 0, sel = -1, hover = -1;
  bool selTypes[3] = {true, true, true};
  struct Drag { int from; double x, y; bool moved; };
  std::optional<Drag> drag;
  std::vector<Toast> toasts;
  std::vector<Btn> btns, menuBtns;
  double t = 0, endT = 0, objY = 0, sysY = 0, fleetY = 0;
  std::map<int, double> alerts;
  std::shared_ptr<MapDef> def;
  MissionPtr mission;
  bool skirmish = false;
  std::unique_ptr<G::Sim> sim;

  void enter(const Arg& arg) override {
    if (!arg.def) { G::s = sim.get(); return; }  // back from the options or the help
    def = arg.def; mission = arg.mission; skirmish = arg.skirmish;
    sim = G::start(arg.def);
    AI::init(*sim);
    G::on = [this](const Str& type, const G::Ev& d) { onEvent(type, d); };
    paused = false; speed = 0; sel = -1; hover = -1; targeting = false; drag.reset();
    toasts.clear(); menu = false; endT = 0; alerts.clear(); t = 0; half = false;
    for (bool& b : selTypes) b = true;
    A::playSong(arg.def->song.empty() ? "ops1" : arg.def->song);
    // select the home system
    const G::Sys* home = nullptr;
    for (auto& x : sim->sys) if (x.owner == 0 && x.type == "ind") { home = &x; break; }
    if (!home) for (auto& x : sim->sys) if (x.owner == 0) { home = &x; break; }
    if (home) sel = home->id;
    if (!arg.def->hint.empty()) toast(arg.def->hint, C::accent, 9);
    A::SayOpt so; so.gap = 0;
    A::say("Operation " + arg.def->name + ". Commence.", so);
  }
  void pause() {
    // a drag that is still going on ends here: it must not send fleets when the player clicks "Resume"
    drag.reset(); hover = -1;
    // (also when the game is already paused with the pause key: Esc then goes back to that pause, "Resume" plays on)
    if (!menu) { menu = true; wasPaused = paused; paused = true; buildMenu(); }
  }
  void toast(const Str& text, const Str& col = C::text, double life = 4) {
    toasts.push_back({text, col, 0, life});
    if (toasts.size() > 5) toasts.erase(toasts.begin());
  }
  bool near(int id) {
    if (sim->sys[id].owner == 0) return true;
    for (auto& f : sim->fleets) if (f.at == id && f.o == 0) return true;
    return false;
  }
  void underAttack(int sysId) {
    auto it = alerts.find(sysId);
    if (it != alerts.end() && t - it->second < 20) return;
    alerts[sysId] = t;
    A::sfx("alert");
    toast(sim->sys[sysId].name + " under attack", C::warn);
    A::SayOpt so; so.gap = 6; so.interrupt = false;
    A::say("Under attack", so);
  }
  void onEvent(const Str& type, const G::Ev& d) {
    G::Sim& s = *sim;
    const int me = 0;
    auto nm = [&](int id) { return s.sys[id].name; };
    auto say = [](const Str& text, double gap, bool interrupt = true) { A::SayOpt so; so.gap = gap; so.interrupt = interrupt; A::say(text, so); };
    if (type == "launch") { if (d.owner == me) A::sfx("launch"); }
    else if (type == "arrive") {
      if (d.owner == me) A::sfx("arrive");
      else if (s.sys[d.sys].owner == me) {
        bool hostile = false;
        for (auto& f : s.fleets) if (f.at == d.sys && f.o != me) hostile = true;
        if (hostile) underAttack(d.sys);
      }
    } else if (type == "captured") {
      if (d.owner == me) { A::sfx("capture"); toast(nm(d.sys) + " captured", D::OWNER[0]); say("System captured", 3, false); }
      else if (d.from == me) { A::sfx("lost"); toast(nm(d.sys) + " lost to " + D::ownerName(d.owner), C::warn); say("System lost", 2); }
    } else if (type == "unitLost") { if (near(d.sys)) A::sfx(d.owner == me ? "hit" : "boom"); }
    else if (type == "stationDown") { A::sfx("bigboom"); if (d.owner == me) toast("Battle station at " + nm(d.sys) + " destroyed", C::warn); }
    else if (type == "shieldDown") A::sfx("zap");
    else if (type == "razed") {
      A::sfx("raze"); toast(nm(d.sys) + " razed", "#ffb060", 5);
      if (d.by == me) say("Target destroyed", 2); else if (d.owner == me) say("We lost a world", 2);
    } else if (type == "delivered") { if (d.owner == me) A::sfx("convoy"); }
    else if (type == "stolen") {
      if (d.by == me) { A::sfx("capture"); toast("Enemy convoy seized at " + nm(d.sys), C::ok); }
      else if (d.owner == me) { A::sfx("stolen"); toast("Convoy seized at " + nm(d.sys), C::warn); }
    } else if (type == "convoyLost") { if (d.owner == me) toast("Convoy lost at " + nm(d.sys), C::warn); }
    else if (type == "built") { if (d.owner == me) A::sfx("build"); }
    else if (type == "shield") { if (d.owner == me) A::sfx("shield"); }
    else if (type == "station") { if (d.owner == me) A::sfx("station"); }
    else if (type == "eliminated") { if (d.owner != me) { toast(D::ownerName(d.owner) + " eliminated", D::col(d.owner), 6); say(D::ownerName(d.owner) + " eliminated", 0); } }
    else if (type == "win") say("Operation complete", 0);
    else if (type == "lose") say("Operation failed", 0);
  }

  /* ---------- panel layout ---------- */
  static Btn mk(const Str& id, double x, double y, double w, double h, std::function<void()> act) {
    Btn b; b.id = id; b.x = (float)x; b.y = (float)y; b.w = (float)w; b.h = (float)h; b.act = std::move(act); return b;
  }
  void layout() {
    G::Sim& s = *sim;
    const int me = 0;
    std::vector<Btn> B;
    double y = 92;
    // speed controls
    {
      Btn b = mk("pause", 0, 0, 0, 0, [this] { togglePause(); }); b.icon = D::icons::pause; b.on = paused;
      std::vector<Btn> sp = {b};
      const char* L[3] = {"1×", "2×", "4×"};
      for (int i = 0; i < 3; i++) { Btn q = mk("s" + std::to_string(i), 0, 0, 0, 0, [this, i] { setSpeed(i); }); q.label = L[i]; q.on = !paused && speed == i; sp.push_back(q); }
      for (size_t i = 0; i < sp.size(); i++) { sp[i].x = (float)(PX + 14 + i * 72); sp[i].y = (float)y; sp[i].w = 64; sp[i].h = 40; sp[i].size = 20; B.push_back(sp[i]); }
    }
    y += 56;
    objY = y;
    y += 78;
    sysY = y;
    if (sel >= 0) {
      G::Sys& sys = s.sys[sel];
      double yy = y + 128;
      bool mine = sys.owner == me;
      int sid = sys.id;
      if (mine && sys.type == "ind") {
        const char M[4] = {'B', 'S', 'I', 'o'};
        for (int i = 0; i < 4; i++) {
          char m = M[i];
          Btn b = mk(Str("mode") + m, PX + 14 + i * 72, yy, 64, 44, [sid, m] { G::setMode(0, sid, m); A::sfx("tap"); });
          b.icon = m == 'o' ? D::icons::off : D::icons::fleetOf(m);
          b.label = m == 'o' ? "" : std::to_string((int)R::cost(Str(1, m)));
          b.size = 20; b.on = sys.mode == m;
          B.push_back(b);
        }
        yy += 56;
      }
      if (mine && sys.type != "ruin") {
        Btn b = mk("shield", PX + 14, yy, 136, 40, [sid] { G::buy(0, sid, "shield"); });
        b.icon = D::icons::shield; b.label = sys.shield.on ? "Shield" : "Shield " + std::to_string((int)R::cost("shield")); b.size = 18;
        b.disabled = !G::canBuy(me, sid, "shield"); b.on = sys.shield.on;
        B.push_back(b);
        Btn st = mk("station", PX + 158, yy, 140, 40, [sid] { G::buy(0, sid, "station"); });
        st.icon = D::icons::station; st.label = sys.station.on ? "Station" : "Station " + std::to_string((int)R::cost("station")); st.size = 18;
        st.disabled = !G::canBuy(me, sid, "station"); st.on = sys.station.on;
        B.push_back(st);
        yy += 52;
      }
      Units my = G::unitsAt(sid, me);
      bool razeGoal = false;  // a captured target of the raze operation
      if (mine && s.goal.type == "raze") for (auto& k : s.goal.sys) if (k == sys.k) razeGoal = true;
      if ((!mine || razeGoal) && sys.type != "ruin" && my.S > 0) {
        bool on = sys.raze[me];
        Str name = sys.name;
        Btn b = mk("raze", PX + 14, yy, 284, 40, [this, sid, on, name] {
          G::setRaze(0, sid, !on); A::sfx(on ? "tap" : "alert");
          if (!on) toast("Siege fleets will destroy " + name, "#ffb060");
        });
        b.icon = D::icons::raze; b.label = on ? "Razing – stop" : "Raze this system"; b.size = 18; b.on = on; b.color = "#ffb060";
        B.push_back(b);
        yy += 52;
      }
      fleetY = yy;
      if (my.B + my.S + my.I > 0) {
        yy += 26;
        int i = 0;
        const char T[3] = {'B', 'S', 'I'};
        for (int k = 0; k < 3; k++) {
          char tt = T[k];
          if (!my.get(tt)) continue;
          Btn b = mk(Str("type") + tt, PX + 14 + i * 96, yy, 88, 46, [this, k] { selTypes[k] = !selTypes[k]; A::sfx("tap"); });
          b.icon = D::icons::fleetOf(tt); b.label = std::to_string((int)my.get(tt)); b.size = 22; b.on = selTypes[k];
          B.push_back(b);
          i++;
        }
        yy += 56;
        Btn sd = mk("send", PX + 14, yy, 186, 44, [this] { targeting = !targeting; A::sfx("tap"); });
        sd.icon = D::icons::send; sd.label = targeting ? "Pick target" : "Send"; sd.size = 20; sd.on = targeting; sd.disabled = !anySel();
        B.push_back(sd);
        Btn hf = mk("half", PX + 208, yy, 90, 44, [this] { half = !half; A::sfx("tap"); });
        hf.icon = D::icons::half; hf.label = half ? "½" : "All"; hf.size = 20; hf.on = half;
        B.push_back(hf);
        yy += 56;
      }
    }
    Btn mn = mk("menu", PX + 14, H - 58, 140, 42, [this] { pause(); }); mn.label = "Menu"; mn.size = 20; B.push_back(mn);
    Btn hp = mk("help", PX + 162, H - 58, 136, 42, [this] { pause(); Arg a; a.back = "play"; Main::setState("help", a); }); hp.label = "Help"; hp.size = 20; B.push_back(hp);
    btns = B;
  }
  bool anySel() {
    if (sel < 0) return false;
    Units my = G::unitsAt(sel, 0);
    return (selTypes[0] && my.B > 0) || (selTypes[1] && my.S > 0) || (selTypes[2] && my.I > 0);
  }
  void togglePause() { paused = !paused; A::sfx(paused ? "pause" : "resume"); }
  void setSpeed(int i) { speed = i; if (paused) paused = false; A::sfx("tap"); }
  void select(int id) {
    if (sel != id) { for (bool& b : selTypes) b = true; half = false; }
    sel = id; targeting = false;
    if (id >= 0) A::sfx("select");
  }
  bool send(int to) {
    if (sel < 0 || to == sel) return false;
    int n = G::order(0, sel, to, selTypes, half ? 0.5 : 1);
    targeting = false;
    if (n) { A::sfx("order"); A::SayOpt so; so.gap = 4; so.interrupt = false; A::say(n == 1 ? "Ship away" : "Fleet underway", so); return true; }
    A::sfx("deny");
    return false;
  }

  /* ---------- pause menu ---------- */
  void buildMenu() {
    double x = W / 2 - 160;
    auto b = [&](double y, const Str& label, std::function<void()> act, const char* color = nullptr) { Btn q = mk("", x, y, 320, 56, std::move(act)); q.label = label; q.color = color; return q; };
    menuBtns = {
      b(222, "Resume", [this] { menu = false; paused = false; }),
      b(288, "Restart operation", [this] { Arg a; a.def = freshDef(skirmish ? nullptr : mission); a.mission = mission; a.skirmish = skirmish; Main::setState("play", a); }),
      b(354, "Options", [] { Arg a; a.back = "play"; Main::setState("options", a); }),
      b(420, "Abandon", [this] { Main::setState(skirmish ? "skirmish" : "missions"); }, C::warn),
    };
  }

  /* ---------- input ---------- */
  bool frozen = false;  // test runs: a still picture to compare with the browser version
  void input(double) override {
    if (frozen) return;
    auto& m = I::mouse;
    G::s = sim.get();
    G::Sim& s = *sim;
    if (menu) {
      if (I::hit("menu") || I::hit("back")) { menu = false; paused = wasPaused; A::sfx("menuBack"); return; }
      UI::runButtons(menuBtns);
      return;
    }
    if (s.over) {
      if (endT > 1.2 && (m.clicked || I::hit("click"))) { Arg a; a.mission = mission; a.skirmish = skirmish; a.def = def; Main::setState("results", a); }
      return;
    }
    layout();
    if (I::hit("menu")) { if (targeting) { targeting = false; A::sfx("menuBack"); } else pause(); return; }
    if (I::hit("back") && targeting) { targeting = false; A::sfx("menuBack"); }
    if (I::hit("pause")) togglePause();
    if (I::hit("faster")) setSpeed(std::min(2, speed + 1));
    if (I::hit("slower")) setSpeed(std::max(0, speed - 1));
    if (I::hit("half")) { half = !half; A::sfx("tap"); }
    if (I::hit("send") && anySel()) { targeting = !targeting; A::sfx("tap"); }
    if (I::hit("next")) {
      // jump to the next own system with fleets (or any own system)
      std::vector<const G::Sys*> own, withF;
      for (auto& x : s.sys) {
        bool f = false;
        for (auto& fl : s.fleets) if (fl.at == x.id && fl.o == 0) { f = true; break; }
        if (x.owner == 0 || f) own.push_back(&x);
        if (f) withF.push_back(&x);
      }
      auto& list = withF.empty() ? own : withF;
      if (!list.empty()) {
        int i = -1;
        for (size_t k = 0; k < list.size(); k++) if (list[k]->id == sel) { i = (int)k; break; }
        const G::Sys* nx = list[(i + 1) % list.size()];
        select(nx->id);
        if (I::lastDevice != "mouse") { m.x = (float)nx->x; m.y = (float)nx->y; }
      }
    }
    // gamepad / keyboard: arrow keys hop between systems near the cursor direction, and to the panel on the right
    bool hopped = false;
    if (I::lastDevice != "mouse") {
      const char* names[4] = {"up", "down", "left", "right"};
      const int DIR[4][2] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};
      for (int d = 0; d < 4; d++) {
        if (!I::hit(names[d]) || m.x > MAPW) continue;
        double dx = DIR[d][0], dy = DIR[d][1];
        const G::Sys* best = nullptr;
        double bs = INFINITY;
        for (auto& x : s.sys) {
          double vx = x.x - m.x, vy = x.y - m.y, along = vx * dx + vy * dy;
          if (along <= 8) continue;
          double sc = along + std::fabs(vx * dy + vy * dx) * 2;
          if (sc < bs) { bs = sc; best = &x; }
        }
        if (best) { m.x = (float)best->x; m.y = (float)best->y; A::sfx("menuMove"); hopped = true; }
        else if (d == 3 && !btns.empty()) {
          const Btn* nb = nullptr;
          for (auto& b : btns) if (!b.disabled && (!nb || std::fabs(b.y + b.h / 2 - m.y) < std::fabs(nb->y + nb->h / 2 - m.y))) nb = &b;
          if (nb) { m.x = nb->x + nb->w / 2; m.y = nb->y + nb->h / 2; A::sfx("menuMove"); hopped = true; }
        }
      }
    }
    // panel buttons
    if (m.x >= PX - 8) {
      drag.reset(); hover = -1;
      if (hopped) return;
      const float ox = m.x, oy = m.y;
      const bool left = I::lastDevice != "mouse" && I::hit("left");
      UI::runButtons(btns);
      if (left && m.x == ox && m.y == oy) {
        // left of the panel: back to the selected system
        const G::Sys* to = sel >= 0 ? &s.sys[sel] : nullptr;
        if (!to) for (auto& x : s.sys) if (!to || x.x > to->x) to = &x;
        if (to) { m.x = (float)to->x; m.y = (float)to->y; A::sfx("menuMove"); }
      }
      return;
    }
    const G::Sys* over = View::sysAt(s, m.x, m.y);
    hover = over ? over->id : -1;
    // right click: send the selection
    if (m.rclicked && over && sel >= 0) { send(over->id); return; }
    if (m.clicked) {
      if (targeting) {
        if (over && over->id != sel) send(over->id);
        else targeting = false;
        return;
      }
      if (over) {
        if (over->id != sel) select(over->id);
        // start a drag when this system has own fleets
        Units u = G::unitsAt(over->id, 0);
        if (u.B + u.S + u.I > 0) drag = Drag{over->id, m.x, m.y, false};
      } else select(-1);
    }
    if (drag) {
      if (U::hypot(m.x - drag->x, m.y - drag->y) > 14) drag->moved = true;
      if (m.released || !m.down) {
        if (drag->moved && over && over->id != drag->from) send(over->id);
        drag.reset();
      }
    }
  }

  void update(double dt) override {
    if (frozen) return;
    G::s = sim.get();
    t += dt;
    for (auto& tt : toasts) tt.t += dt;
    toasts.erase(std::remove_if(toasts.begin(), toasts.end(), [](const Toast& x) { return x.t >= x.life; }), toasts.end());
    if (sim->over) { endT += dt; G::update(dt); return; }
    if (paused) return;
    for (auto& x : sim->sys) if (x.fight > 0 && U::random() < 0.12 && near(x.id)) A::sfx(U::random() < 0.7 ? "laser" : "zap");
    int n = SPEEDS[speed];
    for (int i = 0; i < n; i++) { AI::update(dt); G::update(dt); if (sim->over) break; }
    if (sim->over) { if (sim->over->win) A::jingle("win"); else A::jingle("fail"); }
  }

  /* ---------- drawing ---------- */
  void draw(Canvas& c) override {
    G::s = sim.get();
    G::Sim& s = *sim;
    auto& m = I::mouse;
    if (!menu) layout();
    D::background(c, t);
    std::vector<int> path;
    bool hasPath = false;
    int target = -1;
    int ov = hover;
    if ((drag && drag->moved) || targeting) {
      int from = drag ? drag->from : sel;
      if (ov >= 0 && ov != from && from >= 0) {
        G::Path p = G::path(from, ov);
        if (p.ok) { path = p.p; path.insert(path.begin(), from); target = ov; hasPath = true; }
      }
    }
    c.save(); c.clipRect(0, 0, MAPW, H);
    View::Opt o; o.time = t; o.sel = sel; o.selTypes = selTypes; o.hover = ov; o.path = hasPath ? &path : nullptr; o.target = target;
    View::drawWorld(c, s, o);
    if (drag && drag->moved && !hasPath) {
      const G::Sys& a = s.sys[drag->from];
      c.save(); c.lineDash({6, 6}); D::line(c, a.x, a.y, m.x, m.y, D::rgba(D::OWNER[0], 0.6), 2); c.restore();
    }
    drawTop(c);
    c.restore();
    drawPanel(c);
    D::TextOpt w7; w7.weight = 700;
    if (targeting) D::text(c, "Choose a destination – Esc cancels", MAPW / 2, H - 30, 20, C::ok, Align::Center, w7);
    if (menu) drawMenu(c);
    else if (s.over) drawOver(c);
    UI::pointer(c);
  }
  void drawTop(Canvas& c) {
    G::Sim& s = *sim;
    D::TextOpt lg; lg.weight = 700; lg.logo = true; lg.spacing = 2;
    Str nm = def->name;
    for (auto& ch : nm) ch = (char)std::toupper((unsigned char)ch);
    D::text(c, nm, 18, 24, 20, C::text, Align::Left, lg);
    D::TextOpt w7; w7.weight = 700;
    Str st = fmtT(s.t) + (paused ? "   PAUSED" : speed ? "   " + std::to_string(SPEEDS[speed]) + "×" : "");
    D::text(c, st, 18, 50, 18, paused ? C::gold : C::dim, Align::Left, w7);
    // toasts
    double y = H - 70;
    for (int i = (int)toasts.size() - 1; i >= 0; i--) {
      const Toast& tt = toasts[i];
      double a = std::min({1.0, tt.t * 4, (tt.life - tt.t) * 1.5});
      c.globalAlpha(U::clamp(a, 0, 1));
      double w = D::measure(c, tt.text, 19, 700) + 30;
      D::chamfer(c, 18, y - 17, w, 34, 8, "rgba(6,12,22,0.85)", D::rgba(tt.col, 0.6));
      D::text(c, tt.text, 33, y + 1, 19, tt.col, Align::Left, w7);
      c.globalAlpha(1);
      y -= 42;
    }
  }
  void drawPanel(Canvas& c) {
    G::Sim& s = *sim;
    const int me = 0;
    const G::Player& pl = s.players[me];
    D::panel(c, PX, 8, PW, H - 16);
    D::TextOpt t7; t7.weight = 700; t7.spacing = 2;
    D::TextOpt w7; w7.weight = 700;
    D::text(c, "SUPPLY", PX + 16, 36, 15, C::dim, Align::Left, t7);
    D::text(c, std::to_string((int)std::floor(pl.bank)), PX + 16, 68, 40, C::gold, Align::Left, w7);
    // rival overview
    double rx = PX + PW - 16;
    for (int i = (int)s.players.size() - 1; i >= 0; i--) {
      const G::Player& p = s.players[i];
      int n = 0;
      for (auto& x : s.sys) if (x.owner == i) n++;
      Str col = D::col(i);
      D::text(c, std::to_string(n), rx, 52, 20, p.alive ? col : Str(C::faint), Align::Right, w7);
      D::FleetOpt fo; fo.lw = 1.5;
      D::fleet(c, rx - 30, 52, 7, -U::PI / 2, 'B', p.alive ? col : Str(C::faint), fo);
      rx -= 58;
    }
    // objective
    G::Progress pr = G::progress();
    D::text(c, "OBJECTIVE", PX + 16, objY + 10, 14, C::accent, Align::Left, t7);
    D::text(c, pr.text, PX + 16, objY + 36, 18, C::text, Align::Left, w7);
    D::bar(c, PX + 16, objY + 52, PW - 32, 5, pr.frac, C::accent);
    D::line(c, PX + 12, sysY - 6, PX + PW - 12, sysY - 6, "rgba(89,210,255,0.25)", 1);
    // selected system
    if (sel >= 0) {
      const G::Sys& sys = s.sys[sel];
      Str col = D::col(sys.owner);
      double y = sysY + 16;
      D::text(c, sys.name, PX + 16, y, 24, col, Align::Left, w7);
      y += 26;
      D::text(c, Str(SYS_NAME(sys.type)) + " · " + D::ownerName(sys.owner), PX + 16, y, 16, C::dim);
      y += 26;
      if (sys.type != "ruin") {
        D::text(c, "Garrison", PX + 16, y, 16, C::text);
        char b[48];
        std::snprintf(b, sizeof b, "%d / %g", (int)std::ceil(sys.troops), sys.cap);
        D::text(c, b, PX + PW - 16, y, 16, C::text, Align::Right, w7);
        D::bar(c, PX + 100, y - 3, 120, 6, sys.troops / std::max(1.0, sys.cap), col);
        y += 22;
        Strs defs;
        if (sys.shield.on) defs.push_back("Shield " + std::to_string((int)std::ceil(sys.shield.hp)));
        if (sys.station.on) defs.push_back("Station " + std::to_string((int)std::ceil(sys.station.hp)));
        Str line;
        if (!defs.empty()) { for (size_t i = 0; i < defs.size(); i++) line += (i ? "  ·  " : "") + defs[i]; }
        else if (sys.type == "ind" && sys.owner >= 0) {
          Str tn = sys.mode == 'o' ? "" : TYPE_NAME(sys.mode);
          for (auto& ch : tn) ch = (char)std::tolower((unsigned char)ch);
          line = sys.mode == 'o' ? "Builds nothing" : "Builds " + tn + " ships";
        } else if (sys.type == "res") line = "Ships supply to your shipyards";
        else if (sys.type == "rep") line = "Repairs your ships in orbit";
        else line = "No defences";
        D::text(c, line, PX + 16, y, 15, C::dim);
        y += 20;
        // the ships of all rivals together, so that the line stays inside the panel
        Str txt;
        for (char ty : {'B', 'S', 'I'}) {
          int n = 0;
          for (auto& f : s.fleets) if (f.at == sys.id && f.o != me && f.t == ty) n += f.n;
          if (!n) continue;
          Str tn = TYPE_NAME(ty);
          for (auto& ch : tn) ch = (char)std::tolower((unsigned char)ch);
          txt += (txt.empty() ? "" : ", ") + std::to_string(n) + " " + tn;
        }
        if (!txt.empty()) D::text(c, "Hostile: " + txt, PX + 16, y, 15, C::warn);
      } else D::text(c, "Nothing remains here.", PX + 16, y, 16, C::dim);
      bool anyType = false;
      for (auto& b : btns) if (b.id.rfind("type", 0) == 0) anyType = true;
      if (anyType) { D::TextOpt t2; t2.weight = 700; t2.spacing = 2; D::text(c, "YOUR FLEETS HERE", PX + 16, fleetY + 12, 13, C::accent, Align::Left, t2); }
    } else {
      D::para(c, "Select a system to see it. Drag from a system with your fleets to another system to send them.", PX + 16, sysY + 8, 17, PW - 32, C::dim);
    }
    for (auto& b : btns) { D::BtnOpt o; o.disabled = b.disabled; o.on = b.on; o.color = b.color; o.size = b.size; D::button(c, b, inR(I::mouse, b), o); }
  }
  void drawMenu(Canvas& c) {
    c.fillStyle("rgba(2,6,12,0.72)"); c.fillRect(0, 0, W, H);
    D::PanelOpt po; po.title = "OPERATION PAUSED";
    D::panel(c, W / 2 - 200, 160, 400, 344, po);
    UI::drawButtons(c, menuBtns);
  }
  void drawOver(Canvas& c) {
    G::Sim& s = *sim;
    bool win = s.over->win;
    double a = std::min(1.0, endT * 1.5);
    c.globalAlpha(a);
    c.fillStyle("rgba(2,6,12,0.55)"); c.fillRect(0, 0, MAPW, H);
    D::TextOpt t; t.weight = 700; t.logo = true; t.glow = win ? C::ok : C::warn; t.blur = 18;
    D::text(c, win ? "OPERATION COMPLETE" : "OPERATION FAILED", MAPW / 2, H / 2 - 20, 46, win ? C::ok : C::warn, Align::Center, t);
    D::text(c, s.over->why, MAPW / 2, H / 2 + 30, 22, C::text, Align::Center);
    if (endT > 1.2) D::text(c, "Click to continue", MAPW / 2, H / 2 + 80, 20, C::dim, Align::Center);
    c.globalAlpha(1);
  }
};
static Play* playState = nullptr;
State* makePlay() { return playState = new Play(); }
void UI::pausePlay() { if (Main::state == "play" && playState && playState->sim && !playState->sim->over) playState->pause(); }
bool playPaused() { return playState && playState->paused; }
G::Sim* playSim() { return playState ? playState->sim.get() : nullptr; }
namespace Test {
void startMission(int idx) { Arg a; a.def = buildMission(*MISSIONS[idx]); a.mission = MISSIONS[idx]; Main::setState("play", a); }
void startSkirmish(const SkirmishOpt& o) { Arg a; a.def = skirmish(o); a.skirmish = true; Main::setState("play", a); }
// the computer commands Blue too (for test runs against the browser version)
void autoBlue() { G::Player& p = playState->sim->players[0]; p.ai = true; p.level = "normal"; AI::init(*playState->sim); }
void setSpeed(int i) { playState->speed = i; }
// as Main.simulate(seconds) in the browser: steps of 1/60 s without drawing
void simulate(double seconds) {
  int n = (int)std::round(seconds / (1.0 / 60));
  for (int i = 0; i < n; i++) playState->update(1.0 / 60);
}
void select(const Str& key) { for (auto& x : playState->sim->sys) if (x.k == key) playState->select(x.id); }
void openMenu() { playState->pause(); }
void freeze() { playState->frozen = true; }
// the state of the simulation as text, in the same format as tools/simdump.js writes it for the browser version
void dump(const Str& file) {
  G::Sim& s = *playState->sim;
  FILE* f = std::fopen(file.c_str(), "w");
  if (!f) return;
  auto num = [](double v) { char b[40]; std::snprintf(b, sizeof b, "%.17g", v); return Str(b); };
  std::fprintf(f, "t %s over %s\n", num(s.t).c_str(), s.over ? (s.over->win ? "win" : "lose") : "-");
  for (auto& p : s.players) std::fprintf(f, "player %d bank %s alive %d\n", p.id, num(p.bank).c_str(), (int)p.alive);
  for (auto& x : s.sys)
    std::fprintf(f, "sys %s %s owner %d troops %s struct %s shield %s station %s mode %c stock %s buildT %s resT %s\n", x.k.c_str(), x.type.c_str(), x.owner,
                 num(x.troops).c_str(), num(x.strct).c_str(), x.shield.on ? num(x.shield.hp).c_str() : "-", x.station.on ? num(x.station.hp).c_str() : "-",
                 x.mode == 'o' ? 'o' : x.mode, num(x.stock).c_str(), num(x.buildT).c_str(), num(x.resT).c_str());
  for (auto& fl : s.fleets)
    std::fprintf(f, "fleet %d o %d %c n %d hp %s at %d to %d d %s dest %d\n", fl.id, fl.o, fl.t, fl.n, num(fl.hp).c_str(), fl.at, fl.to, num(fl.d).c_str(), fl.at == -1 ? fl.dest : -1);
  for (auto& c : s.convoys) std::fprintf(f, "convoy o %d from %d to %d d %s\n", c.o, c.from, c.to, num(c.d).c_str());
  std::fprintf(f, "stats %s %s %s %s %s %s\n", num(s.stats.built).c_str(), num(s.stats.lost).c_str(), num(s.stats.killed).c_str(), num(s.stats.captured).c_str(), num(s.stats.delivered).c_str(), num(s.stats.razed).c_str());
  std::fclose(f);
}
Str info() {
  G::Sim* s = playSim();
  if (!s || Main::state != "play") return "";
  char b[200];
  int fl = 0;
  for (auto& f : s->fleets) fl += f.n;
  std::snprintf(b, sizeof b, "t %.1f s, %d fleets / %d ships, bank %.1f%s", s->t, (int)s->fleets.size(), fl, s->players[0].bank, s->over ? (s->over->win ? ", won" : ", lost") : "");
  return b;
}
}  // namespace Test
}  // namespace SL
