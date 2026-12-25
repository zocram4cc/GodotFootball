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
// By model (39 a side): the frame faded from, the frame shown, the weight of the second.
uniform vec3 slot_pose[78];
// PES's distance levels this mesh serves, and whether it is one of au_Low's bodies (Crowd_InstancingModelDeferred_Low):
// their own sheets, a clothes cell of 1/32 x 1/16, no face atlas.
uniform int level_from = 0;
uniform int level_to = 6;
uniform bool low_body = false;

const int COLUMN_ROWS = 8192;

varying flat vec4 person;  // face, clothes, palette column, team colour
varying flat float shirt;
varying vec2 bump_uv;
varying flat float variant;  // the body model's cell of the normal sheet

mat4 bone(int b, int row) {
	int x = row / COLUMN_ROWS * 48 + b * 3;
	int y = row % COLUMN_ROWS;
	return transpose(mat4(
			texelFetch(poses, ivec2(x, y), 0),
			texelFetch(poses, ivec2(x + 1, y), 0),
			texelFetch(poses, ivec2(x + 2, y), 0),
			vec4(0.0, 0.0, 0.0, 1.0)));
}

mat4 skin_at(int row, vec4 bones, vec4 weights) {
	return bone(int(bones.x), row) * weights.x + bone(int(bones.y), row) * weights.y
			+ bone(int(bones.z), row) * weights.z + bone(int(bones.w), row) * weights.w;
}

// PES's level of a man at this depth (docs/re/pes-re-crowd-lod.md): by the size of a 2 m box on a picture 1280 wide.
int level_at(float depth, float p00) {
	float size = 3.4641016 * 640.0 * p00 / max(depth, 1e-10);
	if (size >= 200.0) {
		return 0;
	}
	float t = (200.0 - size) / 170.0;
	return min(int(5.0 * t * t + 1.0), 6);
}

void vertex() {
	int level = level_at(-(VIEW_MATRIX * vec4(MODEL_MATRIX[3].xyz, 1.0)).z, abs(PROJECTION_MATRIX[0][0]));
	if (level < level_from || level > level_to) {
		VERTEX = vec3(0.0);  // another mesh draws him
	} else {
		vec3 pose = slot_pose[int(INSTANCE_CUSTOM.w)];
		mat4 skin = skin_at(int(pose.y), CUSTOM0, CUSTOM1);
		if (pose.z < 1.0) {
			skin = skin * pose.z + skin_at(int(pose.x), CUSTOM0, CUSTOM1) * (1.0 - pose.z);
		}
		VERTEX = (skin * vec4(VERTEX, 1.0)).xyz;
		NORMAL = normalize(mat3(skin) * NORMAL);
		TANGENT = normalize(mat3(skin) * TANGENT);
		BINORMAL = normalize(mat3(skin) * BINORMAL);
	}
	person = vec4(INSTANCE_CUSTOM.xyz, COLOR.x);
	shirt = COLOR.y;
	variant = COLOR.a;
	// The sheet's upper half: six cloth cells on the left, six face cells on the right (3 x 2 each).
	bump_uv = UV;
	if (!low_body && UV.y < 0.5) {
		float side = UV.x < 0.5 ? 0.0 : 0.5;
		vec2 cell = vec2(mod(COLOR.a, 3.0), floor(COLOR.a / 3.0));
		bump_uv = vec2(side + (UV.x - side) * 0.334, UV.y * 0.5) + cell * vec2(0.167, 0.25);
	}
}

// The mask's channels name the palette row (R 0-3, G 4-7, B 8-11) and the shade inside it.
vec3 clothes(vec3 m) {
	vec3 coded = m * 4.0 + step(vec3(1.0 / 255.0), m) * vec3(0.0, 4.0, 8.0);
	float code = max(coded.r, max(coded.g, coded.b));
	float part = floor(code);
	float team = person.w;
	if (part == 0.0 && team > 0.5) {
		return team_colours[int(team + 0.5) - 1].rgb;  // PES's palette row 15
	}
	// au_Low's skin and hair rows (7, 8) take the man's variant for their column; its other rows his colour, as above.
	float column = mod(low_body && (part == 7.0 || part == 8.0) ? variant : person.z, 128.0);
	return textureLod(palette, vec2((column + 0.5) / 128.0, part / 16.0 + fract(code) / 32.0 + 1.0 / 64.0), 0.0).rgb;
}

// The mask of a man's clothes: a cell of the 8 x 8 his clothes name, `sheet` of them across and down the whole texture.
vec4 mask_at(vec2 uv, vec2 sheet) {
	vec2 cell = vec2(mod(person.y, 8.0), floor(person.y / 8.0));
	return textureLod(clothes_mask, (uv + cell) / sheet, 0.0);
}

void fragment() {
	vec3 colour;
	if (low_body) {
		vec4 m = mask_at(UV, vec2(32.0, 16.0));
		if (shirt > 0.5 && UV.y < 0.5 && m.a > 0.0) {
			colour = team_colours[COLOR.z > 0.5 ? 2 : 0].rgb;
		} else {
			colour = clothes(m.rgb);
		}
	} else if (UV.x >= 0.5) {
		vec2 uv = UV;
		if (UV.y < 0.625) {
			uv = vec2((UV.x - 0.5) * 0.4, UV.y * 0.2) + vec2(mod(person.x, 5.0) * 0.2, floor(person.x / 5.0) * 0.125);
		}
		colour = texture(face_atlas, uv).rgb;
	} else if (shirt > 0.5 && UV.y < 0.5) {
		// PES draws the team's shirt from a composite of the kit (not ported): the kit's first colour.
		colour = team_colours[COLOR.z > 0.5 ? 2 : 0].rgb;
	} else {
		// the high sheet's 8 x 8 cells cover a quarter of its width and an eighth of its height
		colour = clothes(mask_at(UV * vec2(2.0, 1.0), vec2(8.0)).rgb);
	}
	ALBEDO = srgb_to_linear(colour);
	vec3 n = pes_normal(texture(bumps, bump_uv));
	vec3 nw = normalize(TANGENT * n.x + BINORMAL * n.y + NORMAL * n.z);
	vec3 srm = texture(surface, UV).rgb;
	ROUGHNESS = pes_f(srm.g);
	SPECULAR = pes_specular(srm.r);
	BACKLIGHT = vec3(floor(srm.b * 63.0 + 0.5) / 63.0, srm.r, 0.0);
	IRRADIANCE = pes_sky_light(nw, INV_VIEW_MATRIX, VERTEX);
	NORMAL_MAP = n * 0.5 + 0.5;
}
