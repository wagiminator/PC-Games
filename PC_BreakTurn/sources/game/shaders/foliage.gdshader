shader_type spatial;
render_mode diffuse_lambert, specular_disabled;
uniform float fade0 = 1200.0; uniform float fade1 = 1700.0; varying vec3 col;
void vertex() {      // trees sink into the ground at the edge of the drawn area
	float d = distance(MODEL_MATRIX[3].xyz, INV_VIEW_MATRIX[3].xyz); VERTEX.y -= smoothstep(fade0, fade1, d) * 14.0; col = COLOR.rgb;
}
void fragment() { ALBEDO = col; ROUGHNESS = 1.0; }
