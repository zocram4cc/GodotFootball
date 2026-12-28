// PES fox3DDC_Blin: the pitch_scratch re-turf patch and the eyelashes (fox3ddf_blin_decal, a
// Deferred_Decal). Blin family, shading model 0. Ported from
// docs/re/pes-re-pitch-grass.md section 4 (fox3ddf_blin_decal.ps.asm): the albedo
// is unmodified, the decal weight is base.a, roughness is f(sqrt(srm.g^2 + sigma^2)),
// specular is srm.r. The light is pes_light.gdshaderinc: the sun is set for a light() without 1/pi
// (pes_lighting.cpp), as the pitch and the grass under the paint have it.
//
// [DEVIATION 1] As pes_ggx_decal.gdshader: the dither coverage is open
// (pes-re-shaders.md 8.1), so the decal is its alpha blend alone.
shader_type spatial;
render_mode blend_mix, depth_draw_never, shadows_disabled, cull_disabled;
#include "res://shaders/pes_light.gdshaderinc"

uniform sampler2D Base_Tex_SRGB : filter_linear_mipmap_anisotropic;      // scratch colour: RGB sRGB, A coverage
uniform sampler2D NormalMap_Tex_NRM : filter_linear_mipmap_anisotropic;  // scratch normal
uniform bool has_NormalMap_Tex_NRM = false;
uniform sampler2D SpecularMap_Tex_LIN : hint_default_black, filter_linear_mipmap_anisotropic;  // R spec, G roughness

// PES's specular anti-aliasing clamp (asm 104: min(..., 0.30001)).
const float SPECULAR_AA_MAX = 0.30001;
uniform bool two_sided = false;  // the mesh's flag (pes::FmdlMesh::TWO_SIDED)


// pes3DDC_Adjust_*: the share of the colour in the mix (cb4[1].x; pes3ddc_adjust_111.ps). NormalBlendRate and SpeRgmBlendRate, the shares of
// the normal and the gloss, would need PES's G-buffer: here all three go by the colour's.
uniform vec4 AlbedoBlendRate = vec4(1.0);

void fragment() {
	if (!two_sided && !FRONT_FACING) {
		discard;
	}
	vec4 base = texture(Base_Tex_SRGB, UV);
	if (pes_older_cut(base.a)) {
		discard;
	}
	ALBEDO = srgb_to_linear(base.rgb);
	ALPHA = base.a * AlbedoBlendRate.x;  // decal weight: GB2.w = base.a (report 4, line 422)

	vec3 n = vec3(0.0, 0.0, 1.0);
	if (has_NormalMap_Tex_NRM) {
		n = pes_normal(texture(NormalMap_Tex_NRM, UV));
	}
	vec3 nw = normalize(TANGENT * n.x + BINORMAL * n.y + NORMAL * n.z);
	vec4 srm = texture(SpecularMap_Tex_LIN, UV);
	float s = min(0.5 * (length(dFdx(nw)) + length(dFdy(nw))), SPECULAR_AA_MAX);
	ROUGHNESS = pes_f(sqrt(srm.g * srm.g + 2.0 * s * s));
	SPECULAR = pes_specular(srm.r);
	BACKLIGHT = vec3(0.0, srm.r, 0.0);  // for light()
	IRRADIANCE = pes_sky_light(nw, INV_VIEW_MATRIX, VERTEX);
	if (has_NormalMap_Tex_NRM) {
		NORMAL_MAP = n * 0.5 + 0.5;
	}
}
