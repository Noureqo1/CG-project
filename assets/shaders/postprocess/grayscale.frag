#version 330 core

// Removes the colors: each pixel becomes its luminance (perceived brightness).

in vec2 tex_coord;
out vec4 frag_color;

uniform sampler2D tex;
uniform float strength = 1.0; // 0 = original colors, 1 = fully gray

void main() {
    vec4 color = texture(tex, tex_coord);
    // The eye is most sensitive to green and least to blue, hence these weights (Rec. 709).
    float luminance = dot(color.rgb, vec3(0.2126, 0.7152, 0.0722));
    frag_color = vec4(mix(color.rgb, vec3(luminance), strength), 1.0);
}
