// The men's shadows in lamp light, as the grass takes them (docs/render/pes-render-PlanarShadow.md). Made by res://match/pes_lamp_shadows.gd.
global uniform sampler2D pes_lamp_shadow : filter_linear, repeat_disable;
global uniform vec4 pes_lamp_shadow_area;  // the ground it covers: middle x and z, half its extent along x and z, metres; no extent: there is none

float pes_lamp_light(vec2 ground) {
	vec2 at = (ground - pes_lamp_shadow_area.xy) / max(pes_lamp_shadow_area.zw, vec2(1e-3));
	if (pes_lamp_shadow_area.z <= 0.0 || max(abs(at.x), abs(at.y)) >= 1.0) {
		return 1.0;
	}
	return textureLod(pes_lamp_shadow, at * 0.5 + 0.5, 0.0).r;
}
