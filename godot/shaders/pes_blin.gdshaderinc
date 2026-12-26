// The pixel half of fox3DDF_Blin, shared by pes_blin*.gdshader and pes_texanim.gdshader. With PES_ID1 it is fox3DDF_GGX (the metal shading
// model: roughness as it is, METALLIC), with raw_roughness pes3DDF_Boots (pes-re-shaders.md 3.12).
#include "res://shaders/pes_light.gdshaderinc"

uniform sampler2D Base_Tex_SRGB : source_color, filter_linear_mipmap_anisotropic;
uniform sampler2D NormalMap_Tex_NRM : hint_normal, filter_linear_mipmap;
uniform bool has_NormalMap_Tex_NRM = false;
uniform sampler2D SpecularMap_Tex_LIN : hint_default_black, filter_linear_mipmap;
uniform sampler2D Translucent_Tex_LIN : hint_default_black, filter_linear_mipmap;  // fox3DDF_Blin_Translucent alone
uniform sampler2D MetalnessMap_Tex_LIN : hint_default_black, filter_linear_mipmap;  // GGX
uniform bool raw_roughness = false;
uniform bool alpha_tested = false;
const float SPECULAR_AA_MAX = 0.30001;

#ifdef PES_LAYERED
// The techniques that also read the model's second texture space (CUSTOM0; UV2 belongs to the precomputed light):
// _LayerMul, _LayerSRGBBl, _LayerBl lay a second picture over the first (fox3ddf_*_layer_{mul,sbl,bl}.ps), _NrmUV takes its
// normal map there, _SubTrm a second translucency; _UVScroll moves the first space.
// [DEVIATION] _MaskUV reads the layer's mask in a third space, which is not parsed: it takes the first here.
const int LAYER_NONE = 0, LAYER_MULTIPLIED = 1, LAYER_OVER_ENCODED = 2, LAYER_OVER_LINEAR = 3;
uniform int layer_mode = 0;  // LAYER_NONE
uniform sampler2D Layer_Tex_SRGB : filter_linear_mipmap_anisotropic;
uniform sampler2D LayerMask_Tex_LIN : hint_default_white, filter_linear_mipmap;
uniform vec4 URepeat_UV = vec4(1.0);
uniform vec4 VRepeat_UV = vec4(1.0);
uniform vec4 UShift_UV = vec4(0.0);
uniform vec4 VShift_UV = vec4(0.0);
uniform bool normal_by_uv1 = false;
uniform sampler2D SubTranslucent_Tex_LIN : hint_default_white, filter_linear_mipmap;
uniform vec4 UV0_Speed_U = vec4(0.0);
uniform vec4 UV0_Speed_V = vec4(0.0);
uniform vec4 Offset = vec4(0.0);
varying vec2 uv1;

void vertex() {
	uv1 = CUSTOM0.xy;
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
	float share = layer.a * texture(LayerMask_Tex_LIN, uv).r;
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
	if (alpha_tested && base.a < pes_mesh(FRAGCOORD.xy)) {
		discard;
	}
	vec4 srm = texture(SpecularMap_Tex_LIN, UV);
	vec3 n = has_NormalMap_Tex_NRM ? pes_normal(texture(NormalMap_Tex_NRM, normal_uv)) : vec3(0.0, 0.0, 1.0);
	vec3 nw = normalize(TANGENT * n.x + BINORMAL * n.y + NORMAL * n.z);
	float s = min(0.5 * (length(dFdx(nw)) + length(dFdy(nw))), SPECULAR_AA_MAX);
#ifdef PES_ID1
	ROUGHNESS = sqrt(srm.g * srm.g + 2.0 * s * s);
#else
	ROUGHNESS = raw_roughness ? srm.g : pes_f(sqrt(srm.g * srm.g + 2.0 * s * s));
#endif
	SPECULAR = pes_specular(srm.r);
	BACKLIGHT = vec3(round(translucency * 63.0) / 63.0, srm.r, 0.0);
	METALLIC = texture(MetalnessMap_Tex_LIN, UV).r;
	IRRADIANCE = has_light_map ? pes_map_light(UV2, nw, base.rgb, INV_VIEW_MATRIX) : pes_sky_light(nw, INV_VIEW_MATRIX, VERTEX);
	if (has_NormalMap_Tex_NRM) {
		NORMAL_MAP = n * 0.5 + 0.5;
	}
}
