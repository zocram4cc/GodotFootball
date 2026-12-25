// What PES's three lamp effects share (docs/re/pes-re-effects-particles.md 5.1). PES adds them to the exposed
// picture, without a depth test: what hides a lamp is asked below. Here the exposure is taken out.
global uniform float pes_exposure;
global uniform float pes_lamp_strength;

const float LAMP_GAIN = 24.0;

vec3 encode_srgb(vec3 c) {
	return mix(c * 12.92, pow(max(c, vec3(0.00001)), vec3(1.0 / 2.4)) * 1.055 - 0.055, step(vec3(0.0031308), c));
}

// The exposure goes in encoded: PES does the same.
float lamp_light() {
	return LAMP_GAIN * pes_lamp_strength * encode_srgb(vec3(pes_exposure)).r / pes_exposure;
}

float distance_of(float depth, vec2 uv, mat4 inverse_projection) {
	vec4 view = inverse_projection * vec4(uv * 2.0 - 1.0, depth, 1.0);
	return -view.z / view.w;
}

// Where a lamp's own visibility is looked up, one place for the whole picture: its middle on the screen, the width of `radius` metres beside it, and
// its distance less that radius.
vec4 lamp_probe(vec4 lamp_view, float radius, mat4 projection) {
	vec4 middle = projection * lamp_view;
	vec4 beside = projection * (lamp_view + vec4(radius, 0.0, 0.0, 0.0));
	vec2 uv = middle.xy / middle.w * 0.5 + 0.5;
	return vec4(uv, abs(beside.x / beside.w * 0.5 + 0.5 - uv.x), -lamp_view.z - radius);
}

float lamp_seen(sampler2D depths, vec4 probe, mat4 inverse_projection) {
	const float HARDNESS = 1000.0;
	float seen = 0.0;
	for (int i = 0; i < 4; ++i) {
		vec2 uv = probe.xy + vec2(probe.z * vec4(-1.0, -0.5, 0.5, 1.0)[i], 0.0);
		seen += clamp((distance_of(textureLod(depths, uv, 0.0).r, uv, inverse_projection) - probe.w) * HARDNESS, 0.0, 1.0);
	}
	return sqrt(seen / 4.0);
}
