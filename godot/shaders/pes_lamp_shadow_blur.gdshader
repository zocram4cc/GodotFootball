// The four lamps' shadows blurred and put together to what is left of the light: modelShadow_blur_* and the grass shader of PesShaders_dx11.fsop.
shader_type canvas_item;
render_mode unshaded, blend_disabled;

const float WEIGHTS[3] = {4.0, 2.0, 1.0};
const float ALL_WEIGHTS = 10.0;  // of one direction
const float DARKER = 2.0;

uniform sampler2D bodies : filter_linear, repeat_disable;
uniform vec2 reach = vec2(0.002);  // from the middle to the outermost of the five samples, of one lamp's quarter

void fragment() {
	float shade = 0.0;
	for (int y = -2; y <= 2; y++) {
		for (int x = -2; x <= 2; x++) {
			vec2 at = clamp(UV + vec2(float(x), float(y)) * 0.5 * reach, vec2(0.001), vec2(0.999)) * 0.5;
			float lamps = textureLod(bodies, at, 0.0).r + textureLod(bodies, at + vec2(0.5, 0.0), 0.0).r
					+ textureLod(bodies, at + vec2(0.0, 0.5), 0.0).r + textureLod(bodies, at + vec2(0.5), 0.0).r;
			shade += lamps * WEIGHTS[abs(x)] * WEIGHTS[abs(y)];
		}
	}
	COLOR = vec4(vec3(clamp(1.0 - DARKER * shade / (ALL_WEIGHTS * ALL_WEIGHTS), 0.0, 1.0)), 1.0);
}
