shader_type spatial;
render_mode diffuse_burley, specular_schlick_ggx;
uniform sampler2D a : source_color, filter_linear_mipmap_anisotropic, repeat_disable; uniform sampler2D orm : filter_linear_mipmap, repeat_disable;
uniform float burn = 0.0; uniform float flash = 0.0; uniform float inside = 0.0; uniform float ghost = 0.0; uniform vec4 oa[12]; uniform vec2 ob[12]; varying vec3 lp;
void vertex() { lp = VERTEX; }
void fragment() {
	if (ghost > 0.01) { ivec2 p = ivec2(int(FRAGCOORD.x) & 3, int(FRAGCOORD.y) & 3); int b = ((p.x ^ p.y) & 1) * 8 + (p.y & 1) * 4 + (((p.x ^ p.y) >> 1) & 1) * 2 + ((p.y >> 1) & 1); if ((float(b) + 0.5) / 16.0 < ghost) discard; }
	if (inside > 1.5) discard;                                       // from the cockpit: no canopy
	if (inside > 0.5 && lp.z < oa[0].x && lp.z > oa[11].x) {         // and an opening exactly as wide as the cockpit tub
		int i = 0; while (i < 10 && lp.z < oa[i + 1].x) i++;
		float t = clamp((oa[i].x - lp.z) / (oa[i].x - oa[i + 1].x), 0.0, 1.0); vec4 q = mix(oa[i], oa[i + 1], t); vec2 r = mix(ob[i], ob[i + 1], t); float w = abs(lp.x);
		if ((lp.y > q.z && w < q.y && i > 2) || (lp.y <= q.z && lp.y > r.x && w < r.y)) discard;
	}
	vec3 c = texture(a, UV).rgb; float r = texture(orm, UV).g; c *= mix(1.0, 0.22 + 0.2 * fract(sin(dot(floor(lp * 7.0), vec3(12.9, 78.2, 37.7))) * 4375.5), burn);
	ALBEDO = c; ROUGHNESS = r; SPECULAR = mix(0.75, 0.35, smoothstep(0.1, 0.5, r)); METALLIC = 0.0; EMISSION = vec3(1.0, 0.8, 0.5) * flash;
}
