shader_type spatial;
render_mode diffuse_lambert, specular_schlick_ggx;
// one grid per level, moved with the camera; heights come from a texture
uniform sampler2D hmap : filter_linear, repeat_disable;
uniform sampler2D fields : source_color, filter_linear_mipmap_anisotropic, repeat_enable;      // 6 km of farmland, repeats
uniform sampler2D ctl : filter_linear_mipmap, repeat_disable;      // r forest, g distance to the next road, b village, a near the coast / ice
uniform int kind = 0;      // 0 coast, 1 fjord, 2 winter
uniform sampler2D detail : filter_linear_mipmap, repeat_enable;
uniform float cell = 16.0;
uniform float ext = 768.0;
uniform vec3 eye;
uniform float sea = 1.0;
uniform float snow = 0.0;
const float S = 24000.0;
vec3 K(float r, float g, float b) { return pow(vec3(r, g, b) / 255.0, vec3(2.2)); }
varying vec3 wp;
vec2 uvw(vec2 p) { vec2 u = p / S + 0.5; return 1.0 - abs(mod(u, 2.0) - 1.0); }      // mirrored beyond the border
float hh(vec2 p) { return textureLod(hmap, uvw(p), 0.0).r; }
void vertex() {
	vec3 w = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	vec2 d = abs(w.xz - eye.xz); float k = smoothstep(0.72, 0.94, max(d.x, d.y) / ext);
	vec2 g = w.xz / cell; w.xz -= fract(g * 0.5) * 2.0 * cell * k;
	float h = hh(w.xz); if (sea > 0.5 && h < 0.0) h = h * 5.0 - 8.0 * smoothstep(0.0, -2.5, h);
	w.y = h; wp = w; VERTEX = (inverse(MODEL_MATRIX) * vec4(w, 1.0)).xyz;
}
void fragment() {
	float e = 12.0; vec2 p = wp.xz;
	vec3 n = normalize(vec3(hh(p - vec2(e, 0.0)) - hh(p + vec2(e, 0.0)), 2.0 * e, hh(p - vec2(0.0, e)) - hh(p + vec2(0.0, e))));
	vec2 u = uvw(p); vec4 k0 = texture(ctl, u); float h = wp.y; float land = smoothstep(0.0, 3.0, h) + (1.0 - sea);
	float slope = length(n.xz) / max(n.y, 0.05); float mid = (texture(detail, p.yx / 2300.0).b - 0.5) * 2.4, big = (texture(detail, p / 9100.0).b - 0.5) * 2.4, fine = (texture(detail, p / 330.0).b - 0.5) * 2.4;
	float forest = smoothstep(0.30, 0.62, k0.r + fine * 0.10), vil = k0.b, rock = smoothstep(0.5, 0.9, slope + mid * 0.1); vec3 c;
	if (kind == 1) {
		c = mix(K(94.0, 112.0, 60.0) * (1.0 + mid * 0.6 + fine * 0.25), K(128.0, 124.0, 84.0) * (1.0 + mid * 0.6), smoothstep(350.0, 800.0, h + 90.0 * mid));
		vec3 ro = K(108.0, 106.0, 104.0) * max(0.2, 1.0 + fine * 0.8 + mid * 0.4 + 0.30 * sin(h / 17.0 + mid * 5.0));
		c = mix(c, ro, max(smoothstep(0.58, 0.92, slope + mid * 0.20 + fine * 0.10), smoothstep(900.0, 1250.0, h) * 0.8));
		c = mix(c, K(236.0, 241.0, 248.0), smoothstep(760.0, 1080.0, h + 170.0 * mid + 90.0 * fine) * smoothstep(1.25, 0.7, slope + 0.25 * mid + 0.15 * fine));
		c = mix(c, K(58.0, 80.0, 52.0) * (1.0 + fine * 0.6), forest); c = mix(c, K(112.0, 118.0, 78.0), vil * 0.5); c = mix(c, K(120.0, 114.0, 102.0), smoothstep(7.0, 2.0, h) * land);
	} else {
		c = texture(fields, p / 6000.0).rgb;
		if (kind == 0) {
			c *= 0.80 * (1.0 + big * 0.45) * mix(vec3(0.94, 1.0, 0.98), vec3(1.12, 1.0, 0.80), clamp(0.5 + mid * 0.9, 0.0, 1.0));      // no two squares look alike
			vec3 g = K(100.0, 130.0, 66.0) * (1.0 + mid * 0.45 + fine * 0.25); float dc = k0.a * 900.0; c = mix(c, g, max(smoothstep(700.0, 0.0, dc) * 0.95, smoothstep(0.16, 0.3, slope)));
			c = mix(c, K(64.0, 90.0, 44.0) * (1.0 + fine * 0.6), forest); c = mix(c, K(118.0, 122.0, 84.0) * (1.0 + fine * 0.3), vil * 0.5);
			c = mix(c, K(232.0, 230.0, 220.0) * (1.0 + fine * 0.2 - 0.09 * sin(h / 5.0 + mid * 3.0)), smoothstep(0.42, 0.85, slope) * smoothstep(420.0, 120.0, dc) * land); c = mix(c, K(206.0, 192.0, 154.0), smoothstep(7.0, 2.0, h) * land);
		} else {
			c *= 1.0 + big * 0.12; c = mix(c, K(112.0, 122.0, 116.0) * (1.0 + fine * 0.5), forest); c = mix(c, K(196.0, 196.0, 196.0), vil * 0.5);
			c = mix(c, K(168.0, 190.0, 204.0) * (1.0 + fine * 0.35), smoothstep(0.3, 0.7, k0.a)); c = mix(c, K(120.0, 118.0, 118.0), smoothstep(0.45, 0.8, slope));
		}
	}
	float rw = k0.g * 64.0; float px = fwidth(p.x) + fwidth(p.y); float ww = kind == 1 ? 4.0 : 6.0; float rd = smoothstep(ww + 2.5 + px * 0.7, ww - 2.5 - px * 0.2, rw) * clamp(ww * 3.0 / max(px, 0.1), 0.35, 1.0) * 0.85;
	c = mix(c, kind == 0 ? K(188.0, 178.0, 152.0) : kind == 1 ? K(150.0, 144.0, 130.0) : K(136.0, 132.0, 126.0), rd);
	float ho = (hh(p + vec2(95.0, 0.0)) + hh(p - vec2(95.0, 0.0)) + hh(p + vec2(0.0, 95.0)) + hh(p - vec2(0.0, 95.0))) * 0.25 - hh(p); c *= 1.0 - clamp(ho / (kind == 1 ? 55.0 : kind == 0 ? 8.0 : 12.0), -1.0, 1.0) * 0.28;      // hollows darker, ridges lighter
	vec3 k = vec3(forest, rock, vil);
	float dist = length(wp - eye);
	vec3 d1 = texture(detail, p / 61.0).rgb, d2 = texture(detail, p / 233.0).rgb, d3 = texture(detail, p / 13.0).rgb;
	float dr = mix(d1.b, texture(detail, vec2(p.x + p.y, wp.y * 1.7) / 71.0).b, 0.6);
	float g = mix(d1.r * 0.6 + d2.r * 0.4, mix(d3.r, d1.r, 0.5), smoothstep(700.0, 60.0, dist));
	float f = mix(texture(detail, p / 150.0).g, texture(detail, p / 420.0).g, smoothstep(900.0, 5000.0, dist));
	float m = mix(mix(g, dr, k.g), f, k.r);
	float amt = mix(1.0, 0.45, smoothstep(1500.0, 9000.0, dist));
	c *= 1.0 + (m - 0.5) * mix(mix(0.75, 1.0, k.g), 1.7, k.r) * amt;
	ALBEDO = c * mix(1.0, 0.80, snow); ROUGHNESS = mix(0.95, 0.75, snow); SPECULAR = 0.25;
	NORMAL = normalize((VIEW_MATRIX * vec4(n, 0.0)).xyz);
}
