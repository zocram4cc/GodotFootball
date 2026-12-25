// PES's fox3DFW_Lambert (forward, premultiplied; fox3dfw_lambert.ps): the picture in the light of the sun, the lamps and the sky, no gloss.
// RE-APPROX: the sky's share is cb3[7] + cb3[2] * n.y in PES, here the sky matrices every other surface takes.
shader_type spatial;
render_mode blend_mix, depth_draw_never, cull_disabled, shadows_disabled;
#define PES_OWN_LIGHT
#include "res://shaders/pes_light.gdshaderinc"

uniform sampler2D Base_Tex_SRGB : hint_default_white, filter_linear_mipmap_anisotropic;
uniform sampler2D NormalMap_Tex_NRM : hint_normal, filter_linear_mipmap;
uniform bool has_NormalMap_Tex_NRM = false;
uniform bool two_sided = false;  // the mesh's flag (pes::FmdlMesh::TWO_SIDED)

void fragment() {
	if (!two_sided && !FRONT_FACING) {
		discard;
	}
	vec4 base = texture(Base_Tex_SRGB, UV);
	vec3 n = has_NormalMap_Tex_NRM ? pes_normal(texture(NormalMap_Tex_NRM, UV)) : vec3(0.0, 0.0, 1.0);
	n = normalize(TANGENT * n.x + BINORMAL * n.y + NORMAL * n.z);
	ALBEDO = srgb_to_linear(base.rgb);
	ALPHA = base.a;
	NORMAL = n;
	ROUGHNESS = 1.0;
	SPECULAR = 0.0;
	IRRADIANCE = pes_sky_light(n, INV_VIEW_MATRIX, VERTEX);
}

void light() {
	DIFFUSE_LIGHT += LIGHT_COLOR * clamp(dot(NORMAL, LIGHT), 0.0, 1.0) * ATTENUATION;
}
