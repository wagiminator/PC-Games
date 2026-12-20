// PAPER CRANES: the thousandth crane – the garland is complete and the wish may come true
#include <cmath>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "states.h"
#include "store.h"

namespace PC {
struct Wish : State {
  float t = 0;
  std::string back;
  struct Riser { float x, y, sp, ph, size; int paper; };
  std::vector<Riser> rise;
  void enter(const Arg& a) override {
    t = 0; back = a.back.empty() ? "title" : a.back;
    A::playSong("finale", 2.0f, false);
    A::ambience(0, "", 0); A::ambience(1, "", 0);
    Main::setCursor(false);
    rise.clear();
    for (int i = 0; i < 60; i++) rise.push_back({U::rand(40, W - 40), U::rand(H + 20, H + 900), U::rand(26, 60), U::rand(1), U::rand(18, 46), U::randi(0, PAPERS - 1)});
    inGame = false;
  }
  void input(double) override {
    if (t > 6 && (anyGo() || anyStart() || (Test::autoplay && t > 9))) {
      Store::setBool("wishDue", false);
      A::sfx("ok");
      A::stopMusic(1.0f);
      Main::setState(back);
    }
  }
  void update(double dt) override {
    t += (float)dt;
    for (auto& r : rise) {
      r.y -= r.sp * (float)dt;
      r.x += std::sin(t * 0.7f + r.ph * 6) * 8 * (float)dt;
      r.ph += (float)dt * 0.9f;
      if (r.y < -60) { r.y = H + U::rand(20, 200); r.x = U::rand(40, W - 40); }
    }
  }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, "wish", t, 0.12f);
    // the cranes lift off as small lights
    for (auto& r : rise) {
      float a = U::clamp((t - 1.5f) / 3, 0, 1) * 0.95f;
      ctx.save(); ctx.comp(Comp::Lighter);
      Gfx::glow(ctx, r.x, r.y, r.size * 1.6f, Rgb(255, 214, 150), 0.25f * a);
      ctx.restore();
      Gfx::paperCrane(ctx, r.x, r.y, r.size, r.paper, r.ph, 1, -0.15f, a);
    }
    float a = U::clamp((t - 2.5f) / 2, 0, 1);
    ctx.save(); ctx.globalAlpha(a);
    ctx.fillStyle(radial(W / 2, 260, 0, W / 2, 260, 560).stop(0, "rgba(10,12,30,0.72)").stop(0.7, "rgba(10,12,30,0.45)").stop(1, "rgba(10,12,30,0)"));
    ctx.fillRect(0, 0, W, H);
    UI::title(ctx, "A thousand cranes", W / 2, 170, 88);
    int g = Senbazuru::garlands();
    UI::text(ctx, g <= 1 ? "the garland is complete" : std::to_string(g) + " garlands of a thousand", W / 2, 248, 26, "#ffe8c0", Align::Center, 800);
    std::string w = Senbazuru::wish();
    float b = U::clamp((t - 4.5f) / 2, 0, 1);
    ctx.globalAlpha(a * b);
    if (!w.empty()) {
      UI::text(ctx, "May it come true:", W / 2, 330, 24, "#ffffff", Align::Center, 700);
      UI::title(ctx, w, W / 2, 392, 52, "#fff4d8");
    } else {
      UI::wrap(ctx, "Folded together, crane by crane. Make your wish – and write it down under OPTIONS for the next thousand.", W / 2, 350, 760, 32, 24, "#fff4d8", Align::Center);
    }
    ctx.restore();
    if (t > 6) UI::text(ctx, "any button: on to the next thousand", W / 2, 680, 18, "#f0e6d4", Align::Center, 700);
  }
};

void initWish() { registerState("wish", new Wish()); }
}  // namespace PC
