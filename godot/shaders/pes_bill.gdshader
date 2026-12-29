// PES's hoardings, pes3DFW_Constant_SRGB_Bill (pes3dfw_const_srgb_bill.ps): the picture, decoded, times the board's light and the lamps' grid.
// The grid counts twice, and is the opacity too: between the lamps the lit panel behind shows (the mesh is a blended one, premultiplied).
// The advertising ring and the stadium's screens are boards of the same kind; what a screen shows is PES's order (pes_screens.gd).
// As PES does (0x141A27CC0, 0x1419B2CC0): the rig's modelIntensityBillNormal, modelIntensityAd, modelIntensityTvBox (the large screens) and
// modelIntensityTvLine (the long ones) take the place of the model's SelfColorIntensity.
// The pictures follow bill_anime.json on a clock of frame time, as in PES (0x141AA65E0): one stands, leaves by scrolling, the next stands.
shader_type spatial;
render_mode unshaded, blend_premul_alpha, depth_draw_never;
#include "res://shaders/pes_common.gdshaderinc"
global uniform vec4 pes_board_intensity;
const int HOARDING = 0, RING = 1, SCREEN = 2;
uniform int board = 0;  // HOARDING, RING or SCREEN
uniform int screen = -1;  // which of PES's four screen pictures the stadium binds this material to; -1: none
uniform sampler2D screen_picture : hint_default_black, filter_linear, repeat_disable;  // sRGB as drawn
const int MOST_PICTURES = 16;  // PesModelBuilder's kMostPictures
uniform sampler2D pictures[MOST_PICTURES] : source_color, filter_linear_mipmap_anisotropic, repeat_enable;
uniform int picture_count = 1;
uniform float stands_s = 1.0;
uniform float leaves_s = 0.0;
uniform float leaves_by = 0.0;  // in pictures, downwards in the texture (scrollType 0, 0x141AA5380)
uniform sampler2D Led_Mask_Tex_LIN : hint_default_white, filter_linear_mipmap;
uniform vec4 SelfColor = vec4(1.0);
uniform vec4 MaskRepeatParam = vec4(1.0);

void fragment() {
	float turn_s = stands_s + leaves_s, turn = floor(TIME / turn_s), leaving_s = TIME - turn * turn_s - stands_s;
	vec2 at = UV + vec2(0.0, leaving_s > 0.0 ? leaves_by * leaving_s / leaves_s : 0.0);
	float lamps = texture(Led_Mask_Tex_LIN, UV2 * MaskRepeatParam.x, 0.65).g;  // PES's own mip bias
	vec3 picture = board == SCREEN ? srgb_to_linear(texture(screen_picture, UV).rgb) : texture(pictures[int(turn) % picture_count], at).rgb;
	int light = board == SCREEN && screen >= 2 ? SCREEN + 1 : board;
	ALBEDO = picture * SelfColor.rgb * pes_board_intensity[light] * lamps * lamps;
	ALPHA = lamps;
}
