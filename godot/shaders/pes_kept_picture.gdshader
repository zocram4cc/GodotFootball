// A picture of the match held while PES changes its camera. What the viewport keeps in its alpha channel is no cover: only the fade (modulate) is.
shader_type canvas_item;

void fragment() {
	COLOR = vec4(texture(TEXTURE, UV).rgb, 1.0);
}
