shader_type spatial;
render_mode unshaded, blend_mix, depth_draw_never, cull_disabled, shadows_disabled, skip_vertex_transform, fog_disabled;
uniform sampler2D tex : source_color, filter_linear_mipmap, repeat_disable;
uniform vec3 lit : source_color = vec3(1.0); uniform vec3 shade : source_color = vec3(0.6, 0.68, 0.78); uniform vec3 hor : source_color; uniform float thick = 1.0;
varying flat vec4 cu; varying float dist;
void vertex() {
	cu = INSTANCE_CUSTOM; float sx = length(MODEL_MATRIX[0].xyz), sy = length(MODEL_MATRIX[1].xyz); vec3 c = MODEL_MATRIX[3].xyz; vec3 e = INV_VIEW_MATRIX[3].xyz; vec3 f = normalize(e - c);
	vec3 r = normalize(cross(vec3(0.0, 1.0, 0.0), f)); vec3 u = normalize(mix(cross(f, r), vec3(0.0, 1.0, 0.0), 0.35)); vec3 w = c + r * VERTEX.x * sx * (cu.y > 0.5 ? -1.0 : 1.0) + u * VERTEX.y * sy; dist = length(e - w);
	VERTEX = w; POSITION = PROJECTION_MATRIX * VIEW_MATRIX * vec4(w, 1.0); VERTEX = (VIEW_MATRIX * vec4(w, 1.0)).xyz;
	float i = floor(cu.x * 5.99); UV = (UV * 0.98 + 0.01 + vec2(mod(i, 3.0), floor(i / 3.0))) / vec2(3.0, 2.0);
}
void fragment() {
	vec4 t = texture(tex, UV); float l = clamp((t.r - 0.12) / 0.75, 0.0, 1.0) * cu.z; vec3 c = mix(shade, lit, l);
	ALBEDO = mix(c, hor, smoothstep(5000.0, 15000.0, dist) * 0.8); ALPHA = t.a * thick * smoothstep(15.0, 160.0, dist) * smoothstep(17000.0, 12000.0, dist);
}
