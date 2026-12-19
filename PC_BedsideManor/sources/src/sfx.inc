// BEDSIDE MANOR: the sound effects of js/sound.js
static Voice& osc(double t, int type, float f0, float f1, double dur, float vol, bool lin = false) {
  Voice& v = newVoice(t, t + dur + 0.02);
  Osc& o = v.add(type, f0);
  o.f.set(f0, t);
  if (f1 != f0) { if (lin) o.f.lin(f1, t + dur); else o.f.exp(std::max(1.f, f1), t + dur); }
  v.g.set(vol, t); v.g.exp(0.0008f, t + dur);
  v.sfx = 1;
  return v;
}
static void noise(double t, double dur, int type, float f0, float f1, float q, float vol, float rev = 0) {
  Voice& v = newVoice(t, t + dur + 0.05);
  v.noise = true; v.ft = type; v.fq = q;
  v.ff.set(f0, t); v.ff.exp(std::max(20.f, f1), t + dur);
  v.g.set(vol, t); v.g.exp(0.0008f, t + dur);
  v.sfx = 1; v.revS = rev;
}
static void notes(double t, std::initializer_list<float> lst, int type, double stp, float vol, double dur = 0) {
  int i = 0;
  for (float m : lst) { osc(t + i * stp, type, mtof(m), mtof(m), dur > 0 ? dur : stp * 1.6, vol); i++; }
}
static void ding(double t, float f, float v = 0.07f, double d = 0.35) { osc(t, SINE, f, f, d, v); osc(t, SINE, f * 2.01f, f * 2.01f, d * 0.6, v * 0.35f); }
static void roar(double t, float f0, double len, float vol) {
  noise(t, len, LOWPASS, 900, 180, 3, vol, 0.4f);
  noise(t, len * 0.9, BANDPASS, f0 * 3, f0 * 1.5f, 4, vol * 0.7f, 0.4f);
  osc(t, SAW, f0, f0 * 0.55f, len, vol * 0.35f);
  osc(t + 0.02, SAW, f0 * 1.03f, f0 * 0.5f, len, vol * 0.25f);
}
static void doSfx(const std::string& n, double t) {
  if (n == "select") osc(t, SINE, 880, 1320, 0.06, 0.07f);
  else if (n == "tool") osc(t, TRI, 600, 900, 0.05, 0.06f);
  else if (n == "build") { noise(t, 0.18, LOWPASS, 900, 200, 1, 0.3f); osc(t, TRI, 160, 90, 0.16, 0.12f); osc(t + 0.08, SQUARE, 1400, 1400, 0.03, 0.03f); }
  else if (n == "room") { noise(t, 0.3, LOWPASS, 1200, 200, 1, 0.3f); notes(t + 0.1, {67, 72, 76}, TRI, 0.07, 0.05f, 0.25); }
  else if (n == "demolish") { noise(t, 0.45, LOWPASS, 1500, 120, 1, 0.35f); osc(t, SQUARE, 110, 50, 0.3, 0.06f); }
  else if (n == "deny") { osc(t, SQUARE, 220, 160, 0.14, 0.05f); osc(t + 0.09, SQUARE, 180, 130, 0.14, 0.04f); }
  else if (n == "coin") { ding(t, 1760, 0.025f, 0.08); ding(t + 0.05, 2349, 0.022f, 0.12); }
  else if (n == "cash") { ding(t, 1568, 0.05f, 0.12); ding(t + 0.06, 2093, 0.05f, 0.2); }
  else if (n == "cure") notes(t, {72, 76, 79, 84}, SINE, 0.07, 0.07f, 0.3);
  else if (n == "fail") notes(t, {72, 68, 65}, TRI, 0.12, 0.05f, 0.3);
  else if (n == "zap") { osc(t, SAW, 200, 1600, 0.25, 0.05f); noise(t, 0.3, HIGHPASS, 3000, 6000, 1, 0.1f); }
  else if (n == "boing") { osc(t, SINE, 180, 520, 0.18, 0.12f); osc(t + 0.15, SINE, 520, 260, 0.2, 0.08f); }
  else if (n == "can") { noise(t, 0.08, BANDPASS, 3000, 1500, 3, 0.15f); osc(t, TRI, 900, 700, 0.06, 0.04f); }
  else if (n == "flush") noise(t, 0.9, LOWPASS, 1800, 300, 1, 0.25f, 0.4f);
  else if (n == "hire") notes(t, {76, 79, 84}, TRI, 0.07, 0.06f, 0.25);
  else if (n == "chime") { ding(t, 988, 0.05f, 0.3); ding(t + 0.22, 784, 0.05f, 0.3); ding(t + 0.44, 659, 0.05f, 0.45); }
  else if (n == "month") notes(t, {72, 79, 84, 88}, TRI, 0.08, 0.06f, 0.3);
  else if (n == "news") { ding(t, 988, 0.04f, 0.15); ding(t + 0.08, 1319, 0.04f, 0.2); }
  else if (n == "bad") { ding(t, 659, 0.04f, 0.18); ding(t + 0.12, 523, 0.04f, 0.25); }
  else if (n == "menuMove") ding(t, 784, 0.04f, 0.08);
  else if (n == "menuOk") { ding(t, 880, 0.05f, 0.1); ding(t + 0.06, 1175, 0.05f, 0.14); }
  else if (n == "menuBack") { ding(t, 1175, 0.05f, 0.1); ding(t + 0.06, 880, 0.05f, 0.14); }
  else if (n == "secret") notes(t, {72, 79, 84, 88, 91, 96, 100}, SINE, 0.06, 0.07f, 0.4);
  else if (n == "secretOff") notes(t, {84, 79, 72, 67}, SINE, 0.07, 0.07f, 0.3);
}
// A.jingle: the music stops, a short tune on the lead voices

static void doJingle(const std::string& name) {
  static const std::map<std::string, std::vector<std::pair<float, double>>> SEQ = {
    {"clear", {{72, 0.12}, {76, 0.12}, {79, 0.12}, {84, 0.36}, {83, 0.12}, {84, 0.6}}},
    {"gameover", {{69, 0.4}, {65, 0.4}, {62, 0.4}, {57, 1.2}}},
    {"rank", {{72, 0.15}, {76, 0.15}, {79, 0.15}, {84, 0.45}, {79, 0.15}, {84, 0.9}}},
  };
  doStopMusic();
  auto it = SEQ.find(name);
  if (it == SEQ.end()) return;
  double x = now + 0.05;
  for (auto [m, d] : it->second) { voiceLead(x, m, d * 0.95, "square"); voiceLead(x, m - 12, d * 0.95, "soft"); x += d; }
}
