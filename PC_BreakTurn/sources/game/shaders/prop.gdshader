shader_type spatial;
render_mode unshaded, blend_mix, cull_disabled, depth_draw_never, shadows_disabled;
uniform float blades = 3.0; uniform float spin = 0.0; uniform float dark = 0.05; uniform float see = 1.0;
void fragment() {
	vec2 p = UV * 2.0 - 1.0; float r = length(p); if (r > 1.0 || r < 0.12) discard; float a = atan(p.y, p.x) + spin;
	float b = pow(0.5 + 0.5 * cos(a * blades), 5.0); float tip = smoothstep(0.90, 0.92, r) * smoothstep(1.0, 0.985, r);
	ALBEDO = mix(vec3(dark), vec3(0.75, 0.62, 0.15), tip); ALPHA = (0.10 + 0.36 * b) * smoothstep(1.0, 0.95, r) * smoothstep(0.1, 0.3, r) * see + tip * 0.22 * see;
}
