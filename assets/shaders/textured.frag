#version 330 core

// Textured material: the texture color multiplied by the vertex color and the tint.

in Varyings {
    vec4 color;
    vec2 tex_coord;
} fs_in;

out vec4 frag_color;

uniform vec4 tint;
uniform sampler2D tex;        // The texture, read through texture unit 0 with the material's sampler
uniform float alphaThreshold; // Fragments more transparent than this are thrown away

void main() {
    frag_color = texture(tex, fs_in.tex_coord) * fs_in.color * tint;
    // discard stops this fragment: it writes neither color nor depth. This gives cut-outs with sharp edges
    // without blending (so they don't need to be sorted).
    if(frag_color.a < alphaThreshold) discard;
}
