// PES's paint and lines on the pitch: the fox3DDC_Blin decals (fox3ddf_blin_decal) over pes3DDF_Pitch2020.
//
// The decal pass writes into the grass's G-buffer: albedo, the normal's x and y, roughness, specular scale and metal
// (1 in the shader), each by the colour's alpha. Its blend state (in a captured match's memory: write masks RGB, RG, RGB)
// keeps the grass's shading model, translucency and sheen weight. So a painted pixel is grass whose metal is the
// paint's alpha, and PES's light reads F0 = 0.04 + 0.96 metal for grass too (SSLighting_Sun): the white sheen of paint.
// Godot adds this surface's light by ALPHA over the ground's, so the specular light here is that of the whole pixel
// divided by ALPHA.
shader_type spatial;
render_mode blend_mix, depth_draw_never, cull_disabled;  // the sun's shadow as on the grass under it
#define PES_ID3
#include "res://shaders/pes_light.gdshaderinc"
#include "res://shaders/pes_lamp_shadow.gdshaderinc"
#include "res://shaders/pes_grass_albedo.gdshaderinc"

uniform sampler2D Base_Tex_SRGB : filter_linear_mipmap_anisotropic;      // colour: RGB sRGB, A coverage
uniform sampler2D NormalMap_Tex_NRM : filter_linear_mipmap_anisotropic;
uniform bool has_NormalMap_Tex_NRM = false;
uniform sampler2D SpecularMap_Tex_LIN : hint_default_black, filter_linear_mipmap_anisotropic;  // R spec, G roughness
// The pitch's maps under the paint (pes_model.cpp), for the grass values the painted pixel keeps or mixes with.
uniform sampler2D turf_Base_Tex_SRGB : hint_default_white, filter_linear_mipmap, repeat_disable;         // pitch_alp
uniform sampler2D turf_Base_Tex_2_SRGB : hint_default_white, filter_linear_mipmap, repeat_enable;        // turf_bsm
uniform sampler2D turf_Grain_Tex_LIN : filter_linear_mipmap, repeat_disable;                             // pitch_grain
uniform sampler2D turf_SlopeTable_Tex_LIN : filter_linear, repeat_disable;                               // grass_slopetable
// The pitch material's colours of worn and repaired grass (pes_pitch.gdshader).
uniform vec4 turf_RepairColor = vec4(0.312655, 0.402, 0.0, 1.0);
uniform vec4 turf_WithersParameter0 = vec4(0.78);
uniform vec4 turf_WithersParameter1 = vec4(0.78);
uniform vec4 turf_WithersParameter2 = vec4(0.961);
uniform vec4 turf_WithersParameter3 = vec4(0.098);
uniform vec4 turf_WithersParameter4 = vec4(0.071);
uniform vec4 turf_WithersParameter5 = vec4(0.039);
uniform bool two_sided = false;  // the mesh's flag (pes::FmdlMesh::TWO_SIDED)

const float SPECULAR_AA_MAX = 0.30001;  // PES's specular anti-aliasing clamp (decal asm 104)
const vec2 TURF_SPAN_M = vec2(139.82, 78.91), TILING = vec2(32.0, 24.0);  // as pes_turf3d.gdshader maps the ground
const vec2 TRANSLUCENCY = vec2(0.196, 0.196), ROUGHNESS_OF_TURF = vec2(0.239, 0.761);  // SrmParameter2/5 and 1/4: lin x .x + .y

void fragment() {
	if (!two_sided && !FRONT_FACING) {
		discard;
	}
	vec4 base = texture(Base_Tex_SRGB, UV);
	ALPHA = base.a;

	vec3 n = vec3(0.0, 0.0, 1.0);
	if (has_NormalMap_Tex_NRM) {
		n = pes_normal(texture(NormalMap_Tex_NRM, UV));
		NORMAL_MAP = n * 0.5 + 0.5;
	}
	vec3 nw = normalize(TANGENT * n.x + BINORMAL * n.y + NORMAL * n.z);
	vec4 srm = texture(SpecularMap_Tex_LIN, UV);
	float s = min(0.5 * (length(dFdx(nw)) + length(dFdy(nw))), SPECULAR_AA_MAX);

	// The grass under it, as pes_pitch.gdshader reckons it (its asm 44-96, 164-178).
	vec3 world = (INV_VIEW_MATRIX * vec4(VERTEX, 1.0)).xyz;
	vec2 pitch_uv = world.xz / TURF_SPAN_M + 0.5;
	vec4 turf = texture(turf_Base_Tex_2_SRGB, pitch_uv * TILING);
	float lin = pow(turf.a, 1.0 / 2.2);
	vec3 V = normalize((INV_VIEW_MATRIX * vec4(VIEW, 0.0)).xyz);
	vec4 grain_texel = texture(turf_Grain_Tex_LIN, pitch_uv);
	vec3 grain = normalize(grain_texel.rbg * 2.0 - 1.0);
	vec3 across = normalize(grain.y * grain - vec3(0.0, 1.0, 0.0));
	vec3 slope = texture(turf_SlopeTable_Tex_LIN, 0.5 + 0.5 * vec2(dot(V, grain), dot(V, across))).rgb;
	vec4 pitch = texture(turf_Base_Tex_SRGB, pitch_uv);
	float vlog = log2(max(pitch.r * lin, 1e-30));
	vec2 e = exp2(vlog * vec2(0.1, 1.5));
	float matching = 1.0 - 0.85 * (1.0 - mix(e.x, e.y, clamp(V.y, 0.0, 1.0)));

	ROUGHNESS = mix(lin * ROUGHNESS_OF_TURF.x + ROUGHNESS_OF_TURF.y, pes_f(sqrt(srm.g * srm.g + 2.0 * s * s)), base.a);
	float spec = mix(slope.r * matching * lin, srm.r, base.a);
	// ALPHA of this light is added to the ground's: the whole pixel's specular light is this one's share.
	float share = 1.0 / max(base.a, 1.0 / 255.0);
	SPECULAR = pes_specular_metal(spec * pes_grass_spec() * share, base.a);  // Godot's own reflections
	BACKLIGHT = vec3(clamp(lin * TRANSLUCENCY.x + TRANSLUCENCY.y, 0.0, 1.0), spec * share, base.a);
	// the composition's sheen lies on the painted pixel too: its weight is the grass's
	float sheen = lin * slope.b * mix(e.x, exp2(vlog * 17.094), pow(max(V.y, 1e-5), 0.05));
	float lamps = pes_lamp_light(world.xz);
	vec3 add = pes_grass_sheen(sheen, VIEW_MATRIX) * srgb_to_linear(vec3(lamps));
	pes_sun_extra = pes_grass_sun_extra(add);
	// PES mixes the paint into the grass's albedo as the G-buffer holds it, encoded; Godot mixes this light's ALPHA over
	// the ground's in linear light. So this colour is the one whose linear mix with the grass gives PES's.
	vec3 grass = pes_grass_albedo(turf.rgb, pitch, grain_texel.a, 1.0 - slope.g * matching, turf_RepairColor.rgb,
			vec3(turf_WithersParameter0.x, turf_WithersParameter1.x, turf_WithersParameter2.x),
			vec3(turf_WithersParameter3.x, turf_WithersParameter4.x, turf_WithersParameter5.x), 0.0, 0.0, 1.0);
	vec3 mixed = srgb_to_linear(mix(grass, base.rgb, base.a) * lamps);
	ALBEDO = max(mixed - (1.0 - base.a) * srgb_to_linear(grass * lamps), vec3(0.0)) / max(base.a, 1.0 / 255.0) + add;
	IRRADIANCE = pes_sky_light(nw, INV_VIEW_MATRIX, VERTEX);
}
