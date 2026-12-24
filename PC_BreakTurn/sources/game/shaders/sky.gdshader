shader_type sky;
uniform vec3 top : source_color; uniform vec3 mid : source_color; uniform vec3 hor : source_color; uniform vec3 sun : source_color; uniform vec3 sdir; uniform float cirrus = 0.5; uniform sampler2D noise : repeat_enable, filter_linear_mipmap;
void sky() {
	vec3 d = EYEDIR; float y = d.y; vec3 c = mix(hor, mid, smoothstep(0.0, 0.22, y)); c = mix(c, top, smoothstep(0.15, 0.85, y));
	float s = max(dot(d, normalize(sdir)), 0.0); c += sun * (pow(s, 6.0) * 0.18 + pow(s, 60.0) * 0.22 + pow(s, 900.0) * 0.5);
	if (y > 0.02) {
		vec2 p = d.xz / (y + 0.14); float n = texture(noise, p * vec2(0.045, 0.16) + 0.3).b * 0.55 + texture(noise, p * vec2(0.17, 0.42)).b * 0.3 + texture(noise, p * vec2(0.6, 1.1)).b * 0.15;
		float k = smoothstep(0.5, 0.78, n) * cirrus * smoothstep(0.02, 0.3, y); c = mix(c, mix(hor, vec3(1.0), 0.6) + sun * s * 0.25, k);
	}
	if (!AT_CUBEMAP_PASS) c += sun * smoothstep(0.99988, 0.99995, s) * 9.0;
	c = mix(c, hor, smoothstep(0.02, -0.03, y)); COLOR = c;
}
