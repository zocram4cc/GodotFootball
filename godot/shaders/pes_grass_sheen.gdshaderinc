// PES's grass sheen: DR_VolFog_TppTonemap, the pass that puts the picture together, adds to the albedo of shading model 3
// (ground and blades) GB2.w x colour x scale x how the light or the pitch lies to the camera, and scales their specular light
// (docs/ports/pes-port-MatchGrass.md). The strengths are those of PES's composition object (*0x1437C8EB0, +0x20.. with a
// sun, +0x30.. without), the same in all captured matches; the class defaults of the sun set are at 0x141923BE0.
// The including shader writes in fragment():
//   vec3 add = pes_grass_sheen(GB2.w, VIEW_MATRIX);  ALBEDO = albedo + add;  pes_sun_extra = pes_grass_sun_extra(add);
//   SPECULAR and BACKLIGHT.g x pes_grass_spec()

// The sunlight's direction of travel; w 1 in a match PES lights by its sun, 0 under lamps alone.
global uniform vec4 pes_sun_travel;

const float SHEEN_SUN_POWER = 1.2, SHEEN_SUN_SCALE = 1.55;
const vec3 SHEEN_SUN_COLOUR = vec3(0.45, 1.0, 0.0);
const float SHEEN_SHADOWED = 0.5;                          // of the sheen, where the sun does not reach
const float SHEEN_SUN_SPEC = 2.0, SHEEN_SHADOW_SPEC = 0.5;  // of the specular light, in the sun and out of it
const float SHEEN_POWER = 1.0, SHEEN_SCALE = 0.7;
const vec3 SHEEN_COLOUR = vec3(0.49, 1.0, 0.0);
const float SHEEN_ALONG = 0.85, SHEEN_FLAT = 5.0;  // less looking along the pitch and from above

// What the sheen adds where no sun reaches (with a sun, a lit place gets as much again: pes_grass_sun_extra).
vec3 pes_grass_sheen(float gb2w, mat4 view) {
	if (pes_sun_travel.w > 0.5) {
		// against the light: PES's view looks along +z, Godot's along -z
		float towards = (view * vec4(pes_sun_travel.xyz, 0.0)).z;
		float f = max(pow(max(0.5 * towards + 0.5, 0.0), SHEEN_SUN_POWER), 1e-4);
		return gb2w * f * SHEEN_SUN_SCALE * SHEEN_SHADOWED * SHEEN_SUN_COLOUR;
	}
	float along = (view * vec4(1.0, 0.0, 0.0, 0.0)).z, above = (view * vec4(0.0, 1.0, 0.0, 0.0)).z;
	float f = max(pow(clamp((1.0 - abs(along) * SHEEN_ALONG) * (1.0 - abs(above)) * SHEEN_FLAT, 0.0, 1.0), SHEEN_POWER), 1e-4);
	return gb2w * f * SHEEN_SCALE * SHEEN_COLOUR;
}

vec3 pes_grass_sun_extra(vec3 add) {
	return pes_sun_travel.w > 0.5 ? add * (1.0 / SHEEN_SHADOWED - 1.0) : vec3(0.0);
}

float pes_grass_spec() {
	return pes_sun_travel.w > 0.5 ? SHEEN_SHADOW_SPEC : 1.0;
}

// Set in fragment(), read in light().
varying vec3 pes_sun_extra;
