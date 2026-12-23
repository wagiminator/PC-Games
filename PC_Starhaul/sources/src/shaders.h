// STARHAUL (native): the shaders of the 3D view. They are those of the browser version; what three.js added there by
// itself (logarithmic depth, lighting, tone mapping, colour space) is written out here.
//   OUT 0: linear light into the HDR picture, 1: tone mapping and sRGB at once (FAST and the shipyard), 2: only sRGB
#pragma once
namespace GLSL {
const char* const VERT = R"(
in vec3 position; in vec3 normal; in vec2 uv; in vec3 color; in vec4 light; in vec3 card;
uniform mat4 proj; uniform mat3 view; uniform mat3 model; uniform vec3 at;   // at: place seen from the camera
out float vDepth;
vec4 eye(vec3 p) { return vec4(view * (model * p + at), 1.0); }
void put(vec4 e) { gl_Position = proj * e; vDepth = 1.0 + gl_Position.w; }
)";
const char* const FRAG = R"(
in float vDepth; uniform float depthFC; out vec4 fragColor;
vec3 aces(vec3 c) {
  const mat3 A = mat3(vec3(0.59719, 0.07600, 0.02840), vec3(0.35458, 0.90834, 0.13383), vec3(0.04823, 0.01566, 0.83777));
  const mat3 B = mat3(vec3(1.60475, -0.10208, -0.00327), vec3(-0.53108, 1.10813, -0.07276), vec3(-0.07367, -0.00605, 1.07602));
  c = A * (c * 1.05 / 0.6);
  c = (c * (c + 0.0245786) - 0.000090537) / (c * (0.983729 * c + 0.4329510) + 0.238081);
  return clamp(B * c, 0.0, 1.0);
}
vec3 srgb(vec3 c) { return mix(pow(max(c, vec3(0.0)), vec3(0.41666)) * 1.055 - vec3(0.055), c * 12.92, vec3(lessThanEqual(c, vec3(0.0031308)))); }
void give(vec3 c, float a) {
#if OUT == 1
  c = srgb(aces(c));
#elif OUT == 2
  c = srgb(c);
#endif
  fragColor = vec4(c, a);
}
void depth() {
#ifndef NODEPTH
  gl_FragDepth = log2(vDepth) * depthFC * 0.5;
#endif
}
)";

// ships, station, rocks, moons and debris: Phong or Lambert, sun, sky light and three lamps
const char* const MODEL_V = R"(
uniform mat3 turn; out vec3 vN; out vec3 vP; out vec2 vUv; out vec3 vCol;
void main() { vN = turn * normal; vP = model * position + at; vUv = uv; vCol = color; put(vec4(view * vP, 1.0)); }
)";
const char* const MODEL_F = R"(
uniform sampler2D map; uniform vec3 tint; uniform vec3 emissive; uniform vec3 specular; uniform float shine;
uniform vec3 dirL[2]; uniform vec3 dirC[2]; uniform vec3 hemiS; uniform vec3 hemiG;
uniform vec3 lampP[3]; uniform vec3 lampC[3]; uniform float lampD[3]; uniform float lampK[3];
in vec3 vN; in vec3 vP; in vec2 vUv; in vec3 vCol;
const float RPI = 0.3183098861837907;
vec3 diff, spec, N, V;
void shineOn(vec3 L, vec3 c) {
  vec3 irr = clamp(dot(N, L), 0.0, 1.0) * c;
  diff += irr * RPI;
#ifdef SPEC
  vec3 H = normalize(L + V); float nh = clamp(dot(N, H), 0.0, 1.0), vh = clamp(dot(V, H), 0.0, 1.0), f = exp2((-5.55473 * vh - 6.98316) * vh);
  spec += irr * (specular * (1.0 - f) + f) * 0.25 * RPI * (shine * 0.5 + 1.0) * pow(nh, shine);
#endif
}
void main() {
  depth();
  vec3 base = tint, glow = emissive;
#ifdef VCOLOR
  base *= vCol;
#endif
#ifdef MAP
  vec4 t = texture(map, vUv); base *= t.rgb;
#endif
#ifdef LIT
  glow += base * clamp((1.0 - t.a) * 2.0, 0.0, 1.0) * 2.4;                    // windows and other parts that shine by themselves
#endif
  N = normalize(vN); V = normalize(-vP); diff = vec3(0.0); spec = vec3(0.0);
  for (int i = 0; i < 2; i++) shineOn(dirL[i], dirC[i]);
  for (int i = 0; i < 3; i++) if (lampD[i] > 0.0) {
    vec3 d = lampP[i] - vP; float l = length(d);
    if (l < lampD[i]) { float q = l / lampD[i]; q *= q; float w = clamp(1.0 - q * q, 0.0, 1.0); shineOn(d / l, lampC[i] * w * w / max(pow(l, lampK[i]), 0.01)); }
  }
  diff += mix(hemiG, hemiS, 0.5 * N.y + 0.5) * RPI;
  give(diff * base + spec + glow, 1.0);
}
)";

// a plain colour or picture: sun, sky, docking slot, laser beams, shockwave
const char* const BASIC_V = R"(
out vec2 vUv; out vec3 vCol; void main() { vUv = uv; vCol = color; put(eye(position)); }
)";
const char* const BASIC_F = R"(
uniform vec3 tint; uniform float opacity; uniform sampler2D map; in vec2 vUv; in vec3 vCol;
void main() {
  depth(); vec3 c = tint;
#ifdef VCOLOR
  c *= vCol;
#endif
#ifdef MAP
  c *= texture(map, vUv).rgb;
#endif
  give(c, opacity);
}
)";
const char* const SPRITE_V = R"(
uniform float size; out vec2 vUv; void main() { vUv = position.xy + 0.5; vec4 e = vec4(view * at, 1.0); e.xy += position.xy * size; put(e); }
)";
const char* const SPRITE_F = R"(
uniform vec3 tint; uniform float opacity; uniform sampler2D map; in vec2 vUv; void main() { depth(); give(tint, opacity * texture(map, vUv).a); }
)";
const char* const STARS_V = R"(
uniform float size; out vec3 vCol; void main() { vCol = color; gl_Position = proj * vec4(view * position, 1.0); gl_PointSize = size; vDepth = 1.0; }
)";
const char* const STARS_F = R"(
uniform sampler2D map; in vec3 vCol; void main() { give(vCol, texture(map, gl_PointCoord).a); }
)";

// all lights of a ship or of the station: cards that turn to the camera, engine flames are stretched backwards
const char* const LIGHTS_V = R"(
uniform float thrust; uniform float reach; uniform float time; uniform float px; out vec3 vC; out vec3 vL;
void main() {
  float r = light.x * 0.5, kind = light.y, ph = light.z, a = 1.0, len = 0.0; vec3 c = color;
  if (kind < 0.5) { a = 0.35 + 0.65 * thrust; len = card.z * reach * (0.12 + 0.88 * thrust) * (1.0 + 0.07 * sin(time * 47.0 + ph) + 0.04 * sin(time * 83.0 + ph * 2.0)); }
  else if (kind < 1.5) a = sin(time * 3.0 + ph) > 0.5 ? 1.0 : 0.12;
  else if (kind < 2.5) c = sin(time * 12.0 + ph) > 0.0 ? vec3(0.06, 0.25, 1.0) : vec3(1.0, 0.05, 0.05);
  else if (kind < 3.5) a = 1.0;
  else if (kind < 4.5) a = sin(time * 6.0 - ph) > 0.0 ? 1.0 : 0.35;
  else a = sin(time * 4.0 + ph) > 0.3 ? 1.0 : 0.1;
  vC = c * a * light.w;
  vec3 A = eye(position).xyz, B = eye(position + vec3(0.0, 0.0, len)).xyz;
  r = max(r, 0.9 * -A.z / (proj[1][1] * px));                                // never smaller than a pixel
  vec2 d = (B.xy / B.z * A.z) - A.xy; float L = length(d);                   // the flame as it is seen on the screen
  vec2 s = L > 0.001 * r ? d / L : vec2(0.0, 1.0);
  float u = card.y < 0.0 ? -r : L + r, v = card.x * r;
  vL = vec3(u / r, card.x, L / r);
  put(vec4(A.xy + s * u + vec2(-s.y, s.x) * v, A.z, 1.0));
  if (A.z > -1.0 || B.z > -1.0) gl_Position = vec4(0.0, 0.0, 2.0, 1.0);
}
)";
const char* const LIGHTS_F = R"(
in vec3 vC; in vec3 vL;
void main() {
  depth();
  float q = clamp(vL.x, 0.0, vL.z), t = q / max(vL.z, 0.001);
  float d = length(vec2(vL.x - q, vL.y)) / mix(1.0, 0.3, t);
  if (d > 1.0) discard;
  float g = 1.0 - d; g = g * g * pow(1.0 - 0.85 * t, 1.4);
  give(vC * g + vec3(dot(vC, vec3(0.5))) * pow(g, 5.0), 1.0);
}
)";

// ground, sea, clouds, city lights, lava, the haze and the shadow of the rings in one pass
const char* const GROUND_V = R"(
out vec2 vUv; out vec3 vN; out vec3 vP; out vec3 vT; uniform mat3 turn;
void main() { vUv = uv; vN = normalize(turn * normal); vT = normalize(turn * vec3(normal.z, 0.0001, -normal.x)); vP = model * position + at; put(vec4(view * vP, 1.0)); }
)";
const char* const GROUND_F = R"(
uniform sampler2D map; uniform sampler2D air; uniform sampler2D ringMap;
uniform vec4 place; uniform vec3 tint; uniform vec3 sunDir; uniform vec3 sunCol; uniform vec3 haze; uniform vec3 ringN;
uniform float cloudTurn; uniform float cloudy; uniform float lava; uniform float ringed;
in vec2 vUv; in vec3 vN; in vec3 vP; in vec3 vT;
void main() {
  depth();
  vec2 uv = vUv * place.zw + place.xy;
  vec4 g = texture(map, uv);
  vec3 N = normalize(vN), V = normalize(-vP);
  float water = lava > 0.5 ? 0.0 : clamp((1.0 - g.a) * 1.25, 0.0, 1.0), glow = lava > 0.5 ? 1.0 - g.a : 0.0;
#if SIMPLE
  vec3 R = N; float fine = 0.5;
#else
  // relief from the brightness of the ground
  float fine = texture(map, uv * 7.0).g, e = 1.0 / 1024.0;
  vec2 d = vec2(texture(map, uv + vec2(e, 0.0)).g - g.g, texture(map, uv + vec2(0.0, e * 2.0)).g - g.g) * place.zw;
  vec3 T = normalize(vT), R = normalize(N - (T * d.x + cross(N, T) * d.y) * 2.2 * (1.0 - water));
#endif
  float sun = dot(N, sunDir), day = smoothstep(-0.12, 0.3, sun), lit = max(0.0, dot(R, sunDir)) * day;
  vec3 ground = g.rgb * tint * (0.72 + 0.56 * fine * (1.0 - water) + 0.2 * water);
  vec2 cu = vec2(vUv.x + cloudTurn, vUv.y);
  vec4 a = texture(air, cu);
  float cloud = a.r * cloudy, shade = 1.0;
#if !SIMPLE
  shade -= 0.45 * texture(air, cu + vec2(0.004, 0.002)).r * cloudy;
#endif
  float ringShade = 1.0;
  if (ringed > 0.5) {
    float t = -dot(N, ringN) / dot(sunDir, ringN);
    if (t > 0.0) { float r = (length(N + sunDir * t) - 1.45) / 0.95; if (r > 0.0 && r < 1.0) ringShade = 1.0 - 0.7 * texture(ringMap, vec2(r, 0.5)).a; }
  }
  vec3 warm = mix(vec3(1.0, 0.55, 0.32), vec3(1.0), smoothstep(0.0, 0.35, sun)) * sunCol;
  vec3 c = ground * (lit * shade * warm * 1.75 + 0.012);
  float spec = pow(max(0.0, dot(N, normalize(sunDir + V))), 90.0) * water * day;
  c += warm * spec * 0.55 * shade;
  c = mix(c, vec3(0.92) * (max(0.0, sun * 0.85 + 0.15) * day * warm * 1.15 + 0.01), cloud * 0.92);
  c *= ringShade;
  c += vec3(1.0, 0.72, 0.36) * a.g * (1.0 - water) * (1.0 - cloud * 0.8) * smoothstep(0.06, -0.14, sun) * 1.4;
  c += g.rgb * glow * (1.0 - cloud * 0.7) * (0.9 + 1.6 * (1.0 - day));
  float rim = 1.0 - max(0.0, dot(N, V)), sky = smoothstep(-0.18, 0.4, sun);
  c = mix(c, haze * (0.95 * sky + 0.01), pow(rim, 3.0) * 0.65 + 0.03);
  give(c, 1.0);
}
)";
// the glow of the air around the planet: depends on how closely the line of sight passes it
const char* const HALO_V = R"(
out vec3 vP; void main() { vP = model * position + at; put(vec4(view * vP, 1.0)); }
)";
const char* const HALO_F = R"(
uniform vec3 haze; uniform vec3 sunDir; uniform vec3 centre; uniform float radius; in vec3 vP;
void main() {
  depth();
  vec3 d = normalize(vP), q = d * max(0.0, dot(centre, d)) - centre;
  float b = length(q) / radius, k = clamp(1.0 - (b - 1.0) / 0.075, 0.0, 1.0);
  give(haze * k * k * k * 0.9 * smoothstep(-0.3, 0.45, dot(normalize(q), sunDir)), 1.0);
}
)";
const char* const RING_V = R"(
uniform mat3 turn; out vec2 vQ; out float vA; out vec3 vN; out vec3 vR;
void main() { vQ = position.xy; vA = uv.y; vN = normalize(turn * vec3(0.0, 0.0, 1.0)); vR = turn * position; put(eye(position)); }
)";
const char* const RING_F = R"(
uniform sampler2D map; uniform vec3 sunDir; uniform vec3 sunCol; in vec2 vQ; in float vA; in vec3 vN; in vec3 vR;
void main() {
  depth();
  float r = (length(vQ) - 1.45) / 0.95;
  if (r < 0.0 || r > 1.0) discard;
  vec4 c = texture(map, vec2(r, vA));
  float t = dot(vR, sunDir), s = t < 0.0 ? smoothstep(0.97, 1.03, length(vR - sunDir * t)) : 1.0;
  give(c.rgb * sunCol * (0.03 + s * (0.45 + 0.75 * abs(dot(vN, sunDir)))), c.a);
}
)";

const char* const FIRE_V = R"(
uniform float size; uniform float rot; out vec2 vUv;
void main() { vUv = position.xy + 0.5; vec4 e = vec4(view * at, 1.0); float c = cos(rot), s = sin(rot); e.xy += mat2(c, s, -s, c) * position.xy * size; put(e); }
)";
const char* const FIRE_F = R"(
uniform sampler2D map; uniform float k; uniform float gain; in vec2 vUv;
vec3 pic(float n) { return texture(map, (vec2(mod(n, 4.0), 3.0 - floor(n / 4.0)) + clamp(vUv, 0.01, 0.99)) / 4.0).rgb; }
void main() { depth(); float f = clamp(k, 0.0, 1.0) * 14.0, n = floor(f); give(mix(pic(n), pic(n + 1.0), f - n) * gain, 1.0); }
)";
const char* const SPARKS_V = R"(
uniform float t; uniform float size; uniform float life; uniform float px; out float vA;
void main() {
  vec4 e = eye(position * (1.0 - exp(-0.7 * t)) / 0.7);
  vA = max(0.0, 1.0 - t / (life * (0.5 + 0.5 * fract(position.x * 7.3))));
  put(e);
  gl_PointSize = vA > 0.0 ? max(1.5, size * px * proj[1][1] / max(1.0, -e.z)) : 0.0;
  if (vA <= 0.0) gl_Position = vec4(0.0, 0.0, 2.0, 1.0);
}
)";
const char* const SPARKS_F = R"(
uniform vec3 tint; in float vA;
void main() { depth(); float g = max(0.0, 1.0 - length(gl_PointCoord - 0.5) * 2.0); give(mix(vec3(1.0, 0.25, 0.05), tint, vA) * g * g * vA * 3.0, 1.0); }
)";
// lines in a box around the camera, moved by the graphics card; card.x: 0 the grain, 1 the end of its trail
const char* const DUST_V = R"(
uniform vec3 pos; uniform vec3 tail; out float vA;
void main() {
  vec3 p = mod(position - pos + 800.0, 1600.0) - 800.0;
  vA = (1.0 - card.x * 0.8) * smoothstep(800.0, 450.0, length(p));
  put(vec4(view * (p + tail * card.x), 1.0));
}
)";
const char* const DUST_F = R"(
uniform float k; in float vA; void main() { depth(); give(vec3(0.42, 0.52, 0.72) * k * vA, 1.0); }
)";
const char* const TUNNEL_V = R"(
out vec2 vUv; void main() { vUv = uv; gl_Position = proj * vec4(position, 1.0); vDepth = 1.0; }
)";
const char* const TUNNEL_F = R"(
// the pattern has to run towards the camera (y = 1), its bright heads first
uniform float t; uniform float amp; uniform vec3 col; in vec2 vUv;
float h(float n) { return fract(sin(n) * 43758.5453); }
void main() {
  float a = floor(vUv.x * 90.0);
  float s = fract(t * (1.5 + h(a + 7.0) * 3.0) - vUv.y * (1.0 + h(a) * 2.0) * 3.0 + h(a + 5.0));
  float streak = smoothstep(0.0, 0.05, s) * smoothstep(0.35, 0.05, s) * step(0.35, h(a + 3.0));
  float rings = pow(abs(sin(vUv.y * 40.0 - t * 30.0)), 30.0) * 0.6;
  float fade = smoothstep(0.0, 0.25, vUv.y) * smoothstep(1.0, 0.6, vUv.y);
  give(mix(col, vec3(1.0), streak * 0.6) * (streak + rings * 0.5 + 0.08) * amp * fade, 1.0);
}
)";

/* ---------- from the scene to the screen ---------- */
const char* const POST_V = R"(
out vec2 vUv; out float vDepth; uniform vec4 rect;                           // rect: place in the window, -1..1
void main() { vUv = position.xy * 0.5 + 0.5; vDepth = 1.0; gl_Position = vec4(mix(rect.xy, rect.zw, vUv), 0.0, 1.0); }
)";
const char* const POST_HEAD = R"(
uniform sampler2D map; uniform vec2 stp; in vec2 vUv;
vec3 four(float d) { return (texture(map, vUv + stp * vec2(-d, -d)).rgb + texture(map, vUv + stp * vec2(d, -d)).rgb + texture(map, vUv + stp * vec2(-d, d)).rgb + texture(map, vUv + stp * vec2(d, d)).rgb) * 0.25; }
)";
// only what is brighter than white glows
const char* const PICK_F = "void main() { vec3 c = min(four(1.0), vec3(12.0)); float l = max(c.r, max(c.g, c.b)); fragColor = vec4(c * smoothstep(0.9, 1.25, l), 1.0); }\n";
const char* const DOWN_F = "void main() { fragColor = vec4(four(1.0), 1.0); }\n";
const char* const UP_F = "void main() { fragColor = vec4(four(0.75) * 0.85, 1.0); }\n";
// Without multisampling the edges are smoothed here: where the brightness jumps, the picture is blended along the edge.
const char* const FINAL_F = R"(
uniform sampler2D glow;
float luma(vec3 c) { return sqrt(min(1.0, dot(c, vec3(0.3, 0.59, 0.11)))); }
vec3 pick(vec2 p) { return texture(map, p).rgb; }
void main() {
  vec3 c = pick(vUv);
#if SMOOTH
  float m = luma(c), a = luma(pick(vUv - stp)), b = luma(pick(vUv + vec2(stp.x, -stp.y))), d = luma(pick(vUv + vec2(-stp.x, stp.y))), e = luma(pick(vUv + stp));
  float lo = min(m, min(min(a, b), min(d, e))), hi = max(m, max(max(a, b), max(d, e)));
  if (hi - lo > max(0.06, hi * 0.16)) {
    vec2 dir = vec2((d + e) - (a + b), (a + d) - (b + e));
    dir = clamp(dir / (min(abs(dir.x), abs(dir.y)) + max((a + b + d + e) * 0.03, 0.008)), -6.0, 6.0) * stp;
    vec3 n = 0.5 * (min(pick(vUv - dir / 6.0), 2.0) + min(pick(vUv + dir / 6.0), 2.0));
    vec3 f = 0.5 * n + 0.25 * (min(pick(vUv - dir * 0.5), 2.0) + min(pick(vUv + dir * 0.5), 2.0));
    float l = luma(f); c = l < lo || l > hi ? n : f;
  }
#endif
  give(c + texture(glow, vUv).rgb * 0.32, 1.0);
}
)";
const char* const COPY_F = "void main() { fragColor = vec4(texture(map, vUv).rgb, 1.0); }\n";
// the menus: premultiplied, blue first, top row first
const char* const HUD_F = "void main() { fragColor = texture(map, vec2(vUv.x, 1.0 - vUv.y)).bgra; }\n";
}  // namespace GLSL
