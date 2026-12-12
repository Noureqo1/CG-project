#version 330 core

// Imitates a cheap lens that bends red, green and blue light differently:
// the red and blue channels are read slightly shifted away from / towards the center.

in vec2 tex_coord;
out vec4 frag_color;

uniform sampler2D tex;
uniform vec2 screen_size;
uniform float strength = 4.0; // The largest shift, in pixels (reached at the edges of the screen)

void main() {
    vec2 direction = tex_coord - 0.5;                  // Pointing away from the center, longer near the edges
    vec2 offset = direction * 2.0 * strength / screen_size; // Convert pixels to texture coordinates
    float r = texture(tex, tex_coord + offset).r;
    float g = texture(tex, tex_coord).g;
    float b = texture(tex, tex_coord - offset).b;
    frag_color = vec4(r, g, b, 1.0);
}
