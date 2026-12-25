// PES's lighting for every deferred material (docs/ports/pes-port-Lighting.md): SSLighting_Sun_NoShadow's direct light and
// SH_SphereMap's sky light. DeferredRendering adds them up as albedo * diffuse + specular; no term has a 1/pi.
//
// A shader that includes this writes in fragment():
//   IRRADIANCE = pes_sky_light(shading normal in view space, INV_VIEW_MATRIX);
//   BACKLIGHT = vec3(translucency T, specular scale GB2.y, 0.0);  // light() cannot read SPECULAR
// PES_ID3 (turf) and PES_ID1 (metal) before the include choose PES's shading model; the default is 0, by material preset.
#include "res://shaders/pes_common.gdshaderinc"

// cb7: the sky's irradiance, one quadratic form a channel, set by PesLighting.
global uniform mat4 pes_ambient_r;
global uniform mat4 pes_ambient_g;
global uniform mat4 pes_ambient_b;

// The material's preset in material_params.fmtt (MatParamIndex_0), set by the builder; preset 0 until then.
uniform float preset_f0 = 0.0392157;             // A.x
uniform vec4 preset_tint = vec4(1.0, 1.0, 1.0, 0.0);  // B: specular tint, wrap weight

vec4 pes_sky_light(vec3 view_normal, mat4 inv_view) {
	vec3 n = normalize(mat3(inv_view) * view_normal);
	vec4 v = vec4(-n.x, -n.z, n.y, 1.0);  // SH_SphereMap asm 10-14
	return vec4(max(vec3(dot(v, pes_ambient_r * v), dot(v, pes_ambient_g * v), dot(v, pes_ambient_b * v)), 0.0), 1.0);
}

// A stadium's precomputed light in place of the sky's (docs/re/pes-re-stadium-light.md, fox3ddf_ggx_en): `at` is the point's place on it.
uniform bool has_light_map = false;
uniform sampler2D light_map : filter_linear, repeat_disable;
uniform sampler2D light_direction : filter_linear, repeat_disable;
uniform sampler2D light_normal : filter_linear, repeat_disable;

float pes_light_share(float c) {
	float h = 0.5 * (c + 1.0), h3 = h * h * h;
	return (2.0 * h3 - h3 * h) * 3.33333325 - 1.0;
}

vec4 pes_map_light(vec2 at, vec3 view_normal, vec3 albedo, mat4 inv_view) {
	vec3 n = normalize(mat3(inv_view) * view_normal);
	vec3 face = normalize(texture(light_normal, at).xyz * 2.0 - 1.0);
	vec3 from = normalize(texture(light_direction, at).xyz * 2.0 - 1.0);
	float k = min(dot(face, from), 0.0) + 1.0;
	float ratio = (1.0 + k * pes_light_share(dot(n, from))) / (1.0 + k * pes_light_share(dot(face, from)));
	float away = 0.5 - 0.5 * dot(face, n);
	return vec4(texture(light_map, at).rgb * (ratio * (1.0 - away) + albedo * away), 1.0);
}

#ifndef PES_OWN_LIGHT
// PES's Fresnel is a table (g_lut1) that is not found; Schlick stands in for it.
void light() {
	float T = BACKLIGHT.r;
#if defined(PES_ID3)
	float f0 = 0.04;
	vec4 tint = vec4(0.9, 1.0, 0.8, 1.0);
#elif defined(PES_ID1)
	float f0 = 0.04 + 0.96 * max(METALLIC, BACKLIGHT.b);  // BACKLIGHT.b: metalness that leaves the albedo alone, as PES does
	vec4 tint = vec4(1.0, 1.0, 1.0, 0.0);
	T = 0.0;
#else
	float f0 = preset_f0;
	vec4 tint = preset_tint;
#endif
	float NdotL = dot(NORMAL, LIGHT);
	float sNdotL = clamp(NdotL, 0.0, 1.0);
	float NdotV = clamp(dot(NORMAL, VIEW), 0.0, 1.0);
	vec3 H = normalize(LIGHT + VIEW);
	float NdotH = clamp(dot(NORMAL, H), 0.0, 1.0);
	DIFFUSE_LIGHT += clamp(max(NdotL + T * (1.0 - NdotL * NdotL), tint.w * T), 0.0, 1.0) * LIGHT_COLOR * ATTENUATION;

	float r = max(ROUGHNESS, 0.02);
	float a = r * r;
	float a2 = a * a;
	float D = a2 / pow(NdotH * NdotH * (a2 - 1.0) + 1.0, 2.0);
	float k = a * 0.5;
	float vis = 1.0 / ((sNdotL * (1.0 - k) + k) * (NdotV * (1.0 - k) + k));
	float F = f0 + (1.0 - f0) * pow(1.0 - clamp(dot(H, LIGHT), 0.0, 1.0), 5.0);
	SPECULAR_LIGHT += min(LIGHT_COLOR * F * D * vis * sNdotL * 0.25 * BACKLIGHT.g * tint.rgb * ATTENUATION, vec3(1e4));
}
#endif
