// PES pes3DDF_Hair2 (fox_hair_mat, fox_head_shell_mat) and pes3DDF_Hair2_NrmUV (fox_hair_transfer_mat: beards), per
// docs/re/pes-re-shaders.md 3.7. Hair2: optional recolour (HairColor.w == 0; the engine sets HairColor from the appearance record).
// Hair2_NrmUV: the strand gives the shape alone, its colour is the face's texture at UV1, no recolour. Both: rim luma boost, highlight
// cube reflected in the normal-mapped normal. Hair takes no SSS blur (only skin's material preset does, 2.4); its translucency TRM.g is
// light()'s T.
//
// Coverage. PES draws hair twice: into the G-buffer where a' = max(a * 157/255, a >= 250/255) passes 0.7 x an 8x8 Bayer pattern
// (cb0[0].w taken as 1), then pes3ddf_hair2_HairReconstruction lays the hair's own colour, smoothed over the neighbours, on the gaps by
// a'^0.75. What stays of the pattern is its mean, which is what is blended here.
// Two passes of ours: pes_hair.gdshader draws what is nearly covered solid, so that strands hide each other by depth, and
// pes_hair_blend.gdshader (HAIR_BLEND) blends the rest over it.
// HAIR_DECAL, pes3DDC_Hair2 (pes3ddf_hair2_decal.ps: the hair painted on the scalp): the same colour, laid on the skin by the picture's
// alpha, read no coarser than mip 5; what the Bayer pattern cuts (alpha under 0.7 x its cell) is again taken by its mean.
// ponytail: the reconstruction's 5x5 blur of the lit hair is not drawn; needs a copy of the lit picture.
#include "res://shaders/pes_light.gdshaderinc"

uniform sampler2D Base_Tex_SRGB : filter_linear_mipmap;
uniform sampler2D Base_Tex_2_SRGB : filter_linear_mipmap;  // Hair2_NrmUV
uniform bool has_Base_Tex_2_SRGB = false;
uniform sampler2D NormalMap_Tex_NRM : hint_normal, filter_linear_mipmap;
uniform bool has_NormalMap_Tex_NRM = false;
uniform sampler2D SpecularMap_Tex_LIN : hint_default_black, filter_linear_mipmap;
uniform sampler2D Translucent_Tex_LIN : hint_default_black, filter_linear_mipmap;
uniform samplerCube CubeMap_Tex_LIN : filter_linear_mipmap;
uniform bool has_CubeMap_Tex_LIN = false;
uniform vec4 HairColor = vec4(1.0);
uniform vec4 HairColor_Screen = vec4(0.0);
uniform vec4 HairColor_Multiply = vec4(1.0);
uniform vec4 SpecularCubeScale = vec4(0.0);
uniform vec4 AlbedoCubeScale = vec4(0.0);

uniform bool two_sided = false;  // the mesh's flag (pes::FmdlMesh::TWO_SIDED)

const float DITHER_SPAN = 0.7;           // hair2.ps: the Bayer pattern's reach
const float RECONSTRUCTION_POWER = 0.75;  // hair2_HairReconstruction.ps
const float SOLID_COVERAGE = 0.75;        // ours: from here on a strand hides what is behind it

float hair_coverage(float a) {
	float tested = max(a * 157.0 / 255.0, step(250.0 / 255.0, a));
	float drawn = min(tested / DITHER_SPAN, 1.0);
	return drawn + (1.0 - drawn) * pow(tested, RECONSTRUCTION_POWER);
}

void fragment() {
	if (!two_sided && !FRONT_FACING) {
		discard;
	}
#ifdef HAIR_DECAL
	vec4 base = textureLod(Base_Tex_SRGB, UV, min(textureQueryLod(Base_Tex_SRGB, UV).y, 5.0));
	ALPHA = base.a * min(base.a / DITHER_SPAN, 1.0);
#else
	vec4 base = texture(Base_Tex_SRGB, UV);
	float coverage = hair_coverage(base.a);
#ifdef HAIR_BLEND
	if (coverage >= SOLID_COVERAGE) {
		discard;
	}
	ALPHA = coverage;
#else
	if (coverage < SOLID_COVERAGE) {
		discard;
	}
#endif
#endif
	if (has_Base_Tex_2_SRGB) {
		base.rgb = texture(Base_Tex_2_SRGB, UV2).rgb;
	} else if (HairColor.w == 0.0) {  // recolour (edit hair): screen, overlay, multiply
		vec3 c = base.rgb + HairColor_Screen.rgb - base.rgb * HairColor_Screen.rgb;
		vec3 lo = 2.0 * c * HairColor.rgb, hi = 1.0 - 2.0 * (1.0 - c) * (1.0 - HairColor.rgb);
		base.rgb = mix(lo, hi, step(0.5, c)) * HairColor_Multiply.rgb;
	}
	vec4 srm = texture(SpecularMap_Tex_LIN, UV);
	NORMAL = FRONT_FACING ? NORMAL : -NORMAL;  // PES keeps the vertex normal on a back face, Godot turns it
	vec3 n = NORMAL;
	if (has_NormalMap_Tex_NRM) {
		vec3 nt = pes_normal(texture(NormalMap_Tex_NRM, UV));
		n = normalize(TANGENT * nt.x + BINORMAL * nt.y + NORMAL * nt.z);
		NORMAL_MAP = nt * 0.5 + 0.5;
	}
	float cube = 0.0;
	if (has_CubeMap_Tex_LIN) {
		vec3 r = (INV_VIEW_MATRIX * vec4(reflect(-VIEW, n), 0.0)).xyz;
		cube = texture(CubeMap_Tex_LIN, r).r * srm.r * (FRONT_FACING ? 1.0 : 0.0);
	}
	// lumaBoost = YUV -> RGB of (1.5·Y, U, V): base + 0.5·Y in every channel.
	float y = dot(base.rgb, vec3(0.299, 0.587, 0.114));
	ALBEDO = srgb_to_linear(clamp(mix(base.rgb, base.rgb + 0.5 * y, pow(1.0 - clamp(dot(n, VIEW), 0.0, 1.0), 4.0) * srm.r)
			+ cube * AlbedoCubeScale.x, 0.0, 1.0));
	ROUGHNESS = pes_f(srm.g);
	float spec = cube * AlbedoCubeScale.x * srm.r * SpecularCubeScale.x;
	SPECULAR = pes_specular(spec);
	BACKLIGHT = vec3(round(texture(Translucent_Tex_LIN, UV).g * 63.0) / 63.0, spec, 0.0);
	IRRADIANCE = pes_sky_light(n, INV_VIEW_MATRIX, VERTEX);
}
