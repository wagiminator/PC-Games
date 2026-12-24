shader_type spatial;
uniform sampler2D a : source_color, filter_linear_mipmap; uniform sampler2D n : hint_normal, filter_linear_mipmap; uniform sampler2D orm : filter_linear_mipmap;
uniform vec4 tint = vec4(1.0); uniform float soot = 0.0; uniform float custard = 0.0; uniform float zap = 0.0; uniform float stink = 0.0; uniform float head = 1.2; uniform vec4 rim = vec4(0.0);
varying float hy;
void vertex() { hy = VERTEX.y; }
void fragment() {
	vec3 c = texture(a, UV).rgb * tint.rgb * 1.12; vec3 o = texture(orm, UV).rgb; float w = sin(UV.x * 40.0) * 0.05 + sin(UV.y * 57.0) * 0.05;
	float s = soot * smoothstep(head - 0.55, head - 0.05, hy + w); c = mix(c, vec3(0.035, 0.03, 0.035), s * 0.93);
	float k = custard * smoothstep(head - 0.22, head - 0.12, hy + w * 1.6); c = mix(c, vec3(1.0, 0.78, 0.22), k);
	c = mix(c, vec3(0.45, 0.62, 0.15), stink * 0.45);
	ALBEDO = c; ROUGHNESS = mix(clamp(o.g, 0.35, 1.0), 0.25, k); NORMAL_MAP = texture(n, UV).rgb; NORMAL_MAP_DEPTH = 0.7;
	float f = pow(1.0 - clamp(dot(NORMAL, VIEW), 0.0, 1.0), 2.5); EMISSION = rim.rgb * f * rim.a + zap * mix(vec3(0.2, 0.5, 1.0), vec3(1.0), f) * step(0.5, fract(TIME * 14.0)) * 1.5;
}
