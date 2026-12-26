// PES fox3DFW_Glass (spectacles; fox3dfw_glass.ps) and pes3DFW_Glass (the tunnel's windows; pes3dfw_glass.ps): forward, premultiplied,
// mirroring a cube of their own (GlassReflection_Tex_SRGB).
// Spectacles: by F, the Fresnel from the preset, between the glass colour and the mirrored cube, lit, and over it the sun's
// highlight; it all covers base.r x F. The preset row t10 gives F0 is B.x, the specular tint's red (1 for the lenses' preset 54).
// Windows (box_projected): the cube is looked up where the mirrored ray leaves the box of PCBoxCenter and PCBoxSize, its x turned, times
// the picture and F (0.08 + 0.92 x); that is added whatever the glass covers (base.a), which the highlight alone does.
// RE-APPROX: PES's fog volume and the two point lamps of the spectacles' shader are left out.
shader_type spatial;
render_mode blend_premul_alpha, depth_draw_never, cull_disabled, shadows_disabled;
#define PES_OWN_LIGHT
#include "res://shaders/pes_light.gdshaderinc"

uniform sampler2D Base_Tex_LIN : hint_default_white, filter_linear_mipmap_anisotropic;  // used as it is, not decoded
uniform sampler2D NormalMap_Tex_NRM : hint_normal, filter_linear_mipmap;
uniform bool has_NormalMap_Tex_NRM = false;
uniform samplerCube GlassReflection_Tex_SRGB : source_color, filter_linear_mipmap;
uniform vec4 ReflectionColor = vec4(1.0);
uniform vec4 GlassColor = vec4(1.0);
uniform vec4 GlassRoughness = vec4(0.0);
uniform vec4 GlassFlatness = vec4(0.0);
uniform vec4 PCBoxCenter = vec4(0.0);
uniform vec4 PCBoxSize = vec4(1.0);
uniform bool box_projected = false;
uniform bool two_sided = false;  // the mesh's flag (pes::FmdlMesh::TWO_SIDED)

// Where a ray from `at`, inside the unit box, leaves it: the direction the box's cube is looked up in.
vec3 pes_box_direction(vec3 at, vec3 along) {
	vec3 from = clamp(at, vec3(-0.5), vec3(0.5));
	vec3 far = max((vec3(-0.5) - from) / along, (vec3(0.5) - from) / along);
	return normalize(from + along * min(far.x, min(far.y, far.z)));
}

void fragment() {
	if (!two_sided && !FRONT_FACING) {
		discard;
	}
	vec4 base = texture(Base_Tex_LIN, UV);
	vec3 n = has_NormalMap_Tex_NRM ? pes_normal(texture(NormalMap_Tex_NRM, UV)) : vec3(0.0, 0.0, 1.0);
	n = normalize(mix(normalize(TANGENT * n.x + BINORMAL * n.y + NORMAL * n.z), NORMAL, GlassFlatness.x));
	vec3 world = (INV_VIEW_MATRIX * vec4(VERTEX, 1.0)).xyz;
	vec3 look = normalize(world - INV_VIEW_MATRIX[3].xyz);
	vec3 mirrored = reflect(look, normalize(mat3(INV_VIEW_MATRIX) * n));
	float nv = clamp(dot(n, VIEW), 0.0, 1.0);
	float grazing = exp2((-5.55472994 * nv - 6.98316002) * nv);
	float alpha;
	vec3 lit, added = vec3(0.0);
	if (box_projected) {
		vec3 out_of_box = pes_box_direction((world - PCBoxCenter.xyz) / PCBoxSize.xyz, mirrored);
		vec3 cube = texture(GlassReflection_Tex_SRGB, out_of_box * vec3(-1.0, 1.0, 1.0)).rgb;
		added = base.rgb * cube * (0.08 + 0.92 * grazing);
		lit = vec3(0.0);
		alpha = base.a;
	} else {
		float fresnel = clamp(preset_tint.r + (1.0 - preset_tint.r) * grazing, 0.0, 1.0);
		vec3 cube = texture(GlassReflection_Tex_SRGB, mirrored).rgb * ReflectionColor.rgb;
		lit = mix(cube, mix(GlassColor.rgb, cube, fresnel), GlassColor.a);
		alpha = base.r * fresnel;  // the picture's red: an _alp map (t0.yzwx -> w)
	}
	ALBEDO = lit * alpha;
	EMISSION = added;
	ALPHA = alpha;
	NORMAL = n;
	ROUGHNESS = GlassRoughness.x;
	SPECULAR = 0.0;
	METALLIC = 0.0;
	BACKLIGHT = vec3(alpha, exp2(12.0 - 11.0 * GlassRoughness.x), 0.0);  // for light()
	IRRADIANCE = pes_sky_light(n, INV_VIEW_MATRIX, VERTEX);
}

void light() {
	float facing = clamp(dot(NORMAL, LIGHT), 0.0, 1.0) * ATTENUATION;
	DIFFUSE_LIGHT += LIGHT_COLOR * facing;
	SPECULAR_LIGHT += min(LIGHT_COLOR * facing * pow(clamp(dot(NORMAL, normalize(LIGHT + VIEW)), 0.0, 1.0), BACKLIGHT.g) * BACKLIGHT.r, vec3(1e4));
}
