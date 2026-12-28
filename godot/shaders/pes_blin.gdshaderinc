// The pixel half of fox3DDF_Blin, shared by pes_blin*.gdshader and pes_texanim.gdshader. With PES_ID1 it is fox3DDF_GGX (the metal shading
// model: roughness as it is, METALLIC), with raw_roughness pes3DDF_Boots (pes-re-shaders.md 3.12).
#include "res://shaders/pes_light.gdshaderinc"
#ifdef PES_ID1
#include "res://shaders/pes_mirror.gdshaderinc"
uniform bool baked_mirror = false;  // a scene's object (pes_scene_objects.gd): it mirrors PES's baked probes
#endif

uniform sampler2D Base_Tex_SRGB : source_color, filter_linear_mipmap_anisotropic;
uniform sampler2D NormalMap_Tex_NRM : hint_normal, filter_linear_mipmap;
uniform bool has_NormalMap_Tex_NRM = false;
uniform sampler2D SpecularMap_Tex_LIN : hint_default_black, filter_linear_mipmap;
uniform sampler2D Translucent_Tex_LIN : hint_default_black, filter_linear_mipmap;  // fox3DDF_Blin_Translucent alone
uniform sampler2D MetalnessMap_Tex_LIN : hint_default_black, filter_linear_mipmap;  // GGX
uniform bool raw_roughness = false;
uniform bool alpha_tested = false;
uniform bool fixed_test = false;  // the mesh's flag (pes::FmdlMesh::FIXED_TEST)
uniform float older_alpha_ref = -1.0;  // PES 14 to 17: the .mtl's own alpharef, whose test keeps what lies above it
const float SPECULAR_AA_MAX = 0.30001;

// The _SubNorm techniques (fox3ddf_micro_subnorm.ps, fox3ddf_ggx_subnorm.ps): a fine second normal map, tiled, adds
// its slopes to the first's where its mask allows. The techniques with a layer of their own name the tiling URepeat_SubNorm_UV.
uniform sampler2D SubNormalMap_Tex_NRM : hint_normal, filter_linear_mipmap_anisotropic;
uniform bool has_SubNormalMap_Tex_NRM = false;
uniform sampler2D SubNormalMask_Tex_LIN : hint_default_white, filter_linear_mipmap;
uniform vec4 SubNormal_Blend = vec4(1.0);
uniform vec4 URepeat_UV = vec4(1.0);
uniform vec4 VRepeat_UV = vec4(1.0);
uniform vec4 URepeat_SubNorm_UV = vec4(0.0);  // 0: not named
uniform vec4 VRepeat_SubNorm_UV = vec4(0.0);

// The _MicroRoughness techniques (fox3ddf_micro_subnorm.ps): seen at a slant, past n.v = 0.5 / RoughnessFrequency, the roughness goes
// towards its MinRoughness share.
uniform bool micro_roughness = false;
uniform vec4 MinRoughness = vec4(1.0);
uniform vec4 RoughnessFrequency = vec4(1.0);

#ifdef PES_4MT
// fox3DDF_Blin_4MT (fox3ddf_blin_4mt.ps): the MatParamMap's quarter says which of the four material presets a texel is of.
uniform sampler2D MatParamMap_Tex_LIN : hint_default_black, filter_linear_mipmap;
#endif

#ifdef PES_LAYERED
// The techniques that also read the model's second texture space (CUSTOM0; UV2 belongs to the precomputed light):
// _LayerMul, _LayerSRGBBl, _LayerBl lay a second picture over the first (fox3ddf_*_layer_{mul,sbl,bl}.ps), _NrmUV takes its
// normal map there, _SubTrm a second translucency; _UVScroll moves the first space.
// _MaskUV reads the layer's mask in the third space, CUSTOM0.zw (fox3ddf_ggx_layer_bl_mu.ps: t5 by TEXCOORD v7).
const int LAYER_NONE = 0, LAYER_MULTIPLIED = 1, LAYER_OVER_ENCODED = 2, LAYER_OVER_LINEAR = 3;
uniform int layer_mode = 0;  // LAYER_NONE
uniform sampler2D Layer_Tex_SRGB : filter_linear_mipmap_anisotropic;
uniform sampler2D LayerMask_Tex_LIN : hint_default_white, filter_linear_mipmap;
uniform vec4 UShift_UV = vec4(0.0);
uniform vec4 VShift_UV = vec4(0.0);
uniform bool normal_by_uv1 = false;
uniform sampler2D SubTranslucent_Tex_LIN : hint_default_white, filter_linear_mipmap;
uniform vec4 UV0_Speed_U = vec4(0.0);
uniform vec4 UV0_Speed_V = vec4(0.0);
uniform vec4 Offset = vec4(0.0);
uniform bool mask_by_uv2 = false;
varying vec2 uv1;
varying vec2 uv2;

void vertex() {
	uv1 = CUSTOM0.xy;
	uv2 = CUSTOM0.zw;
	UV += (Offset.x + TIME) * vec2(UV0_Speed_U.x, UV0_Speed_V.x);
}

// The sRGB curve, written out as in fox3ddf_blin_layer_bl.ps.
vec3 pes_encoded(vec3 linear) {
	return mix(linear * 12.92, 1.055 * pow(max(linear, vec3(1e-5)), vec3(1.0 / 2.4)) - 0.055, step(vec3(0.0031308), linear));
}

vec3 pes_layered(vec3 base, vec2 uv) {
	if (layer_mode == LAYER_NONE) {
		return base;
	}
	vec4 layer = texture(Layer_Tex_SRGB, (uv1 + vec2(UShift_UV.x, VShift_UV.x)) * vec2(URepeat_UV.x, VRepeat_UV.x));
	float share = layer.a * texture(LayerMask_Tex_LIN, mask_by_uv2 ? uv2 : uv).r;
	if (layer_mode == LAYER_OVER_LINEAR) {
		return mix(base, srgb_to_linear(layer.rgb), share);
	}
	vec3 encoded = pes_encoded(base);
	return srgb_to_linear(mix(encoded, layer_mode == LAYER_MULTIPLIED ? encoded * layer.rgb : layer.rgb, share));
}
#endif

#ifdef PES_BEHIND_CROWD
const float BEHIND_m = 0.5;  // INF: a sitting man's hip is 0.37 m behind the strip (PES's bone matrices); its lower part goes behind the step, as in PES's picture
void vertex() {
	vec3 eye = (MODELVIEW_MATRIX * vec4(VERTEX, 1.0)).xyz;
	vec4 behind = PROJECTION_MATRIX * vec4(eye + normalize(eye) * BEHIND_m, 1.0);
	POSITION = PROJECTION_MATRIX * vec4(eye, 1.0);
	POSITION.z = behind.z / behind.w * POSITION.w;
}
#endif
#ifdef PES_TWO_SIDED
uniform bool turns_back_normal = false;  // the _NC techniques light a back face by its own side
#endif

void fragment() {
#ifdef PES_TWO_SIDED
	NORMAL = FRONT_FACING || turns_back_normal ? NORMAL : -NORMAL;  // PES keeps the vertex normal on a back face, Godot turns it
#endif
	vec4 base = texture(Base_Tex_SRGB, UV);
	vec2 normal_uv = UV;
	float translucency = texture(Translucent_Tex_LIN, UV).g;
#ifdef PES_LAYERED
	base.rgb = pes_layered(base.rgb, UV);
	normal_uv = normal_by_uv1 ? uv1 : UV;
	translucency *= texture(SubTranslucent_Tex_LIN, uv1).r;
#endif
	ALBEDO = base.rgb;
	if (alpha_tested && (older_alpha_ref >= 0.0 ? base.a <= older_alpha_ref : base.a < (fixed_test ? PES_FIXED_TEST : pes_mesh(FRAGCOORD.xy)))) {
		discard;
	}
	vec4 srm = texture(SpecularMap_Tex_LIN, UV);
	vec3 n = has_NormalMap_Tex_NRM ? pes_normal(texture(NormalMap_Tex_NRM, normal_uv)) : vec3(0.0, 0.0, 1.0);
	float sub_share = texture(SubNormalMask_Tex_LIN, UV).r;
	if (has_SubNormalMap_Tex_NRM) {
		vec2 repeat = URepeat_SubNorm_UV.x > 0.0 ? vec2(URepeat_SubNorm_UV.x, VRepeat_SubNorm_UV.x) : vec2(URepeat_UV.x, VRepeat_UV.x);
		vec2 fine = pes_normal(texture(SubNormalMap_Tex_NRM, UV * repeat)).xy;
		n = normalize(vec3(n.xy + fine * sub_share * SubNormal_Blend.x, n.z));
	}
	vec3 nw = normalize(TANGENT * n.x + BINORMAL * n.y + NORMAL * n.z);
	float s = min(0.5 * (length(dFdx(nw)) + length(dFdy(nw))), SPECULAR_AA_MAX);
	float gloss = srm.g;
	if (micro_roughness) {
		float from = 0.5 / RoughnessFrequency.x;
		gloss = mix(gloss, gloss * MinRoughness.x, clamp((from - dot(nw, VIEW)) / (1.0 - from), 0.0, 1.0));
	}
#ifdef PES_ID1
	ROUGHNESS = sqrt(gloss * gloss + 2.0 * s * s);
#else
	ROUGHNESS = raw_roughness ? gloss : pes_f(sqrt(gloss * gloss + 2.0 * s * s));
#endif
	SPECULAR = pes_specular(srm.r);
	float slot = 0.0;
#ifdef PES_4MT
	slot = min(floor(texture(MatParamMap_Tex_LIN, UV).r * 4.0), 3.0);
#endif
	BACKLIGHT = vec3(round(translucency * 63.0) / 63.0, srm.r, slot);
	METALLIC = texture(MetalnessMap_Tex_LIN, UV).r;
	IRRADIANCE = has_light_map ? pes_map_light(UV2, nw, base.rgb, INV_VIEW_MATRIX) : pes_sky_light(nw, INV_VIEW_MATRIX, VERTEX);
#ifdef PES_ID1
	// ReflectionProbe_ParallaxCorrected.ps: the baked cube along the ray's dominant direction, times the specular map. Godot's
	// own probes leave these meshes out, and it puts the Fresnel and the albedo on RADIANCE as PES's passes do.
	if (baked_mirror && pes_mirrors > 0.0) {
		vec3 n_world = normalize(mat3(INV_VIEW_MATRIX) * nw);
		float a = sqrt(ROUGHNESS);
		vec3 ray = mix(n_world, reflect(-normalize(mat3(INV_VIEW_MATRIX) * VIEW), n_world), (1.0 - a) * (sqrt(1.0 - a) + a));
		RADIANCE = vec4(pes_mirrored((INV_VIEW_MATRIX * vec4(VERTEX, 1.0)).xyz, ray, ROUGHNESS) * srm.r, 1.0);
	}
#endif
	if (has_NormalMap_Tex_NRM) {
		NORMAL_MAP = n * 0.5 + 0.5;
	}
}
