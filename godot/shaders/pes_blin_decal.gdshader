// PES fox3DDC_Blin: the pitch_scratch re-turf patch (fox3ddf_blin_decal, a
// Deferred_Decal). Blin family, shading model 0. Ported from
// docs/re/pes-re-pitch-grass.md section 4 (fox3ddf_blin_decal.ps.asm): the albedo
// is unmodified, the decal weight is base.a, roughness is f(sqrt(srm.g^2 + sigma^2)),
// specular is srm.r. The light is pes_ggx_decal.gdshader's without metalness: the sun is set for a light() without 1/pi
// (pes_lighting.cpp), as the pitch and the grass under the paint have it.
//
// [DEVIATION 1] As pes_ggx_decal.gdshader: the dither coverage is open
// (pes-re-shaders.md 8.1), so the decal is its alpha blend alone.
shader_type spatial;
render_mode blend_mix, depth_draw_never, shadows_disabled;
#include "res://shaders/pes_common.gdshaderinc"

uniform sampler2D Base_Tex_SRGB : filter_linear_mipmap_anisotropic;      // scratch colour: RGB sRGB, A coverage
uniform sampler2D NormalMap_Tex_NRM : filter_linear_mipmap_anisotropic;  // scratch normal
uniform bool has_NormalMap_Tex_NRM = false;
uniform sampler2D SpecularMap_Tex_LIN : hint_default_black, filter_linear_mipmap_anisotropic;  // R spec, G roughness

// PES's specular anti-aliasing clamp (asm 104: min(..., 0.30001)).
const float SPECULAR_AA_MAX = 0.30001;
const float DIELECTRIC_F0 = 0.04;

vec3 srgb_to_linear(vec3 c) {
	return mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), step(0.04045, c));
}

void fragment() {
	vec4 base = texture(Base_Tex_SRGB, UV);
	ALBEDO = srgb_to_linear(base.rgb);
	ALPHA = base.a;  // decal weight: GB2.w = base.a (report 4, line 422)

	vec3 n = vec3(0.0, 0.0, 1.0);
	if (has_NormalMap_Tex_NRM) {
		n = pes_normal(texture(NormalMap_Tex_NRM, UV));
	}
	vec3 nw = normalize(TANGENT * n.x + BINORMAL * n.y + NORMAL * n.z);
	vec4 srm = texture(SpecularMap_Tex_LIN, UV);
	float s = min(0.5 * (length(dFdx(nw)) + length(dFdy(nw))), SPECULAR_AA_MAX);
	ROUGHNESS = pes_f(sqrt(srm.g * srm.g + 2.0 * s * s));
	SPECULAR = pes_specular(srm.r);
	BACKLIGHT = vec3(srm.r, 0.0, 0.0);  // for light(), which cannot read SPECULAR
	if (has_NormalMap_Tex_NRM) {
		NORMAL_MAP = n * 0.5 + 0.5;
	}
}

void light() {
	float NdotL = clamp(dot(NORMAL, LIGHT), 0.0, 1.0);
	float NdotV = clamp(dot(NORMAL, VIEW), 0.0, 1.0);
	vec3 H = normalize(LIGHT + VIEW);
	float NdotH = clamp(dot(NORMAL, H), 0.0, 1.0);
	DIFFUSE_LIGHT = NdotL * LIGHT_COLOR * ATTENUATION;

	float r = max(ROUGHNESS, 0.02);
	float a = r * r;
	float a2 = a * a;
	float D = a2 / pow(NdotH * NdotH * (a2 - 1.0) + 1.0, 2.0);
	float k = a * 0.5;
	float vis = 1.0 / ((NdotL * (1.0 - k) + k) * (NdotV * (1.0 - k) + k));
	float F = DIELECTRIC_F0 + (1.0 - DIELECTRIC_F0) * pow(1.0 - clamp(dot(H, LIGHT), 0.0, 1.0), 5.0);
	SPECULAR_LIGHT = min(LIGHT_COLOR * F * D * vis * NdotL * 0.25 * BACKLIGHT.r * ATTENUATION, vec3(1e4));
}
