shader_type spatial;
// PES's crowd: Crowd_InstancingModelDeferred_High (PesShaders_dx11.fsop). Poses come from PES's
// motions baked into `poses` (one row per frame, 3 texels a bone); colour as its pixel shader picks it,
// on the encoded texels (decoded once, at the end), lit by the one light of PES's materials.
render_mode cull_back;
#include "res://shaders/pes_light.gdshaderinc"

uniform sampler2D poses : filter_nearest, repeat_disable;
uniform sampler2D face_atlas : filter_linear_mipmap, repeat_disable;
uniform sampler2D clothes_mask : filter_linear, repeat_disable;  // au_h_mask
uniform sampler2D low_mask : filter_nearest, repeat_disable;     // au_l_mask (PES's point sampler)
uniform sampler2D palette : filter_linear, repeat_disable;       // its two shade rows blend
uniform sampler2D surface : filter_linear_mipmap;
uniform sampler2D bumps : hint_normal, filter_linear_mipmap;
uniform vec4 team_colours[4];  // row 15 of the palette: the home team's two, the away team's two
// PES's shirt composite (AudienceTextureCompositor) holds a whole kit texture a cell: each side's worn kit (shirt 1)
// and its "p2" (shirt 2).
uniform sampler2D kit_home : filter_linear_mipmap, repeat_disable;
uniform sampler2D kit_home_second : filter_linear_mipmap, repeat_disable;
uniform sampler2D kit_away : filter_linear_mipmap, repeat_disable;
uniform sampler2D kit_away_second : filter_linear_mipmap, repeat_disable;
// By model (39 a side): the frame faded from, the frame shown, the weight of the second.
uniform vec3 slot_pose[78];
// PES's distance levels this mesh serves, and whether it is one of au_Low's bodies (Crowd_InstancingModelDeferred_Low):
// their own sheets, a clothes cell of 1/32 x 1/16, no face atlas.
uniform int level_from = 0;
uniform int level_to = 6;
uniform bool low_body = false;

const int COLUMN_ROWS = 8192;

varying flat vec4 person;  // face, clothes, palette column, team colour
varying flat float shirt;  // 0 none, 1 or 2 which of his side's two
varying vec2 bump_uv;
varying flat int cloth;  // his body's cell of the normal sheet; au_Low's block of clothes cells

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
	// The two rain bodies (12, 13) take the cells of the second and sixth; au_Low has blocks of their own for them.
	int body = int(COLOR.a + 0.5);
	int cell_of_body = body == 12 ? 1 : (body == 13 ? 5 : body % 6);
	cloth = low_body && body >= 12 ? body - 6 : cell_of_body;
	// The sheet's upper half: six cloth cells on the left, six face cells on the right (3 x 2 each).
	bump_uv = UV;
	if (!low_body && UV.y < 0.5) {
		float side = UV.x < 0.5 ? 0.0 : 0.5;
		vec2 cell = vec2(float(cell_of_body % 3), float(cell_of_body / 3));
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
		// PES's palette row 15 (AudienceColorTextureCompositor, 0x141a9c890): the team's colour in the first shade row,
		// in the second a light grey under a dark colour and a dark one under a light; the shade blends them.
		vec3 colour = team_colours[int(team + 0.5) - 1].rgb;
		float contrast = dot(colour, vec3(0.2125, 0.7154, 0.0721)) < 0.5 ? 0.847 : 0.157;  // 0x142a98190, 0x142a98180
		return mix(colour, vec3(contrast), fract(code));
	}
	// au_Low's skin and hair rows (7, 8) have a column a face; every other row takes his own.
	float column = low_body && (part == 7.0 || part == 8.0) ? person.x : person.z;
	return textureLod(palette, vec2((column + 0.5) / 128.0, part / 16.0 + fract(code) / 32.0 + 1.0 / 64.0), 0.0).rgb;
}

// The cell of a man's clothes in the 8 x 8 his mask sheet, or its block of it, holds.
vec2 clothes_cell() {
	return vec2(mod(person.y, 8.0), floor(person.y / 8.0));
}

// His team's shirt: `uv` over the whole kit texture.
vec3 team_shirt(vec2 uv, float away) {
	if (away > 0.5) {
		return shirt > 1.5 ? texture(kit_away_second, uv).rgb : texture(kit_away, uv).rgb;
	}
	return shirt > 1.5 ? texture(kit_home_second, uv).rgb : texture(kit_home, uv).rgb;
}

void fragment() {
	vec3 colour;
	if (low_body) {
		// 32 x 16 cells: an 8 x 8 block for each of the six bodies and the two rain ones
		vec2 block = vec2(float(cloth % 4), float(cloth / 4)) * 8.0;
		vec4 m = textureLod(low_mask, (UV + block + clothes_cell()) / vec2(32.0, 16.0), 0.0);
		if (shirt > 0.5 && UV.y < 0.5 && m.a > 0.0) {
			colour = team_shirt(UV * vec2(1.0, 2.0), COLOR.z);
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
		colour = team_shirt(UV * 2.0, COLOR.z);
	} else {
		// the high sheet's 8 x 8 cells cover a quarter of its width and an eighth of its height
		colour = clothes(textureLod(clothes_mask, (UV * vec2(2.0, 1.0) + clothes_cell()) / 8.0, 0.0).rgb);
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
