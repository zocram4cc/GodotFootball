shader_type spatial;
// RainDemo's quads: PES's Primitive_Forward, upright and turned to the camera. As the screen's rain it is drawn into the exposed picture.
render_mode unshaded, blend_premul_alpha, cull_disabled, depth_draw_never;

global uniform float pes_exposure;
uniform sampler2D rain : source_color, filter_linear_mipmap;
uniform vec4 tint;

void vertex() {
	vec3 to_eye = CAMERA_POSITION_WORLD - MODEL_MATRIX[3].xyz;
	vec3 side = normalize(cross(vec3(0.0, 1.0, 0.0), to_eye));
	MODELVIEW_MATRIX = VIEW_MATRIX * mat4(vec4(side, 0.0), vec4(0.0, 1.0, 0.0, 0.0), vec4(cross(side, vec3(0.0, 1.0, 0.0)), 0.0), MODEL_MATRIX[3]);
}

void fragment() {
	vec4 c = texture(rain, UV) * tint;
	ALBEDO = c.rgb * c.rgb * c.a / pes_exposure;
	ALPHA = c.a;
}
