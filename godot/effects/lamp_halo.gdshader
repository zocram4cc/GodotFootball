shader_type spatial;
// Halo: PES's Primitive_Halo, a sheet of light that hangs in the air along a row of lamps; with `upright` it turns to the eye about its own second axis.
render_mode unshaded, blend_add, cull_disabled, depth_test_disabled, depth_draw_never, fog_disabled;
#include "res://effects/lamp_glow.gdshaderinc"

uniform sampler2D halo : source_color, filter_linear_mipmap;
uniform sampler2D depths : hint_depth_texture, filter_nearest;
uniform vec3 pivot;
uniform vec3 size;
uniform mat3 axes;
uniform vec3 place;
uniform vec4 colour;
uniform bool upright;
uniform float fade_angle;
uniform float falloff;

const float FULL_FROM_M = 60.0;  // what stands nearer than this behind it dims it

varying flat vec3 glow;

// The shortest turn from one direction to another.
vec3 turned(vec3 v, vec3 from, vec3 to) {
	float c = dot(from, to);
	if (c <= -0.99999) {
		return 2.0 * dot(v, axes[1]) * axes[1] - v;
	}
	vec3 k = cross(from, to);
	return v * c + cross(k, v) + k * dot(k, v) / (1.0 + c);
}

float seen_from(vec3 to_eye, vec3 second) {
	float c = abs(dot(to_eye, upright ? second : axes[2]));
	float limit = cos(fade_angle);
	float power = falloff;
	if (upright && fade_angle == 0.0 && falloff == 0.0) {
		c = 1.0 - c;
		limit = 0.5;
		power = 1.0;
	} else if (upright) {
		c = sqrt(max(1.0 - c * c, 0.0));
	}
	return c >= limit ? 1.0 : pow(c / limit, power);
}

void vertex() {
	vec3 back = INV_VIEW_MATRIX[2].xyz;
	vec3 facing = upright ? normalize(dot(back, axes[0]) * axes[0] + dot(back, axes[2]) * axes[2]) : axes[2];
	vec3 first = turned(axes[0], axes[2], facing);
	vec3 second = turned(axes[1], axes[2], facing);
	vec2 corner = (VERTEX.xy * 2.0 - pivot.xy) * size.xy;
	POSITION = PROJECTION_MATRIX * VIEW_MATRIX * vec4(place + pivot + first * corner.x + second * corner.y - facing * pivot.z * size.z, 1.0);
	glow = colour.rgb * colour.a * seen_from(normalize(CAMERA_POSITION_WORLD - place), second) * lamp_light();
}

void fragment() {
	vec4 c = texture(halo, UV);
	float behind = distance_of(textureLod(depths, SCREEN_UV, 0.0).r, SCREEN_UV, INV_PROJECTION_MATRIX);
	ALBEDO = c.rgb * c.a * glow * clamp(behind / FULL_FROM_M, 0.0, 1.0);
}
