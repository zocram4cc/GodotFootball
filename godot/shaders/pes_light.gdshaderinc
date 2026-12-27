// PES's lighting for every deferred material (docs/ports/pes-port-Lighting.md): SSLighting_Sun_NoShadow's direct light and
// SH_SphereMap's sky light. DeferredRendering adds them up as albedo * diffuse + specular; no term has a 1/pi.
//
// A shader that includes this writes in fragment():
//   IRRADIANCE = pes_sky_light(shading normal in view space, INV_VIEW_MATRIX, VERTEX);
//   BACKLIGHT = vec3(translucency T, specular scale GB2.y, 0.0);  // light() cannot read SPECULAR; PES_ID3: .b = metal GB2.z
// PES_ID3 (turf) and PES_ID1 (metal) before the include choose PES's shading model; the default is 0, by material preset.
#include "res://shaders/pes_common.gdshaderinc"

// cb7: the sky's irradiance, one quadratic form a channel, set by PesLighting.
global uniform mat4 pes_ambient_r;
global uniform mat4 pes_ambient_g;
global uniform mat4 pes_ambient_b;

// The material's preset in material_params.fmtt (MatParamIndex_0), set by the builder; preset 0 until then.
uniform float preset_f0 = 0.0392157;             // A.x
uniform vec4 preset_tint = vec4(1.0, 1.0, 1.0, 0.0);  // B: specular tint, wrap weight
#ifdef PES_4MT
uniform float preset_f0s[4];  // MatParamIndex_0..3
uniform vec4 preset_tints[4];
#endif

// The probes of a stadium with precomputed light (EnlightenPPPI, docs/re/pes-re-stadium-light.md): PES's own textures. The grid names the
// brick of 3 x 3 x 3 probes around a place and its size; a brick's texel holds the light and which way it comes from, a texture a channel.
global uniform float pes_probe_cell;  // metres of the grid's finest cell; 0: this stadium has none
global uniform sampler3D pes_probe_grid;
global uniform sampler3D pes_probe_r;
global uniform sampler3D pes_probe_g;
global uniform sampler3D pes_probe_b;
const float PROBE_GRID = 64.0, PROBE_LEVELS = 7.0, PROBE_BRICKS = 32.0;
// The pitch lies at height 0, where two bricks meet: rounding put it now in the one above, now in the one below the ground, picture by picture. So the light is
// asked for a little off the surface. Ours, and far above the rounding; how PES keeps clear of it is not known.
const float PROBE_LIFT_M = 0.01;

float pes_probe_channel(vec4 probe, vec3 n) {
	float along = length(probe.yzw);
	if (along == 0.0) return probe.x;
	float r = along / probe.x, even = (1.0 - r) / (1.0 + r);
	float turned = pow(max(0.5 * dot(n, probe.yzw / along) + 0.5, 1e-5), 1.0 + 2.0 * r) * (2.0 + 2.0 * r);
	return probe.x * mix(turned, 1.0, even);
}

// What the sky and all around give a surface of that normal at a place, both in view space.
vec4 pes_sky_light(vec3 view_normal, mat4 inv_view, vec3 view_place) {
	vec3 n = normalize(mat3(inv_view) * view_normal);
	if (pes_probe_cell > 0.0) {
		vec3 cell = ((inv_view * vec4(view_place, 1.0)).xyz + n * PROBE_LIFT_M) / pes_probe_cell, at = cell / PROBE_GRID;
		float level = floor(max(log2(4.0 * max(max(abs(at.x), abs(at.y)), abs(at.z))), 0.0));
		if (level < PROBE_LEVELS) {
			vec3 texel = floor(fract(at / exp2(level)) * PROBE_GRID);
			vec4 brick = round(texelFetch(pes_probe_grid, ivec3(texel + vec3(0.0, 0.0, level * PROBE_GRID)), 0) * 255.0);
			if (brick.a > 0.0) {
				vec3 where = (brick.xyz + fract(cell / brick.a) * (2.0 / 3.0) + 1.0 / 6.0) / PROBE_BRICKS;
				return vec4(max(vec3(pes_probe_channel(textureLod(pes_probe_r, where, 0.0), n), pes_probe_channel(textureLod(pes_probe_g, where, 0.0), n),
						pes_probe_channel(textureLod(pes_probe_b, where, 0.0), n)), 0.0), 1.0);
			}
		}
	}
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

#if defined(PES_ID3)
#include "res://shaders/pes_grass_sheen.gdshaderinc"
#endif

#ifndef PES_OWN_LIGHT
// PES's Fresnel is a table (g_lut1) that is not found; Schlick stands in for it.
void light() {
	float T = BACKLIGHT.r;
#if defined(PES_ID3)
	float f0 = 0.04 + 0.96 * BACKLIGHT.b;  // GB2.z: 0 on grass, the paint's alpha where a decal lies on it
	vec4 tint = vec4(0.9, 1.0, 0.8, 1.0);
#elif defined(PES_ID1)
	// DR_VolFog_TppTonemap puts the picture together: metal has no colour of its own (Godot takes 1 - METALLIC of the diffuse light too), and its
	// reflections take the picture's, less towards the rim.
	float f0 = 0.04 + 0.96 * METALLIC;
	float rim = pow(1.0 - clamp(dot(NORMAL, VIEW), 0.0, 1.0), 4.0);
	vec4 tint = vec4(mix(vec3(1.0), ALBEDO, METALLIC * (1.0 - rim)), 0.0);
	T = 0.0;
#elif defined(PES_4MT)
	int slot = int(BACKLIGHT.b + 0.5);
	float f0 = preset_f0s[slot];
	vec4 tint = preset_tints[slot];
#else
	float f0 = preset_f0;
	vec4 tint = preset_tint;
#endif
	float NdotL = dot(NORMAL, LIGHT);
	float sNdotL = clamp(NdotL, 0.0, 1.0);
	float NdotV = clamp(dot(NORMAL, VIEW), 0.0, 1.0);
	vec3 H = normalize(LIGHT + VIEW);
	float NdotH = clamp(dot(NORMAL, H), 0.0, 1.0);
	vec3 diffuse = clamp(max(NdotL + T * (1.0 - NdotL * NdotL), tint.w * T), 0.0, 1.0) * LIGHT_COLOR * ATTENUATION;
	DIFFUSE_LIGHT += diffuse;
	float spec_share = 1.0;
#if defined(PES_ID3)
	// In a match with a sun the grass's sheen and specular light follow the sun's shadow (pes_grass_sheen.gdshaderinc).
	// Godot shows fragment() no shadow, so it sets both as in the shade and the sun's light adds the rest.
	if (pes_sun_travel.w > 0.5) {
		spec_share = SHEEN_SHADOW_SPEC;
		if (LIGHT_IS_DIRECTIONAL) {
			spec_share = mix(SHEEN_SHADOW_SPEC, SHEEN_SUN_SPEC, ATTENUATION);
			// shortcut: the sheen's share of the sky's light stays as in the shade (the sky's is added outside light()).
			DIFFUSE_LIGHT += diffuse * ATTENUATION * pes_sun_extra / max(ALBEDO, vec3(1e-4));
		}
	}
#endif

	float r = max(ROUGHNESS, 0.02);
	float a = r * r;
	float a2 = a * a;
	float D = a2 / pow(NdotH * NdotH * (a2 - 1.0) + 1.0, 2.0);
	float k = a * 0.5;
	float vis = 1.0 / ((sNdotL * (1.0 - k) + k) * (NdotV * (1.0 - k) + k));
	float F = f0 + (1.0 - f0) * pow(1.0 - clamp(dot(H, LIGHT), 0.0, 1.0), 5.0);
	SPECULAR_LIGHT += min(LIGHT_COLOR * F * D * vis * sNdotL * 0.25 * BACKLIGHT.g * spec_share * tint.rgb * ATTENUATION, vec3(1e4));
}
#endif
