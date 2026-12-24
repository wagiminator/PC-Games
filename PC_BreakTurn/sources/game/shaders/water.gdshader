shader_type spatial;
render_mode specular_schlick_ggx;
uniform sampler2D hmap : filter_linear, repeat_disable;
uniform sampler2D wave : filter_linear_mipmap, repeat_enable;
uniform vec3 eye;
uniform vec3 deep : source_color = vec3(0.03, 0.11, 0.17);
uniform vec3 shal : source_color = vec3(0.10, 0.34, 0.36);
uniform vec3 skyc : source_color = vec3(0.55, 0.68, 0.8);
uniform vec3 beach : source_color = vec3(0.45, 0.43, 0.36);
varying vec3 wp;
const float S = 24000.0;
vec2 uvw(vec2 p) { vec2 u = p / S + 0.5; return 1.0 - abs(mod(u, 2.0) - 1.0); }
void vertex() { wp = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz; }
void fragment() {
	vec2 p = wp.xz; float t = TIME; float dist = length(wp - eye);
	vec3 a = texture(wave, p / 90.0 + vec2(t * 0.012, t * 0.007)).rgb, b = texture(wave, p / 370.0 - vec2(t * 0.004, -t * 0.005)).rgb, c = texture(wave, p / 1500.0 + vec2(-t * 0.001, t * 0.0012)).rgb;
	float near = smoothstep(2500.0, 200.0, dist);
	vec2 n2 = (a.rg - 0.5) * 0.5 * near + (b.rg - 0.5) * 0.45 * smoothstep(9000.0, 1500.0, dist) + (c.rg - 0.5) * 0.25;
	vec3 n = normalize(vec3(n2.x * 0.8, 1.0, n2.y * 0.8)); vec3 v = normalize(eye - wp);
	float h = texture(hmap, uvw(p)).r; float sh = smoothstep(-26.0, -1.0, h);
	float fr = 0.03 + 0.97 * pow(1.0 - clamp(dot(n, v), 0.0, 1.0), 5.0);
	vec3 col = mix(deep, shal, sh * 0.85); col *= 0.85 + 0.35 * c.b;
	float foam = smoothstep(-2.6, -0.2, h + (a.b - 0.5) * 2.6) * 0.6 * mix(0.25, 1.0, smoothstep(5000.0, 900.0, dist)) * smoothstep(1.2, 0.1, h) + smoothstep(0.66, 0.8, a.b * 0.5 + b.b * 0.5) * 0.35 * near;
	ALBEDO = mix(mix(col, skyc, fr * 0.72), vec3(0.9, 0.94, 0.95), clamp(foam, 0.0, 1.0));
	float dry = smoothstep(0.2, 0.9, h); ALBEDO = mix(ALBEDO, beach, dry);      // the coarse far ground leaves gaps along the shore: they look like beach
	ROUGHNESS = mix(0.16, 0.34, smoothstep(300.0, 6000.0, dist)); SPECULAR = 0.55; ROUGHNESS = mix(ROUGHNESS, 1.0, dry); SPECULAR *= 1.0 - dry; n = normalize(mix(n, vec3(0.0, 1.0, 0.0), dry)); METALLIC = 0.0;
	NORMAL = normalize((VIEW_MATRIX * vec4(n, 0.0)).xyz);
}
