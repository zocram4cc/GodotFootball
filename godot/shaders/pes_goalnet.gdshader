// PES's goal net, pes3DFW_Goalnet_Tess (forward, premultiplied; pes3dfw_goalnet_tess_velocity.ps): threads cut at alpha 0.1 and blended above it, lit by
// half-Lambert sunlight, which counts up to three times where the sky gives little, and by the sky.
// RE-APPROX: PES's sky here is a two-tone one (cb3[2] x the normal's height + cb3[7], not read); the sky matrices stand in for it. Its vertex shader
// rounds every triangle by its corners' normals (PN triangles); ours stay flat.
shader_type spatial;
render_mode blend_premul_alpha, depth_draw_always, cull_disabled, shadows_disabled;
#define PES_OWN_LIGHT
#include "res://shaders/pes_light.gdshaderinc"

uniform sampler2D Base_Tex_SRGB : filter_linear_mipmap_anisotropic;  // squared below, as PES does, instead of decoded
uniform sampler2D NormalMap_Tex_NRM : filter_linear_mipmap;
uniform bool has_NormalMap_Tex_NRM = false;
uniform sampler2D SpecularMap_Tex_LIN : hint_default_white, filter_linear_mipmap;  // the picture over the whole net, on the second UV set

const float THREAD = 0.1;

void fragment() {
	vec4 net = texture(Base_Tex_SRGB, UV);
	if (net.a < THREAD) {
		discard;
	}
	vec3 n = has_NormalMap_Tex_NRM ? pes_normal(texture(NormalMap_Tex_NRM, UV)) : vec3(0.0, 0.0, 1.0);
	NORMAL = normalize(TANGENT * n.x + BINORMAL * n.y + NORMAL * n.z);
	vec4 sky = pes_sky_light(NORMAL, INV_VIEW_MATRIX, VERTEX);
	ALBEDO = net.rgb * net.rgb * texture(SpecularMap_Tex_LIN, UV2).rgb * net.a;
	ALPHA = net.a;
	SPECULAR = 0.0;
	ROUGHNESS = 1.0;
	IRRADIANCE = sky;
	BACKLIGHT = vec3(1.0 + 2.0 * clamp(1.0 - dot(sky.rgb, vec3(0.299, 0.587, 0.114)) * 0.001, 0.0, 1.0), 0.0, 0.0);
}

void light() {
	DIFFUSE_LIGHT += LIGHT_COLOR * ATTENUATION * BACKLIGHT.r * (dot(NORMAL, LIGHT) * 0.5 + 0.5);
}
