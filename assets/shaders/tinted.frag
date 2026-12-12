#version 330 core

// Tinted material: the vertex color multiplied by a uniform tint color.

in Varyings {
    vec4 color;
    vec2 tex_coord;
} fs_in;

out vec4 frag_color;

uniform vec4 tint;

void main() {
    frag_color = fs_in.color * tint;
}
