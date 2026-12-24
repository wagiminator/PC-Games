shader_type spatial;
render_mode unshaded, blend_add, cull_disabled, depth_draw_never, shadows_disabled, skip_vertex_transform, fog_disabled;
varying vec4 cu; varying vec2 q;
void vertex() {      // quad stretched along its z axis, turned to the camera
	vec3 c = MODEL_MATRIX[3].xyz, ax = MODEL_MATRIX[2].xyz; vec3 e = INV_VIEW_MATRIX[3].xyz; float d = length(e - c); vec3 s = normalize(cross(ax, e - c)); cu = INSTANCE_CUSTOM; q = VERTEX.xy * 2.0;
	float w = max(length(MODEL_MATRIX[0].xyz), d * 0.0016); vec3 wv = c + ax * VERTEX.y + s * VERTEX.x * w; VERTEX = (VIEW_MATRIX * vec4(wv, 1.0)).xyz; NORMAL = vec3(0.0, 0.0, 1.0);
}
void fragment() { float g = exp(-q.x * q.x * 5.0) * smoothstep(-1.0, 0.7, q.y) * smoothstep(1.0, 0.85, q.y); ALBEDO = cu.rgb * g * 3.0 + vec3(1.0) * pow(g, 4.0) * 1.5; ALPHA = 1.0; }
