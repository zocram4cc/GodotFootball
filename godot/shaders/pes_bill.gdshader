// PES's hoardings, pes3DFW_Constant_SRGB_Bill (pes3dfw_const_srgb_bill.ps): the picture, decoded, times the board's light and the lamps' grid.
// INF: the rig's modelIntensityBillNormal takes the place of the model's SelfColorIntensity. Pictures do not change yet (bill_anime.json).
shader_type spatial;
render_mode unshaded;
global uniform float pes_bill_intensity;
uniform sampler2D Base_Tex_SRGB_1 : source_color, filter_linear_mipmap_anisotropic;
uniform sampler2D Led_Mask_Tex_LIN : hint_default_white, filter_linear_mipmap;
uniform vec4 SelfColor = vec4(1.0);
uniform vec4 MaskRepeatParam = vec4(1.0);

void fragment() {
	ALBEDO = texture(Base_Tex_SRGB_1, UV).rgb * SelfColor.rgb * pes_bill_intensity * texture(Led_Mask_Tex_LIN, UV2 * MaskRepeatParam.x).g;
}
