shader_type spatial;
render_mode unshaded, cull_disabled;
uniform float roll = 0.0; uniform float pitch = 0.0; uniform float light = 1.0;
void fragment() {
	vec2 p = UV * 2.0 - 1.0; if (length(p) > 0.9) discard; vec2 r = vec2(p.x * cos(roll) - p.y * sin(roll), p.x * sin(roll) + p.y * cos(roll)); float y = r.y + pitch;
	vec3 c = y < 0.0 ? vec3(0.20, 0.36, 0.50) : vec3(0.17, 0.12, 0.08); c = mix(c, vec3(0.9), smoothstep(0.035, 0.015, abs(y)));
	float l = abs(fract(y * 4.0 + 0.5) - 0.5); if (abs(r.x) < 0.22 && abs(y) > 0.06) c = mix(c, vec3(0.75), smoothstep(0.1, 0.04, l));
	if (abs(p.y) < 0.03 && abs(p.x) > 0.15 && abs(p.x) < 0.55) c = vec3(1.0, 0.75, 0.2); if (length(p) < 0.05) c = vec3(1.0, 0.75, 0.2);
	ALBEDO = c * light;
}
