// PES skin: pes3DDF_Skin(_Occ) (thighs, neck) and pes3DDF_Skin_Face, per
// docs/re/pes-re-shaders.md 3.4 / 3.5. Uniform names are PES's param and
// texture-role names; the builder binds the fmdl's values by name. Facial
// wrinkle/rotation normals are not drawn (their params are set live only).
// Godot's SSS strength stands in for PES's preset-10 blur, scaled by T here
// (an approximation: PES's blur kernel is fixed, its wrap term is not evaluated).
#include "res://shaders/pes_light.gdshaderinc"

uniform sampler2D Base_Tex_SRGB : filter_linear_mipmap_anisotropic;
uniform sampler2D NormalMap_Tex_NRM : hint_normal, filter_linear_mipmap;
uniform bool has_NormalMap_Tex_NRM = false;
uniform sampler2D SpecularMap_Tex_LIN : hint_default_black, filter_linear_mipmap;
uniform sampler2D Translucent_Tex_LIN : hint_default_black, filter_linear_mipmap;
uniform sampler2D Dirty_Tex_LIN : hint_default_black, filter_linear_mipmap;
uniform vec4 Incidence_Color = vec4(0.0);
uniform vec4 Incidence_Roughness = vec4(1.0);
uniform vec4 Dirty_Mask = vec4(0.0);
uniform bool is_face = false;  // pes3DDF_Skin_Face: no 143/255 roughness floor
// pes3DDF_Skin_Montage, the head PES makes of a record (pes3ddf_skin_montage.ps): the colour alone is read by the first UV set;
// normals, gloss, translucency and dirt by the second (v2.zw).
uniform bool maps_by_uv2 = false;
// What PES lays on that head's colour picture (face/montage/; unbound: transparent). The lids are skin pictures of their own; brows
// and beard are grey detail about 1/2, coloured from the record. INF: PES's compositing pass is not read: coverage is the picture's
// alpha (times the brow's thickness) and the colour is the record's times twice the grey.
uniform sampler2D UpperLid_Tex : hint_default_transparent, filter_linear_mipmap_anisotropic;
uniform sampler2D LowerLid_Tex : hint_default_transparent, filter_linear_mipmap_anisotropic;
uniform sampler2D Brow_Tex : hint_default_transparent, filter_linear_mipmap_anisotropic;
uniform sampler2D Beard_Tex : hint_default_transparent, filter_linear_mipmap_anisotropic;
uniform vec4 BrowColor = vec4(0.0);
uniform vec4 BeardColor = vec4(0.0);

vec3 pes_hairs(vec3 skin, vec4 picture, vec4 color) {
	return mix(skin, min(color.rgb * picture.rgb * 2.0, vec3(1.0)), picture.a * color.a);
}

void fragment() {
#ifdef PES_TWO_SIDED
	NORMAL = FRONT_FACING ? NORMAL : -NORMAL;  // PES keeps the vertex normal on a back face, Godot turns it
#endif
	vec4 colour = texture(Base_Tex_SRGB, UV);
	if (pes_older_cut(colour.a)) {
		discard;
	}
	vec3 base = colour.rgb;
	if (maps_by_uv2) {
		base = pes_hairs(base, texture(Brow_Tex, UV), BrowColor);
		base = pes_hairs(base, texture(Beard_Tex, UV), BeardColor);
		vec4 upper = texture(UpperLid_Tex, UV), lower = texture(LowerLid_Tex, UV);
		base = mix(mix(base, upper.rgb, upper.a), lower.rgb, lower.a);
	}
	vec2 map_uv = maps_by_uv2 ? UV2 : UV;
	vec4 srm = texture(SpecularMap_Tex_LIN, map_uv);
	float dirt = clamp(dot(Dirty_Mask.xyz, texture(Dirty_Tex_LIN, map_uv).rgb), 0.0, 1.0);
	float g = srm.g;
	float dk = clamp(0.93 - 0.008 * (255.0 * g - 205.0), 0.73, 0.93);
	vec3 alb = mix(base, base * dk, dirt);
	// The rim uses the shading normal, i.e. the normal-mapped one (§3.4).
	vec3 n = NORMAL;
	if (has_NormalMap_Tex_NRM) {
		vec3 nt = pes_normal(texture(NormalMap_Tex_NRM, map_uv));
		n = normalize(TANGENT * nt.x + BINORMAL * nt.y + NORMAL * nt.z);
		NORMAL_MAP = nt * 0.5 + 0.5;
	}
	float rim = pow(clamp(1.0 - dot(n, VIEW), 0.0, 1.0), Incidence_Roughness.x) * srm.r * Incidence_Color.w;
	ALBEDO = srgb_to_linear(mix(alb, Incidence_Color.rgb, rim));
	float gd = mix(g, g * min(clamp((255.0 * g - 170.0) * 0.011, 0.0, 1.0), 0.66), dirt);
	ROUGHNESS = pes_f(is_face ? gd : max(gd, min(g, 143.0 / 255.0)));
	SPECULAR = pes_specular(srm.r);
	// T = TRM.g, quantised to 6 bits as the G-buffer stores it (pes-re-shaders.md 2.1).
	SSS_STRENGTH = round(texture(Translucent_Tex_LIN, map_uv).g * 63.0) / 63.0;
	BACKLIGHT = vec3(SSS_STRENGTH, srm.r, 0.0);
	IRRADIANCE = pes_sky_light(n, INV_VIEW_MATRIX, VERTEX);
}
