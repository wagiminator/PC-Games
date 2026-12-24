shader_type spatial;
render_mode unshaded, blend_mix, cull_disabled, depth_draw_never, shadows_disabled;
uniform sampler2D tex : source_color, filter_linear_mipmap, repeat_disable; uniform float t = 0.0; uniform float rot = 0.0;
void vertex() { MODELVIEW_MATRIX = VIEW_MATRIX * mat4(INV_VIEW_MATRIX[0], INV_VIEW_MATRIX[1], INV_VIEW_MATRIX[2], MODEL_MATRIX[3]); }
vec4 fr(float i, vec2 u) { return texture(tex, (u + vec2(mod(i, 4.0), floor(i / 4.0))) * 0.25); }
void fragment() {
	vec2 p = UV - 0.5; p = vec2(p.x * cos(rot) - p.y * sin(rot), p.x * sin(rot) + p.y * cos(rot)) + 0.5; if (min(p.x, p.y) < 0.0 || max(p.x, p.y) > 1.0) discard;
	float f = pow(t, 0.72) * 15.0; float i = floor(f); vec4 c = mix(fr(i, p), fr(min(i + 1.0, 15.0), p), fract(f)); float hot = smoothstep(0.55, 0.0, t) * smoothstep(0.25, 0.8, c.r);
	ALBEDO = c.rgb * (1.0 + hot * 1.6); ALPHA = c.a;
}
