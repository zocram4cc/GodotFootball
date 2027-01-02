// The stands and the ground round the pitch of a stadium of PES 2015 to 2017, by its own programs (lightmap_forward_g3, lightmap_reflect_forward_g3,
// field_day_g3, field_night_g3; docs/re/pes-old-stadium.md). Their light is in pictures, in the old game's units: pes_old_light brings it into this one's.
#include "res://shaders/pes_common.gdshaderinc"

global uniform float pes_old_light;
global uniform vec3 pes_old_sun;  // what the sun gives the ground, in the old units
const float FLOODLIGHTS = 1.947;  // and what the floodlights do (field_night_g3)

uniform sampler2D Base_Tex_SRGB : filter_linear_mipmap_anisotropic;
uniform sampler2D LightMap : filter_linear_mipmap_anisotropic;
uniform sampler2D MaskMap : filter_linear_mipmap;  // what rain darkens (red) and snow covers (green); blue: the ground's own colour
uniform sampler2D GroundColorMap : filter_linear_mipmap;
uniform sampler2D AmbientMap : filter_linear;
uniform sampler2D ShadeMap : filter_linear;
uniform sampler2D SpecularMap_Tex_LIN : filter_linear_mipmap;
uniform samplerCube EnvironmentMap : filter_linear_mipmap;
uniform bool has_MaskMap = false;
uniform bool has_EnvironmentMap = false;
uniform bool is_ground = false;
uniform bool is_floodlit = false;
uniform bool two_sided = false;
uniform bool alpha_tested = false;
uniform vec4 EnvParam = vec4(1.0, 0.0, 0.0, 0.0);  // what is left of a colour where it is wet; how much snow lies

const vec2 STAND_MASK_PER_M = vec2(0.0029342724, 0.0031757928), GROUND_MASK_PER_M = vec2(0.0047619049, 0.0066666668);  // 1/341 and 1/315; 1/210 and 1/150
const vec3 SNOW_ON_GROUND = vec3(0.7);

varying vec3 world;
varying vec3 up_side;

void vertex() {
	world = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	up_side = normalize(MODEL_NORMAL_MATRIX * NORMAL);
}

void fragment() {
	if (!two_sided && !FRONT_FACING) {
		discard;
	}
	vec4 base = texture(Base_Tex_SRGB, UV);
	if (alpha_tested && base.a < 0.5) {
		discard;
	}
	vec3 colour = srgb_to_linear(base.rgb), mask = vec3(0.0);
	vec2 at = world.xz * (is_ground ? GROUND_MASK_PER_M : STAND_MASK_PER_M) + 0.5;
	if (has_MaskMap) {
		mask = texture(MaskMap, at).rgb;
	}
	float up = clamp(up_side.y, 0.0, 1.0), flat_share = mix(0.1, 1.0, up * up);
	vec3 light;
	if (is_ground) {
		colour = mix(colour, srgb_to_linear(texture(GroundColorMap, at).rgb), mask.b);
		vec3 ambient = texture(AmbientMap, at).rgb;
		float shade = texture(ShadeMap, at).a;
		light = ambient * ambient + shade * shade * (is_floodlit ? vec3(FLOODLIGHTS) : pes_old_sun);
	} else {
		vec4 baked = texture(LightMap, UV2);
		light = baked.rgb / max(baked.a, 1.0 / 255.0);
		light *= light;
	}
	colour *= 1.0 + mask.r * (EnvParam.x - 1.0);
	float snow = mask.g * EnvParam.y * (is_ground ? flat_share : 1.0);
	colour = mix(colour, is_ground ? SNOW_ON_GROUND : vec3(1.0), snow);
	ALBEDO = colour;
	ROUGHNESS = 1.0;
	SPECULAR = 0.0;
	IRRADIANCE = vec4(light * pes_old_light, 1.0);
	if (has_EnvironmentMap) {
		vec3 away = (INV_VIEW_MATRIX * vec4(reflect(-VIEW, NORMAL), 0.0)).xyz;
		EMISSION = texture(EnvironmentMap, away).rgb * clamp(dot(light, vec3(0.299, 0.587, 0.114)), 0.0, 1.0) * texture(SpecularMap_Tex_LIN, UV).r * pes_old_light;
	}
#ifdef OLD_BLEND
	ALPHA = mix(base.a, 1.0, snow);
#endif
}

// All of its light is in the pictures.
void light() {
}
