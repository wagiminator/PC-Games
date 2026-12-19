// DINO HAVEN: the sound effects of js/sound.js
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
  else if (n == "path") noise(t, 0.12, BANDPASS, 2200, 1200, 1.5f, 0.12f);
  else if (n == "fence") { osc(t, TRI, 320, 220, 0.08, 0.1f); noise(t, 0.06, BANDPASS, 1800, 900, 2, 0.1f); }
  else if (n == "demolish") { noise(t, 0.45, LOWPASS, 1500, 120, 1, 0.35f); osc(t, SQUARE, 110, 50, 0.3, 0.06f); }
  else if (n == "deny") { osc(t, SQUARE, 220, 160, 0.14, 0.05f); osc(t + 0.09, SQUARE, 180, 130, 0.14, 0.04f); }
  else if (n == "coin") { ding(t, 1760, 0.025f, 0.08); ding(t + 0.05, 2349, 0.022f, 0.12); }
  else if (n == "cash") { ding(t, 1568, 0.05f, 0.12); ding(t + 0.06, 2093, 0.05f, 0.2); }
  else if (n == "plant") { noise(t, 0.15, BANDPASS, 900, 500, 1.2f, 0.12f); ding(t + 0.05, 1320, 0.03f, 0.15); }
  else if (n == "water") { noise(t, 0.35, LOWPASS, 700, 250, 3, 0.2f); osc(t, SINE, 500, 260, 0.2, 0.04f); }
  else if (n == "hatch") { notes(t, {72, 76, 79, 84}, TRI, 0.07, 0.06f, 0.25); roar(t + 0.3, 220, 0.35, 0.18f); }
  else if (n == "roar") roar(t, 110, 1.1, 0.4f);
  else if (n == "roarSmall") roar(t, 260, 0.45, 0.25f);
  else if (n == "crash") { noise(t, 0.6, LOWPASS, 2400, 150, 1, 0.45f); osc(t, SQUARE, 90, 40, 0.4, 0.08f); noise(t + 0.05, 0.3, HIGHPASS, 3000, 1500, 1, 0.12f); }
  else if (n == "dart") { noise(t, 0.08, HIGHPASS, 4000, 2000, 1, 0.25f); osc(t + 0.02, SQUARE, 900, 300, 0.05, 0.05f); }
  else if (n == "sleep") notes(t, {76, 72, 67}, SINE, 0.12, 0.05f, 0.3);
  else if (n == "siren") {
    for (int i = 0; i < 4; i++) { osc(t + i * 0.36, SAW, 620, 880, 0.18, 0.035f, true); osc(t + i * 0.36 + 0.18, SAW, 880, 620, 0.18, 0.035f, true); }
  }
  else if (n == "scream") { osc(t, SAW, 900, 1400, 0.25, 0.05f); osc(t + 0.2, SAW, 1300, 700, 0.3, 0.04f); }
  else if (n == "month") notes(t, {72, 79, 84, 88}, TRI, 0.08, 0.06f, 0.3);
  else if (n == "star") notes(t, {84, 88, 91, 96}, SINE, 0.07, 0.07f, 0.35);
  else if (n == "starDown") notes(t, {79, 75, 72}, TRI, 0.1, 0.05f, 0.3);
  else if (n == "news") { ding(t, 988, 0.04f, 0.15); ding(t + 0.08, 1319, 0.04f, 0.2); }
  else if (n == "thunder") { noise(t, 0.25, HIGHPASS, 2500, 800, 1, 0.35f); noise(t + 0.05, 2.2, LOWPASS, 900, 60, 2, 0.55f, 0.6f); noise(t + 0.4, 1.6, LOWPASS, 400, 50, 2, 0.4f, 0.5f); }
  else if (n == "horn") { osc(t, SAW, 147, 147, 0.7, 0.05f); osc(t, SAW, 185, 185, 0.7, 0.04f); osc(t + 0.85, SAW, 147, 147, 0.5, 0.04f); osc(t + 0.85, SAW, 185, 185, 0.5, 0.03f); }
  else if (n == "menuMove") ding(t, 784, 0.04f, 0.08);
  else if (n == "menuOk") { ding(t, 880, 0.05f, 0.1); ding(t + 0.06, 1175, 0.05f, 0.14); }
  else if (n == "menuBack") { ding(t, 1175, 0.05f, 0.1); ding(t + 0.06, 880, 0.05f, 0.14); }
  else if (n == "secret") notes(t, {72, 79, 84, 88, 91, 96, 100}, SINE, 0.06, 0.07f, 0.4);
  else if (n == "secretOff") notes(t, {84, 79, 72, 67}, SINE, 0.07, 0.07f, 0.3);
}
// the browser version has no jingles
static void doJingle(const std::string&) {}
