shader_type spatial;
// LensFlare: PES's Primitive_LensFlare, its pictures on the line from the lamp through the middle of the screen. CUSTOM0: a picture's place on that
// line (1 the lamp, 0 the middle), its light, its turn, and 1 when it turns with the lamp's direction from the middle.
render_mode unshaded, blend_add, cull_disabled, depth_test_disabled, depth_draw_never, fog_disabled;
#include "res://effects/lamp_glow.gdshaderinc"

uniform sampler2D ghosts : filter_linear_mipmap;  // PES does not decode it
uniform sampler2D depths : hint_depth_texture, filter_nearest;
uniform vec3 lamp;
uniform vec3 axis;
uniform vec3 to_sun;  // by day in fine weather the lamp is the sun; else 0
uniform vec2 size;
uniform vec3 cone;  // the cosines of the inner and the outer angle, the falloff

varying flat vec3 glow;
varying flat vec4 probe;

void vertex() {
	bool sun = to_sun != vec3(0.0);
	vec3 place = sun ? CAMERA_POSITION_WORLD + to_sun * length(lamp) : lamp;
	float c = dot(INV_VIEW_MATRIX[2].xyz, sun ? -to_sun : axis);
	float share = c >= cone.x ? 1.0 : c <= cone.y ? 0.0 : pow((c - cone.y) / (cone.x - cone.y), cone.z);
	vec4 middle = VIEW_MATRIX * vec4(place, 1.0);
	vec4 on_screen = PROJECTION_MATRIX * middle;
	if (share <= 0.0 || on_screen.w <= 0.0 || max(abs(on_screen.x), abs(on_screen.y)) > on_screen.w) {
		POSITION = vec4(2.0, 2.0, 2.0, 1.0);
	} else {
		float turn = CUSTOM0.z + CUSTOM0.w * atan(middle.y, middle.x);
		vec2 corner = mat2(vec2(cos(turn), sin(turn)), vec2(-sin(turn), cos(turn))) * (VERTEX.xy * size);
		POSITION = PROJECTION_MATRIX * (middle + vec4(corner, 0.0, 0.0));
		POSITION.xy *= CUSTOM0.x;
		glow = encode_srgb(COLOR.rgb * CUSTOM0.y * share) * lamp_light();
		probe = lamp_probe(middle, size.y * (sun ? 0.25 : 0.5), PROJECTION_MATRIX);
	}
}

void fragment() {
	vec4 ghost = texture(ghosts, UV);
	ALBEDO = ghost.rgb * ghost.a * glow * lamp_seen(depths, probe, INV_PROJECTION_MATRIX);
}
