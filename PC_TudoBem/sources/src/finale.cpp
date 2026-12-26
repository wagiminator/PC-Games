// TUDO BEM?: the feast in Vila Bromélia – everybody comes, and Hilde has the last word
#include <algorithm>
#include <cmath>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "store.h"

namespace TB {
using namespace UI;
struct Feast : State {
  float t = 0; int page = 0, talking = -1; std::string line;
  // who stands where, and what they call out (sentences they have said before)
  struct Guest { const char* who; float x, y, h; const char* pt; const char* de; const char* en; };
  static const std::vector<Guest>& guests() {
    static const std::vector<Guest> G = {
      {"lucia", 96, 432, 164, "Oi! Bom dia!", "Hallo! Guten Morgen!", "Hi! Good morning!"}, {"ivo", 232, 432, 164, "Mais alguma coisa?", "Darf es noch etwas sein?", "Anything else?"},
      {"chico", 370, 432, 160, "Que bom que você veio! Que horas são?", "Schön, dass du da bist! Wie spät ist es?", "I’m glad you came! What time is it?"}, {"cida", 506, 432, 160, "Tá com fome?", "Hast du Hunger?", "Are you hungry?"},
      {"neide", 644, 432, 160, "Também acho! Põe esse chapéu. Ficou lindo em você!", "Finde ich auch! Setz diesen Hut auf. Steht dir großartig!", "I think so too! Put on this hat. It looks wonderful on you!"}, {"juca", 786, 432, 164, "Boa viagem! E cuidado com os jacarés!", "Gute Reise! Und Vorsicht vor den Kaimanen!", "Have a good trip! And watch out for the caimans!"},
      {"jacira", 926, 432, 160, "Axé, meu bem!", "Axé, mein Schatz!", "Axé, my dear!"}, {"severino", 1066, 432, 164, "Muito bem!", "Sehr gut!", "Very good!"}, {"iara", 1198, 432, 160, "Claro que eu vou! Todo mundo vai!", "Klar komme ich! Alle kommen!", "Of course I’ll come! Everybody will come!"},
      {"bia", 150, 596, 170, "E aí, beleza?", "Na, alles klar?", "Hey, what’s up?"}, {"yumi", 306, 604, 168, "Oi! O que vai querer hoje?", "Hallo! Was darf es heute sein?", "Hi! What would you like today?"}, {"tiao", 462, 596, 170, "Opa! Tudo bão?", "Hoppla! Alles gut?", "Whoa! All good?"},
      {"rafa", 792, 596, 170, "Bora! Sobe aí!", "Los geht’s! Steig ein!", "Let’s go! Hop on!"}, {"marina", 938, 604, 168, "Fala baixo!", "Sprich leise!", "Keep your voice down!"}, {"tonho", 1080, 596, 172, "Entra na roda! Abaixa! Levanta! Gira!", "Komm in die Roda! Runter! Hoch! Dreh dich!", "Get into the circle! Down! Up! Turn!"}, {"taina", 1210, 604, 168, "Então vamos lá!", "Dann los!", "Let’s do it then!"}, {"ju", 632, 604, 172, "Eu tô tão feliz! Hoje é o meu aniversário!", "Ich bin so glücklich! Heute habe ich Geburtstag!", "I’m so happy! Today is my birthday!"}};
    return G;
  }
  void enter(const Arg&) override { page = 0; t = 0; talking = -1; A::hush(); A::music("estrada_aberta", 1); Gfx::fxClear(); }
  void input(double) override {
    int c = clicked();
    if (Test::autoplay && page == 0 && t > 0.4f) { talking = (talking + 1) % (int)guests().size(); say(talking); t = 0; return; }
    if (backPressed(c)) { A::hush(); A::sfx("back"); Main::setState("karte"); return; }
    if (c == 1) { A::hush(); A::sfx("page"); if (page < 2) { page++; t = 0; if (page == 1) A::sayNext(fem() ? "f" : "m", "O melhor da viagem é quem você encontra."); } else Main::setState("karte"); return; }
    if (c == 2 && page == 1) { A::say(fem() ? "f" : "m", "O melhor da viagem é quem você encontra."); return; }
    if (c >= 100 && c < 100 + (int)guests().size()) say(c - 100);
  }
  void say(int i) {
    auto& g = guests()[i]; talking = i; t = 0;
    if (A::has(g.who, g.pt)) A::say(g.who, g.pt); else std::fprintf(stderr, "no recording: %s|%s\n", g.who, g.pt);
    Gfx::burst(g.x, g.y - 120, Rgb(226, 160, 52), 5, 120);
  }
  void update(double dt) override {
    t += (float)dt; Gfx::fxUpdate((float)dt);
    if (page < 2 && U::random() < dt * 3) { static const Rgb C[4] = {Rgb(178, 66, 40), Rgb(226, 160, 52), Rgb(31, 100, 102), Rgb(109, 128, 56)}; Gfx::burst(U::rand(60, 1220), U::rand(60, 160), C[U::randi(0, 3)], 3, 60); }
  }
  void draw(Canvas& ctx) override {
    beginFrame();
    Gfx::scenery(ctx, "vila");
    ctx.fillStyle("rgba(60,20,64,0.36)"); ctx.fillRect(0, 0, W, H);
    // paper pennants and lanterns over the square
    static const char* C[4] = {RED, OCHRE, TEAL, CREAM};
    for (int s = 0; s < 2; s++) {
      ctx.strokeStyle(INK); ctx.lineWidth(2.5); ctx.beginPath();
      auto yy = [&](float x) { float k = std::fmod(x + s * 160, 427.f) / 427.f; return 74.f + s * 62 + 120 * k * (1 - k); };
      for (float x = 0; x <= W; x += 12) { if (x) ctx.lineTo(x, yy(x)); else ctx.moveTo(x, yy(x)); } ctx.stroke();
      int n = 0; for (float x = 14; x < W; x += 34, n++) { float y = yy(x), w = 11 + std::sin(t * 2 + n) * 1.5f; ctx.beginPath(); ctx.moveTo(x - 11, y); ctx.lineTo(x + 11, y); ctx.lineTo(x + 11, y + 28); ctx.lineTo(x, y + 20); ctx.lineTo(x - 11, y + 28); ctx.closePath(); (void)w; ctx.fillStyle(C[(n + s) % 4]); ctx.fill(); ctx.strokeStyle(INK); ctx.lineWidth(1.8); ctx.stroke(); }
    }
    for (int i = 0; i < (int)guests().size(); i++) {
      if (i == 9) {   // the long table with the eight dishes stands between the two rows
        shape(ctx, 14, 414, 1252, 62, "#f3dfb4", INK, 3.5f);
        for (int k = 0; k < 26; k++) { ctx.fillStyle(k % 2 ? "rgba(178,66,40,0.75)" : "rgba(178,66,40,0.25)"); ctx.fillRect(18 + k * 48, 444, 48, 28); }
        static const char* D[8] = {"ware/cuca.png", "sticker/brigadeiro.png", "ware/queijinho.png", "sticker/feijoada.png", "ware/bolo.png", "zeug/panela.png", "zeug/tigela.png", "sticker/castanha.png"};
        for (int k = 0; k < 8; k++) Gfx::picture(ctx, Gfx::image(D[k]), 164 + k * 136, 442, 104, 62, 1, 1);
      }
      auto& g = guests()[i]; bool on = talking == i && A::speaker() == g.who;
      float b = std::fabs(std::sin(Main::clock() * 3.2 + i * 1.1)) * 7;
      if (page == 0) region(100 + i, g.x - 62, g.y - g.h, 124, g.h);
      Gfx::picture(ctx, Gfx::image(std::string("fig/") + g.who + (on || page == 1 ? "_laugh.png" : "_smile.png")), g.x, g.y - b, g.h * 1.1f, g.h * (page == 0 && hovered() == 100 + i ? 1.06f : 1), 1, 1);
    }
    Gfx::picture(ctx, Gfx::image(std::fmod(t, 1.2) > 0.6 ? "fig/dog_jump.png" : "fig/dog_sit.png"), 70, 700, 120, 116, 1, 1);
    Gfx::fxDraw(ctx);
    if (page == 0) {
      title(ctx, "Que festa!", W / 2, 44, 46, OCHRE);
      paper(ctx, 150, 618, 830, 88, nullptr, 7);
      if (talking >= 0) { auto& g = guests()[talking]; plain(ctx, Content::nameOf(g.who) + ": " + g.pt, 565, 648, 24, INK, Align::Center, 800, 800); plain(ctx, tr(g.de, g.en), 565, 682, 18, SOFT, Align::Center, 700, 800); }
      else box(ctx, tr("Alle sind gekommen. Der Platz ist voll, Farofa springt von einem zum anderen, und auf dem Tisch stehen acht Gerichte aus einem Heft. Tippe deine Gäste an!", "Everyone has come. The square is full, Farofa leaps from one guest to the next, and on the table stand eight dishes from one notebook. Tap your guests!"), 170, 622, 790, 80, 20, INK, Align::Center, 700, true);
      button(ctx, 1, 1000, 628, 250, 70, tr("WEITER", "NEXT"), PRIMARY, true, 25);
    } else if (page == 1) {
      paper(ctx, 140, 200, 1000, 330, nullptr, 10);
      plain(ctx, tr("Acht Seiten, acht Wörter:", "Eight pages, eight words:"), W / 2, 244, 24, SOFT, Align::Center, 800);
      float x = 640 - 420, w = 0; std::vector<float> ws; ctx.font(700, 37, Family::Display);
      for (auto& r : Content::recipes) { float q = (float)ctx.measureText(r.word); ws.push_back(q); w += q + 16; }
      x = W / 2 - (w - 16) / 2;
      for (int i = 0; i < 8; i++) { float k = U::clamp((t - 0.2f - i * 0.28f) * 4, 0, 1); if (k > 0) title(ctx, Content::recipes[i].word, x, 324 + (1 - k) * 30, 37, RED, Align::Left); x += ws[i] + 16; }
      plain(ctx, tr("Das Beste an der Reise ist, wem du begegnest.", "The best thing about the journey is who you meet."), W / 2, 392, 25, INK, Align::Center, 800, 860);
      button(ctx, 2, 440, 440, 180, 62, "", QUIET); speakerIcon(ctx, 530, 471, 34, INK, A::speaking());
      button(ctx, 1, 660, 440, 220, 62, tr("WEITER", "NEXT"), PRIMARY, true, 24);
    } else {
      ctx.fillStyle("rgba(34,24,16,0.45)"); ctx.fillRect(0, 0, W, H);
      paper(ctx, 210, 40, 860, 646, nullptr, 10);
      title(ctx, tr("Der letzte Brief", "The Last Letter"), W / 2, 94, 38, RED);
      int h = 0, hs = 0, st = 0, w = 0; for (auto& s : Content::scenes) { h += Progress::hearts(s.id); hs += 3; } for (auto& s : Content::stickers) st += Progress::hasSticker(s.id); w = (int)Vocab::cards().size();
      box(ctx, tr("Mein liebes Kind,\nacht Seiten, acht Wörter. Jetzt kennst du mein ganzes Geheimnis. Die Rezepte sind gut, aber verschenkt habe ich sie nur, damit dir überall jemand die Tür aufmacht.\nDu hast Verben verwechselt und trotzdem jeden verstanden. So habe ich es auch gemacht, vierzig Jahre lang. Niemand hat je gesagt: „Komm wieder, wenn du keine Fehler mehr machst.“ Alle haben gesagt: „Entra, a casa é sua!“\nDer Bus gehört dir, die Freunde auch. Und das Heft hat hinten noch leere Seiten.\nDeine Tante Hilde", "My dear child,\neight pages, eight words. Now you know my whole secret. The recipes are good, but I only gave them away so that someone would open the door for you wherever you went.\nYou mixed up your verbs and understood everyone all the same. That is how I did it too, for forty years. Nobody ever said: “Come back when you don’t make mistakes anymore.” They all said: “Entra, a casa é sua!”\nThe bus is yours, and so are the friends. And there are still empty pages at the back of the notebook.\nYour Aunt Hilde"), 262, 130, 756, 380, 23.5f, INK, Align::Left, 600);
      shape(ctx, 262, 526, 756, 62, "rgba(226,160,52,0.28)", INK, 2);
      plain(ctx, std::to_string(h) + tr(" von ", " of ") + std::to_string(hs) + tr(" Herzen  ·  ", " hearts  ·  ") + std::to_string(st) + tr(" von ", " of ") + std::to_string(Content::stickers.size()) + tr(" Stickern  ·  ", " stickers  ·  ") + std::to_string(w) + tr(" Wörter im Heft", " words in the notebook"), W / 2, 558, 21, INK, Align::Center, 800, 730);
      button(ctx, 1, 500, 604, 280, 66, tr("ZUR KARTE", "TO THE MAP"), PRIMARY, true, 24);
    }
    backButton(ctx);
    cursor(ctx);
  }
};
void initFinale() { registerState("fest", new Feast()); }
}  // namespace TB
