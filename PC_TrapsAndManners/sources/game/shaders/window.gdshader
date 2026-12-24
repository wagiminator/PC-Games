shader_type spatial;
render_mode unshaded;
// what is outside: 0 garden at night, 1 round porthole with sea, 2 passing landscape
uniform int kind = 0; uniform float tm = 0.0;
float h1(float x) { return fract(sin(x * 91.7) * 4375.5); }
float hill(float x, float s) { float i = floor(x), f = smoothstep(0.0, 1.0, fract(x)); return mix(h1(i + s), h1(i + 1.0 + s), f); }
void fragment() {
	vec2 u = UV; u.y = 1.0 - u.y; vec3 c = mix(vec3(0.10, 0.14, 0.30), vec3(0.02, 0.04, 0.13), u.y);
	vec2 g = floor(u * 26.0); float st = step(0.975, h1(g.x * 7.1 + g.y * 13.7)); vec2 q = fract(u * 26.0) - 0.5; c += st * smoothstep(0.35, 0.0, length(q)) * (0.6 + 0.4 * sin(tm * 2.0 + g.x));
	float m = length((u - vec2(0.70, 0.78)) * vec2(0.85, 1.0)); c = mix(c, vec3(1.0, 0.95, 0.78), smoothstep(0.105, 0.095, m)); c += vec3(0.25, 0.25, 0.32) * smoothstep(0.42, 0.0, m) * 0.6;
	if (kind == 0) { float t = 0.20 + 0.16 * hill(u.x * 5.0, 3.0) + 0.05 * hill(u.x * 23.0, 9.0); c = mix(c, vec3(0.02, 0.05, 0.05), step(u.y, t)); }
	if (kind == 1) { float t = 0.42 + 0.03 * sin(tm * 0.8) + 0.02 * sin(u.x * 14.0 + tm * 2.2) + 0.012 * sin(u.x * 31.0 - tm * 3.0); vec3 w = mix(vec3(0.02, 0.09, 0.16), vec3(0.06, 0.22, 0.32), u.y / t); w += vec3(0.7, 0.68, 0.55) * smoothstep(0.75, 1.0, sin(u.y * 90.0 + sin(u.x * 30.0 + tm * 2.0) * 2.0)) * smoothstep(0.16, 0.0, abs(u.x - 0.7)) * 0.5; c = mix(c, w, step(u.y, t)); if (length(u - 0.5) > 0.5) discard; }
	if (kind == 2) { float a = 0.36 + 0.16 * hill(u.x * 2.0 + tm * 0.35, 2.0); c = mix(c, vec3(0.05, 0.08, 0.16), step(u.y, a)); float b = 0.24 + 0.14 * hill(u.x * 4.0 + tm * 1.3, 5.0); c = mix(c, vec3(0.03, 0.05, 0.09), step(u.y, b)); float p = fract(u.x * 0.5 + tm * 1.1); c = mix(c, vec3(0.01), step(abs(p - 0.5), 0.012) * step(u.y, 0.75)); float v = step(0.9, h1(floor(u.x * 9.0 + tm * 1.3 * 2.25))) * step(abs(u.y - 0.17), 0.012); c += vec3(1.0, 0.7, 0.3) * v; }
	ALBEDO = c * 1.1;
}
