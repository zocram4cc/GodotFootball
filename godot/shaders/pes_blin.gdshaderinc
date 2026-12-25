// The pixel half of fox3DDF_Blin, shared by pes_blin*.gdshader and pes_texanim.gdshader. With PES_ID1 it is fox3DDF_GGX (the metal shading
// model: roughness as it is, metalness raises F0 alone), with raw_roughness pes3DDF_Boots (pes-re-shaders.md 3.12).
#include "res://shaders/pes_light.gdshaderinc"

uniform sampler2D Base_Tex_SRGB : source_color, filter_linear_mipmap_anisotropic;
uniform sampler2D NormalMap_Tex_NRM : hint_normal, filter_linear_mipmap;
uniform bool has_NormalMap_Tex_NRM = false;
uniform sampler2D SpecularMap_Tex_LIN : hint_default_black, filter_linear_mipmap;
uniform sampler2D Translucent_Tex_LIN : hint_default_black, filter_linear_mipmap;  // fox3DDF_Blin_Translucent alone
uniform sampler2D MetalnessMap_Tex_LIN : hint_default_black, filter_linear_mipmap;  // GGX
uniform bool raw_roughness = false;
uniform bool alpha_tested = false;
// ponytail: PES's alpha-test threshold is a runtime constant not yet resolved
// (pes-re-shaders.md 8); 0.5 until it is.
const float ALPHA_TEST = 0.5;
const float SPECULAR_AA_MAX = 0.30001;

void fragment() {
#ifdef PES_TWO_SIDED
	NORMAL = FRONT_FACING ? NORMAL : -NORMAL;  // PES keeps the vertex normal on a back face, Godot turns it
#endif
	vec4 base = texture(Base_Tex_SRGB, UV);
	ALBEDO = base.rgb;
	if (alpha_tested) {
		ALPHA = base.a;
		ALPHA_SCISSOR_THRESHOLD = ALPHA_TEST;
	}
	vec4 srm = texture(SpecularMap_Tex_LIN, UV);
	vec3 n = has_NormalMap_Tex_NRM ? pes_normal(texture(NormalMap_Tex_NRM, UV)) : vec3(0.0, 0.0, 1.0);
	vec3 nw = normalize(TANGENT * n.x + BINORMAL * n.y + NORMAL * n.z);
	float s = min(0.5 * (length(dFdx(nw)) + length(dFdy(nw))), SPECULAR_AA_MAX);
#ifdef PES_ID1
	ROUGHNESS = sqrt(srm.g * srm.g + 2.0 * s * s);
#else
	ROUGHNESS = raw_roughness ? srm.g : pes_f(sqrt(srm.g * srm.g + 2.0 * s * s));
#endif
	SPECULAR = pes_specular(srm.r);
	BACKLIGHT = vec3(round(texture(Translucent_Tex_LIN, UV).g * 63.0) / 63.0, srm.r, texture(MetalnessMap_Tex_LIN, UV).r);
	IRRADIANCE = has_light_map ? pes_map_light(UV2, nw, base.rgb, INV_VIEW_MATRIX) : pes_sky_light(nw, INV_VIEW_MATRIX, VERTEX);
	if (has_NormalMap_Tex_NRM) {
		NORMAL_MAP = n * 0.5 + 0.5;
	}
}
