// PES's baked reflection probes (light_stNNN_a?.fpk .rpd, docs/ports/pes-port-MatchPeople.md 8), set by PesLighting.
global uniform float pes_mirrors;  // how many; 0: this stadium has none
global uniform sampler2D pes_mirror_places;  // a row a probe, the foremost first: (middle, -), (size, intensity), (eye, -)
global uniform samplerCube pes_mirror_0;
global uniform samplerCube pes_mirror_1;
global uniform samplerCube pes_mirror_2;
global uniform samplerCube pes_mirror_3;
global uniform samplerCube pes_mirror_4;
global uniform samplerCube pes_mirror_5;

// What a surface at `place` mirrors along `ray` (world), in cd/m², the ray followed to the probe's box as PES's deferred pass
// does (ReflectionProbe_ParallaxCorrected.ps).
vec3 pes_mirrored(vec3 place, vec3 ray, float rough) {
	int count = int(pes_mirrors), found = count - 1;  // outside every box: the last, the one over all
	vec3 middle, size, p;
	float intensity;
	for (int i = 0; i < count; ++i) {
		middle = texelFetch(pes_mirror_places, ivec2(0, i), 0).xyz;
		size = texelFetch(pes_mirror_places, ivec2(1, i), 0).xyz;
		p = (place - middle) / size;
		if (max(abs(p.x), max(abs(p.y), abs(p.z))) <= 0.5) {
			found = i;
			break;
		}
	}
	middle = texelFetch(pes_mirror_places, ivec2(0, found), 0).xyz;
	vec4 sized = texelFetch(pes_mirror_places, ivec2(1, found), 0);
	size = sized.xyz;
	intensity = sized.w;
	vec3 dir = ray;
	p = (place - middle) / size;
	if (max(abs(p.x), max(abs(p.y), abs(p.z))) <= 0.5) {
		vec3 along = normalize(ray / size);
		vec3 reach = max((-0.5 - p) / along, (0.5 - p) / along);
		vec3 hit = middle + (p + along * min(reach.x, min(reach.y, reach.z))) * size;
		vec3 from_eye = normalize(hit - texelFetch(pes_mirror_places, ivec2(2, found), 0).xyz);
		dir = mix(ray, from_eye, max(1.0 - sqrt(rough + 1e-5), 0.0));
	}
	dir.x = -dir.x;  // PES's cubes are mirrored in x
	float lod = rough * 5.0;
	vec3 c = found == 0 ? textureLod(pes_mirror_0, dir, lod).rgb : found == 1 ? textureLod(pes_mirror_1, dir, lod).rgb
			: found == 2 ? textureLod(pes_mirror_2, dir, lod).rgb : found == 3 ? textureLod(pes_mirror_3, dir, lod).rgb
			: found == 4 ? textureLod(pes_mirror_4, dir, lod).rgb : textureLod(pes_mirror_5, dir, lod).rgb;
	return c * 4096.0 * intensity;  // stored as radiance / 2^12
}
