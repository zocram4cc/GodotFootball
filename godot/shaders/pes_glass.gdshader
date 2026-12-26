// PES's pes3DFW_Glass3, pes3DFW_Glass2 and the _GlassColor techniques (forward, premultiplied; pes3dfw_glass3.ps, pes3dfw_glass_color.ps): a tint lit by the sun and the sky, and over it the
// surroundings mirrored by Fresnel and the mask. It covers 1 - (1 - a)(1 - F)^2 of what lies behind.
// RE-APPROX: PES reads its reflection probe's cube for both the mirror and the sky's share; here they are Godot's reflection of the same
// probe and the sky matrices, so ReflectionIntensity, the mask's colour and the desaturation of the mirror's lower half do not reach it.
shader_type spatial;
render_mode blend_premul_alpha, depth_draw_always, cull_disabled, shadows_disabled;
#define PES_OWN_LIGHT
#include "res://shaders/pes_light.gdshaderinc"

uniform sampler2D Base_Tex_LIN : hint_default_white, filter_linear_mipmap_anisotropic;  // used as it is, not decoded
uniform sampler2D NormalMap_Tex_NRM : hint_normal, filter_linear_mipmap;
uniform bool has_NormalMap_Tex_NRM = false;
uniform bool normal_by_uv2 = false;  // the _NrmUV techniques
uniform vec4 GlassColor = vec4(1.0);  // the _GlassColor techniques: times the picture and its alpha
uniform vec4 GlassRoughness = vec4(0.0);
uniform vec4 GlassFlatness = vec4(0.0);  // 1: the mesh's own normal
uniform bool mirrors = true;             // a stadium's glass does not: PES's cube is there in the shader but adds nothing on any of the three panes compared
uniform bool two_sided = false;          // the mesh's flag (pes::FmdlMesh::TWO_SIDED)

void fragment() {
	if (!two_sided && !FRONT_FACING) {
		discard;
	}
	vec4 base = texture(Base_Tex_LIN, UV) * GlassColor;
	vec3 n = has_NormalMap_Tex_NRM ? pes_normal(texture(NormalMap_Tex_NRM, normal_by_uv2 ? UV2 : UV)) : vec3(0.0, 0.0, 1.0);
	n = normalize(mix(normalize(TANGENT * n.x + BINORMAL * n.y + NORMAL * n.z), NORMAL, GlassFlatness.x));
	float nv = clamp(dot(n, VIEW), 0.0, 1.0);
	float fresnel = 0.04 + 0.96 * exp2((-5.55472994 * nv - 6.98316002) * nv);
	ALBEDO = base.rgb * base.a;
	ALPHA = 1.0 - (1.0 - base.a) * (1.0 - fresnel) * (1.0 - fresnel);
	NORMAL = n;
	ROUGHNESS = GlassRoughness.x;
	SPECULAR = mirrors ? 0.5 : 0.0;  // F0 0.04
	METALLIC = 0.0;
	BACKLIGHT = vec3(base.a, exp2(12.0 - 11.0 * GlassRoughness.x), 0.0);  // for light()
	IRRADIANCE = pes_sky_light(n, INV_VIEW_MATRIX, VERTEX);
}

void light() {
	float facing = clamp(dot(NORMAL, LIGHT), 0.0, 1.0) * ATTENUATION;
	DIFFUSE_LIGHT += LIGHT_COLOR * facing;
	SPECULAR_LIGHT += min(LIGHT_COLOR * facing * pow(clamp(dot(NORMAL, normalize(LIGHT + VIEW)), 0.0, 1.0), BACKLIGHT.g) * BACKLIGHT.r, vec3(1e4));
}
