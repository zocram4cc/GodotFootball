// PES pes3DDC_Puddle_GGX: the water on the pitch in the rain. A Deferred_Decal, ported from the install's DXBC
// (PesShaders pes3ddf_puddle_ggx_decal): shading model 1 as fox3DDC_GGX, the normal and the gloss with the mask's alpha as
// weight, the colour with the base texture's alpha, which is 0 everywhere in the packs: the grass keeps its colour.
//
// [DEVIATION 1] A deferred decal mixes the grass's normal and gloss with the water's before the light; here the water's own
// gloss is added with the same weight, and the grass keeps all of its own.
// [DEVIATION 2] The PS's dither coverage is not ported, as in pes_ggx_decal.
// PuddleCurTime's unit is not read from PES: seconds are assumed.
shader_type spatial;
render_mode blend_add, depth_draw_never, shadows_disabled;
#define PES_ID1
#include "res://shaders/pes_light.gdshaderinc"
#include "res://shaders/pes_mirror.gdshaderinc"

uniform sampler2D NormalMap_Tex_NRM : filter_linear_mipmap_anisotropic, repeat_enable;     // t1 (x = R*A, y = G)
uniform sampler2D SubNormalMap_Tex_NRM : filter_linear_mipmap_anisotropic, repeat_enable;  // t5
uniform sampler2D SpecularMap_Tex_LIN : filter_linear_mipmap_anisotropic, repeat_enable;   // t2: R specular, G roughness
uniform sampler2D Mask_Tex_LIN : hint_default_black, filter_linear_mipmap_anisotropic, repeat_enable;  // t4, by the third UV (in UV2)
uniform vec4 PuddleSpeed1U;
uniform vec4 PuddleSpeed1V;
uniform vec4 PuddleSpeed2U;
uniform vec4 PuddleSpeed2V;

const float PUDDLE_METALLIC = 0.01;  // o2.z
const float GRASS_ROUGHNESS = 0.75, GRASS_GLOSS = 0.3;  // provisional: about what the pitch shader gives; the grass under this decal cannot be read here

void fragment() {
	vec3 n = normalize(pes_normal(texture(NormalMap_Tex_NRM, UV + vec2(PuddleSpeed1U.x, PuddleSpeed1V.x) * TIME))
			+ pes_normal(texture(SubNormalMap_Tex_NRM, UV + vec2(PuddleSpeed2U.x, PuddleSpeed2V.x) * TIME)));
	vec4 srm = texture(SpecularMap_Tex_LIN, UV);
	ALBEDO = vec3(0.0);
	// The mask mixes the water's surface into the grass's before any light falls on it: a little water makes the grass a little smoother.
	// Mixing the lit pictures instead would show a faint mirror.
	float water = texture(Mask_Tex_LIN, UV2).a;
	float gloss = mix(GRASS_GLOSS, srm.r, water);
	ALPHA = water;
	ROUGHNESS = mix(GRASS_ROUGHNESS, srm.g, water);
	SPECULAR = gloss;
	BACKLIGHT = vec3(0.0, gloss, 0.0);  // for light(), as in pes_ggx_decal
	METALLIC = PUDDLE_METALLIC;
	NORMAL_MAP = n * 0.5 + 0.5;
	if (pes_mirrors > 0.0) {
		SPECULAR = 0.0;  // not Godot's surroundings as well
		float rough = ROUGHNESS, f0 = 0.04 + 0.96 * PUDDLE_METALLIC;
		vec3 wn = normalize(mat3(INV_VIEW_MATRIX) * normalize(TANGENT * n.x + BINORMAL * n.y + NORMAL * n.z));
		vec3 eye = mat3(INV_VIEW_MATRIX) * VIEW, place = (INV_VIEW_MATRIX * vec4(VERTEX, 1.0)).xyz;
		// RE-APPROX: PES's split-sum table (g_LookupTexture) is not read; Schlick's with the roughness's cap.
		float share = f0 + (max(1.0 - rough, f0) - f0) * pow(1.0 - clamp(dot(wn, eye), 0.0, 1.0), 5.0);
		EMISSION = pes_mirrored(place, reflect(-eye, wn), rough) * share;
	}
}
