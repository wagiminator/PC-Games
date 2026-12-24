shader_type canvas_item;
// photograph as printed in a newspaper
void fragment() { vec3 c = texture(TEXTURE, UV).rgb; float l = dot(c, vec3(0.3, 0.59, 0.11)); l = smoothstep(0.02, 0.62, pow(l, 0.8)); vec2 p = mat2(vec2(0.707, 0.707), vec2(-0.707, 0.707)) * FRAGCOORD.xy * 1.5; float d = (sin(p.x) * sin(p.y)) * 0.13; l = clamp(l + d * (1.0 - abs(l * 2.0 - 1.0)), 0.0, 1.0); vec2 q = UV - 0.5; l *= 1.0 - dot(q, q) * 0.5; COLOR = vec4(mix(vec3(0.11, 0.09, 0.08), vec3(0.93, 0.88, 0.76), l), 1.0); }
