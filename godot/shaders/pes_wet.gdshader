// PES pes3DDC_Wet (eyeline_SG: the wet rim of the lids), a decal, per docs/re/pes-re-lighting.md (pes3ddc_wet.ps): the albedo is the
// highlight cube in the reflection, grey; specular and roughness are the material's own numbers. The mask's channel is Dirty_Mask.
// ponytail: the second, scrolling normal map (SubNormal_Blend) is not drawn: 0 in every face pack looked at.
shader_type spatial;
render_mode blend_mix, depth_draw_never;
#include "res://shaders/pes_light.gdshaderinc"

uniform sampler2D NormalMap_Tex_NRM : hint_normal, filter_linear_mipmap;
uniform bool has_NormalMap_Tex_NRM = false;
uniform sampler2D Mask_Tex_LIN : hint_default_white, filter_linear_mipmap;
uniform samplerCube CubeMap_Tex_LIN : hint_default_black, filter_linear_mipmap;
uniform vec4 Specular = vec4(0.0);
uniform vec4 Roughness = vec4(1.0);
uniform vec4 AlbedoCubeScale = vec4(0.0);
uniform vec4 Dirty_Mask = vec4(0.0, 0.0, 1.0, 1.0);

void fragment() {
	vec3 n = NORMAL;
	if (has_NormalMap_Tex_NRM) {
		vec3 nt = pes_normal(texture(NormalMap_Tex_NRM, UV));
		n = normalize(TANGENT * nt.x + BINORMAL * nt.y + NORMAL * nt.z);
		NORMAL_MAP = nt * 0.5 + 0.5;
	}
	vec3 r = (INV_VIEW_MATRIX * vec4(reflect(-VIEW, n), 0.0)).xyz;
	ALBEDO = srgb_to_linear(clamp(vec3(texture(CubeMap_Tex_LIN, r).r * AlbedoCubeScale.x), 0.0, 1.0));
	ALPHA = clamp(dot(Dirty_Mask.xyz, texture(Mask_Tex_LIN, UV).rgb), 0.0, 1.0);
	ROUGHNESS = clamp(Roughness.x, 0.0, 1.0);
	SPECULAR = pes_specular(Specular.x);
	BACKLIGHT = vec3(0.0, Specular.x, 0.0);
	IRRADIANCE = pes_sky_light(n, INV_VIEW_MATRIX, VERTEX);
}
