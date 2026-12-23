// PES fox3DFW_Constant[SRGB]_NDR[_Solid]: unlit; the base texture is the colour. Its pixel shader (fox3dfw_constant_ndr.ps) takes no
// exposure, unlike every lit one: "normal dynamic range". The SRGB kind decodes its texture, the other takes it as it is.
global uniform float pes_unlit_scale;  // undoes the exposure of the post chain
uniform sampler2D Base_Tex_SRGB : source_color, filter_linear_mipmap_anisotropic;
uniform sampler2D Base_Tex_LIN : filter_linear_mipmap_anisotropic;
uniform bool has_Base_Tex_LIN = false;
uniform bool alpha_tested = false;
// ponytail: PES's alpha-test threshold is unresolved (pes-re-shaders.md 8); 0.5 as pes_blin.
const float ALPHA_TEST = 0.5;

void fragment() {
	vec4 base = has_Base_Tex_LIN ? texture(Base_Tex_LIN, UV) : texture(Base_Tex_SRGB, UV);
	ALBEDO = base.rgb * pes_unlit_scale;
#ifdef CONSTANT_BLEND
	ALPHA = base.a;
#else
	if (alpha_tested) {
		ALPHA = base.a;
		ALPHA_SCISSOR_THRESHOLD = ALPHA_TEST;
	}
#endif
}
