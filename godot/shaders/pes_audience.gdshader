shader_type spatial;
// PES's crowd: Crowd_InstancingModelDeferred_High (PesShaders_dx11.fsop). Poses come from PES's
// motions baked into `poses` (one row per frame, 3 texels a bone); colour as its pixel shader picks it,
// on the encoded texels (decoded once, at the end), lit by the one light of PES's materials.
render_mode cull_back;
#include "res://shaders/pes_light.gdshaderinc"

uniform sampler2D poses : filter_nearest, repeat_disable;
uniform sampler2D face_atlas : filter_linear_mipmap, repeat_disable;
uniform sampler2D clothes_mask : filter_linear, repeat_disable;
uniform sampler2D palette : filter_nearest, repeat_disable;
uniform sampler2D surface : filter_linear_mipmap;
uniform sampler2D bumps : hint_normal, filter_linear_mipmap;
uniform vec4 team_colours[4];  // home first, home second, away first, away second
uniform vec2 idle_clips[20];  // first row, frames
uniform int idle_count = 1;
uniform vec2 goal_clips[20];
uniform int goal_count = 1;
uniform float clock = 0.0;      // seconds
uniform float goal_at = -1000.0;  // `clock` at the last goal
uniform float goal_away = 0.0;    // 1 when the away side scored it

const float MOTION_FPS = 60.0;
const float CHEER_S = 25.0;  // how long the scoring side stays up; PES ends it with a sound event

varying flat vec4 person;  // face, clothes, palette column, team colour
varying flat float shirt;

mat4 bone(int b, int row) {
	return transpose(mat4(
			texelFetch(poses, ivec2(b * 3, row), 0),
			texelFetch(poses, ivec2(b * 3 + 1, row), 0),
			texelFetch(poses, ivec2(b * 3 + 2, row), 0),
			vec4(0.0, 0.0, 0.0, 1.0)));
}

void vertex() {
	float seed = INSTANCE_CUSTOM.w;
	float wait = mod(seed, 97.0) / 97.0;  // not all of a stand moves on the same frame
	float since = clock - goal_at - wait;
	bool cheering = since > 0.0 && since < CHEER_S && abs(COLOR.z - goal_away) < 0.5;
	vec2 clip = cheering ? goal_clips[int(seed) % goal_count] : idle_clips[int(seed) % idle_count];
	int row = int(clip.x) + int(mod(clock * MOTION_FPS + mod(seed, 1013.0), clip.y));
	mat4 skin = bone(int(CUSTOM0.x), row) * CUSTOM1.x + bone(int(CUSTOM0.y), row) * CUSTOM1.y
			+ bone(int(CUSTOM0.z), row) * CUSTOM1.z + bone(int(CUSTOM0.w), row) * CUSTOM1.w;
	VERTEX = (skin * vec4(VERTEX, 1.0)).xyz;
	NORMAL = normalize(mat3(skin) * NORMAL);
	TANGENT = normalize(mat3(skin) * TANGENT);
	BINORMAL = normalize(mat3(skin) * BINORMAL);
	person = vec4(INSTANCE_CUSTOM.xyz, COLOR.x);
	shirt = COLOR.y;
}

// The mask's channels name the palette row (R 0-3, G 4-7, B 8-11) and the shade inside it.
vec3 clothes(vec2 uv) {
	vec2 cell = vec2(mod(person.y, 8.0), floor(person.y / 8.0));
	vec3 m = textureLod(clothes_mask, uv * vec2(0.25, 0.125) + cell * 0.125, 0.0).rgb;
	vec3 coded = m * 4.0 + step(vec3(1.0 / 255.0), m) * vec3(0.0, 4.0, 8.0);
	float code = max(coded.r, max(coded.g, coded.b));
	float part = floor(code);
	float team = person.w;
	if (part == 0.0 && team > 0.5) {
		return team_colours[int(team + 0.5) - 1].rgb;  // PES's palette row 15
	}
	float column = mod(person.z, 128.0);
	return textureLod(palette, vec2((column + 0.5) / 128.0, part / 16.0 + fract(code) / 32.0 + 1.0 / 64.0), 0.0).rgb;
}

void fragment() {
	vec3 colour;
	if (UV.x >= 0.5) {
		vec2 uv = UV;
		if (UV.y < 0.625) {
			uv = vec2((UV.x - 0.5) * 0.4, UV.y * 0.2) + vec2(mod(person.x, 5.0) * 0.2, floor(person.x / 5.0) * 0.125);
		}
		colour = texture(face_atlas, uv).rgb;
	} else if (shirt > 0.5 && UV.y < 0.5) {
		// PES draws the team's shirt from a composite of the kit (not ported): the kit's first colour.
		colour = team_colours[COLOR.z > 0.5 ? 2 : 0].rgb;
	} else {
		colour = clothes(UV);
	}
	ALBEDO = srgb_to_linear(colour);
	// APPROX: the upper half's normals come from the cell of the man's cloth and face variant, which is
	// not read here; the first cell stands for all of them (the lower half uses its own UV, as PES).
	vec2 at = UV.y < 0.5 ? vec2(mod(UV.x, 0.5) * 0.334, UV.y * 0.5) : UV;
	vec3 n = pes_normal(texture(bumps, at));
	vec3 nw = normalize(TANGENT * n.x + BINORMAL * n.y + NORMAL * n.z);
	vec3 srm = texture(surface, UV).rgb;
	ROUGHNESS = pes_f(srm.g);
	SPECULAR = pes_specular(srm.r);
	BACKLIGHT = vec3(floor(srm.b * 63.0 + 0.5) / 63.0, srm.r, 0.0);
	IRRADIANCE = pes_sky_light(nw, INV_VIEW_MATRIX);
	NORMAL_MAP = n * 0.5 + 0.5;
}
