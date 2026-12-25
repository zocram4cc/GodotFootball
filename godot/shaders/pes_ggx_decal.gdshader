// PES fox3DDC_GGX: the pitch line paint (line_alp_dds1). The technique is a
// Deferred_Decal (ShaderAssignList: fox3DDC_GGX -> fox3ddf_ggx_decal). Ported from
// the install's DXBC, read instruction by instruction (fox3ddf_ggx_decal.ps.asm).
// docs/re/pes-re-pitch-grass.md section 4 describes the Blin decal and does not
// apply to this technique.
//
// PES writes the decal with weight base.a and shading model 1 (GGX): the diffuse
// keeps the albedo, the specular is GGX with F0 = 0.04 + 0.96 * metalness
// (pes-re-shaders.md 2.3).
//
// [DEVIATION 1] The PS's dither coverage (t15 and cb0[0].w, both open in
// pes-re-shaders.md 8.1) is not ported: the decal is its alpha blend alone.
// [DEVIATION 2] PES's Fresnel LUT (g_lut1) is not found, so F is Schlick.
// light() cannot read SPECULAR in Godot 4.7, so GB2.y travels in BACKLIGHT.r.
shader_type spatial;
render_mode blend_mix, depth_draw_never, shadows_disabled;
#define PES_ID1
#include "res://shaders/pes_light.gdshaderinc"

uniform sampler2D Base_Tex_SRGB : filter_linear_mipmap_anisotropic;      // line_alp: RGB sRGB, A coverage
uniform sampler2D NormalMap_Tex_NRM : filter_linear_mipmap_anisotropic;  // line_nrm (x = R*A, y = G)
uniform bool has_NormalMap_Tex_NRM = false;
uniform sampler2D SpecularMap_Tex_LIN : hint_default_black, filter_linear_mipmap_anisotropic;  // line_srm: R spec, G roughness
uniform sampler2D MetalnessMap_Tex_LIN : hint_default_black, filter_linear_mipmap_anisotropic;  // line_mtl: R metalness

// PES's specular anti-aliasing clamp (asm 104: min(..., 0.30001)).
const float SPECULAR_AA_MAX = 0.30001;


// pes3DDC_Adjust_*: the share of the colour in the mix (cb4[1].x; pes3ddc_adjust_111.ps). NormalBlendRate and SpeRgmBlendRate, the shares of
// the normal and the gloss, would need PES's G-buffer: here all three go by the colour's.
uniform vec4 AlbedoBlendRate = vec4(1.0);

void fragment() {
	vec4 base = texture(Base_Tex_SRGB, UV);
	ALBEDO = srgb_to_linear(base.rgb);
	ALPHA = base.a * AlbedoBlendRate.x;  // decal weight: GB0.a = GB2.w = base.a (asm 34, 81-82)

	vec3 n = vec3(0.0, 0.0, 1.0);
	if (has_NormalMap_Tex_NRM) {
		n = pes_normal(texture(NormalMap_Tex_NRM, UV));
	}
	vec3 nw = normalize(TANGENT * n.x + BINORMAL * n.y + NORMAL * n.z);
	vec4 srm = texture(SpecularMap_Tex_LIN, UV);
	// Specular anti-aliasing on the normal's screen-space change (asm 97-111).
	float s = min(0.5 * (length(dFdx(nw)) + length(dFdy(nw))), SPECULAR_AA_MAX);
	ROUGHNESS = sqrt(srm.g * srm.g + 2.0 * s * s);  // GB2.x: no f() remap on GGX (asm 111)
	SPECULAR = srm.r;                                 // GB2.y (asm 110), Godot's own ambient
	BACKLIGHT = vec3(0.0, srm.r, 0.0);                // GB2.y for light()
	IRRADIANCE = pes_sky_light(nw, INV_VIEW_MATRIX, VERTEX);
	METALLIC = texture(MetalnessMap_Tex_LIN, UV).r;   // GB2.z (asm 112-113)
	if (has_NormalMap_Tex_NRM) {
		NORMAL_MAP = n * 0.5 + 0.5;
	}
}
