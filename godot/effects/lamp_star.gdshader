shader_type spatial;
// LightBillboard: PES's Primitive_Star, one instance a lamp. Its size and its light follow the distance and how far the lamp looks past the eye.
render_mode unshaded, blend_add, cull_disabled, depth_test_disabled, depth_draw_never, fog_disabled;
#include "res://effects/lamp_glow.gdshaderinc"

uniform sampler2D sheet : filter_linear_mipmap;  // PES does not decode it
uniform sampler2D depths : hint_depth_texture, filter_nearest;
uniform vec3 size_attenuation;
uniform vec4 size_cone;  // the cosines of phi / 2 and theta / 2, the falloff, 0
uniform vec2 size_range;
uniform vec3 light_attenuation;
uniform vec4 light_cone;
uniform vec2 light_range;
uniform float turn;
uniform float probe_radius;  // in lamp scales
uniform float gain;
uniform vec4 colours[4];

varying flat vec3 glow;
varying flat vec4 probe;

float curve(vec3 attenuation, vec4 cone, vec2 range, float d, float c) {
	if (range.x == range.y) {
		return range.x;
	}
	float share = c >= cone.y ? 1.0 : c <= cone.x ? 0.0 : pow((c - cone.x) / (cone.y - cone.x), cone.z);
	float divisor = dot(attenuation, vec3(1.0, d, d * d));
	return divisor == 0.0 ? range.x : (range.y - range.x) * share / divisor + range.x;
}

void vertex() {
	vec3 lamp = MODEL_MATRIX[3].xyz;
	float scale = length(MODEL_MATRIX[0].xyz);
	int picture = int(INSTANCE_CUSTOM.w) % 4;
	vec3 to_lamp = lamp - CAMERA_POSITION_WORLD;
	float d = length(to_lamp);
	float c = dot(to_lamp / d, -INSTANCE_CUSTOM.xyz);
	vec2 corner = mat2(vec2(cos(turn), sin(turn)), vec2(-sin(turn), cos(turn))) * VERTEX.xy * scale * curve(size_attenuation, size_cone, size_range, d, c);
	vec4 middle = VIEW_MATRIX * vec4(lamp, 1.0);
	POSITION = PROJECTION_MATRIX * (middle + vec4(corner, 0.0, 0.0));
	UV = (UV + vec2(float(picture % 2), float(picture / 2))) * 0.5;
	glow = colours[picture].rgb * gain * curve(light_attenuation, light_cone, light_range, d, c) * lamp_light();
	probe = lamp_probe(middle, probe_radius * scale, PROJECTION_MATRIX);
}

void fragment() {
	vec4 star = texture(sheet, UV);
	ALBEDO = star.rgb * star.a * glow * lamp_seen(depths, probe, INV_PROJECTION_MATRIX);
}
