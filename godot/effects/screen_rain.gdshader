shader_type spatial;
// MultiUvScrollScreen: PES's Primitive_ScreenMultiUV over the whole screen. Two pictures of rain, each scrolled by speed_uv per second and repeated
// wrap_rate times; of the two PES colours only the alphas count. PES draws it into the exposed picture, so the exposure is taken out here.
render_mode unshaded, blend_premul_alpha, cull_disabled, depth_test_disabled, depth_draw_never;

global uniform float pes_exposure;
uniform sampler2D rain_0 : source_color, filter_linear_mipmap, repeat_enable;
uniform sampler2D rain_1 : source_color, filter_linear_mipmap, repeat_enable;
uniform vec4 speed_uv;  // of the first, of the second
uniform vec4 wrap_rate;
uniform vec2 alphas;

const float LEAST_ALPHA = 0.001;
const float MOST_LIGHT = 0.25;

void vertex() {
	POSITION = vec4(VERTEX.xy, 1.0, 1.0);
}

void fragment() {
	vec4 a = texture(rain_0, UV * wrap_rate.xy + fract(speed_uv.xy * TIME));
	vec4 b = texture(rain_1, UV * wrap_rate.zw + fract(speed_uv.zw * TIME));
	a.a *= alphas.x;
	b.a *= alphas.y;
	float alpha = mix(b.a, 1.0, a.a);
	if (alpha < LEAST_ALPHA) {
		discard;
	}
	ALBEDO = min(mix(a.rgb, b.rgb, b.a) * alpha, vec3(MOST_LIGHT)) / pes_exposure;
	ALPHA = alpha;
}
