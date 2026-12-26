// PES pes3DDF_WavingSurface, the stands' big flags: fox3DDF_Blin whose vertices ride four waves (pes3ddf_waving_surface.vs). Each vertex
// only rises: a wave adds Amplitude x (sin + 1) along +y, and the normal leans against the waves' slope.
#include "res://shaders/pes_blin.gdshaderinc"

uniform vec4 Wave0Amplitude; uniform vec4 Wave0Frequency; uniform vec4 Wave0Speed; uniform vec4 Wave0Direction;
uniform vec4 Wave1Amplitude; uniform vec4 Wave1Frequency; uniform vec4 Wave1Speed; uniform vec4 Wave1Direction;
uniform vec4 Wave2Amplitude; uniform vec4 Wave2Frequency; uniform vec4 Wave2Speed; uniform vec4 Wave2Direction;
uniform vec4 Wave3Amplitude; uniform vec4 Wave3Frequency; uniform vec4 Wave3Speed; uniform vec4 Wave3Direction;

// wave: (amplitude m, frequency rad/m, speed rad/s, direction rad), already jittered. Returns (slope x, slope z, height).
vec3 pes_wave(vec4 wave, vec2 at, float time_s) {
	wave.xyz *= vec3(0.75, 0.45, 0.35);  // the VS's own shares of amplitude, frequency and speed
	vec2 along = vec2(sin(wave.w), cos(wave.w));
	float phase = dot(along, at) * wave.y + wave.z * time_s;
	return vec3(along * cos(phase) * wave.x * wave.y, wave.x * (sin(phase) + 1.0));
}

void vertex() {
	// The VS's jitter, a value in -1..1 from the vertex's place: A and B.
	float a = sin(dot(VERTEX.xz, vec2(17.0, 0.1))) * 1e4 * (abs(sin(VERTEX.z * 13.0 + VERTEX.x)) + 0.1);
	float b = sin(dot(VERTEX.yx, vec2(17.0, 0.1))) * 1e4 * (abs(sin(VERTEX.x * 13.0 + VERTEX.y)) + 0.1);
	vec2 jitter = fract(vec2(a, b)) * 2.0 - 1.0;
	// INF: the VS's clock (cb4[5]) is the engine's, WaveCurTime in the fmdl is 0; taken as seconds.
	vec3 sum = pes_wave(vec4(Wave0Amplitude.x, Wave0Frequency.x, Wave0Speed.x, Wave0Direction.x) + jitter.xyxy * 0.0359, VERTEX.xz, TIME)
			+ pes_wave(vec4(Wave1Amplitude.x, Wave1Frequency.x, Wave1Speed.x, Wave1Direction.x) + jitter.yxyx * 0.0161, VERTEX.xz, TIME)
			+ pes_wave(vec4(Wave2Amplitude.x, Wave2Frequency.x, Wave2Speed.x, Wave2Direction.x) + jitter.xxxx * 0.0328, VERTEX.xz, TIME)
			+ pes_wave(vec4(Wave3Amplitude.x, Wave3Frequency.x, Wave3Speed.x, Wave3Direction.x) + jitter.yyyy * 0.0395, VERTEX.xz, TIME);
	VERTEX.y += max(sum.z, 0.0);
	NORMAL = normalize(vec3(-(sum.x + 0.1 * jitter.x), 1.5, -(sum.y + 0.1 * jitter.y)));
}
