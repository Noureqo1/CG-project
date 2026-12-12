#version 330 core

// Blurs the image along lines going out of the screen center, like a zoom/speed effect.

in vec2 tex_coord;
out vec4 frag_color;

uniform sampler2D tex;
uniform float strength = 0.08; // How far towards the center we sample (as a fraction of the distance)

#define SAMPLES 16

void main() {
    vec2 to_center = vec2(0.5) - tex_coord;
    vec3 sum = vec3(0.0);
    // Average SAMPLES pixels between this pixel and a point a bit closer to the center.
    // Pixels near the center move little, so they stay sharp; pixels near the edges get blurred more.
    for(int i = 0; i < SAMPLES; i++) {
        float t = strength * float(i) / float(SAMPLES - 1);
        sum += texture(tex, tex_coord + to_center * t).rgb;
    }
    frag_color = vec4(sum / float(SAMPLES), 1.0);
}
