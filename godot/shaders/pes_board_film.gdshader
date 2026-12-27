// PES's hoardings that show a film, pes3DFW_Constant_SRGB_Movie (pes3dfw_const_srgb_movie.ps): the film's colours, video's own, times the lamps' grid while
// they are still encoded, then decoded, times the board's light. From 50 m on the grid is a mean value. Fog left out, as on every board.
// As PES does (0x141A27CC0): the rig's modelIntensityBillMovie takes the place of the model's SelfColorIntensity, as with pes_bill.gdshader.
shader_type spatial;
render_mode unshaded, blend_premul_alpha, depth_draw_never;
#include "res://shaders/pes_common.gdshaderinc"
global uniform float pes_film_intensity;
uniform sampler2D film_y : hint_default_black, filter_linear, repeat_enable;  // PesBoardFilm's three pictures
uniform sampler2D film_u : hint_default_black, filter_linear, repeat_enable;
uniform sampler2D film_v : hint_default_black, filter_linear, repeat_enable;
uniform sampler2D Led_Mask_Tex_LIN : hint_default_white, filter_linear_mipmap;
uniform vec4 SelfColor = vec4(1.0);
uniform vec4 MaskRepeatParam = vec4(1.0);

void fragment() {
	const float LAMP_BIAS = 0.65, FAR_LAMPS = 0.55, NEARNESS = 0.02;
	float y = 1.164 * (texture(film_y, UV).r - 16.0 / 255.0), u = texture(film_u, UV).r - 128.0 / 255.0, v = texture(film_v, UV).r - 128.0 / 255.0;
	vec3 picture = vec3(y + 1.596 * v, y - 0.392 * u - 0.813 * v, y + 2.017 * u);
	float lamps = texture(Led_Mask_Tex_LIN, UV2 * MaskRepeatParam.x, LAMP_BIAS).g;
	lamps = mix(lamps, FAR_LAMPS, clamp(-VERTEX.z * NEARNESS, 0.0, 1.0));
	ALBEDO = srgb_to_linear(max(picture * lamps, 0.0)) * SelfColor.rgb * pes_film_intensity;
	ALPHA = lamps * SelfColor.a;
}
