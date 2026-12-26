// A picture of the match held while PES changes its camera. What the viewport keeps in its alpha channel is no cover: only the fade is.
shader_type canvas_item;

uniform float cover = 1.0;

void fragment() {
	COLOR = vec4(texture(TEXTURE, UV).rgb, cover);
}
