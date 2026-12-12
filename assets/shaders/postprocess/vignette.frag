#version 330 core

// Darkens the image towards its edges.

in vec2 tex_coord;
out vec4 frag_color;

uniform sampler2D tex;
uniform vec2 screen_size;
uniform float strength = 0.6; // How dark the corners get (0 = no effect, 1 = black)
uniform float radius = 0.4;   // Distance from the center where the darkening starts

void main() {
    vec4 color = texture(tex, tex_coord);
    // Distance from the center of the screen. The x axis is scaled by the aspect ratio so the vignette is a circle.
    vec2 from_center = tex_coord - 0.5;
    from_center.x *= screen_size.x / screen_size.y;
    float dist = length(from_center);
    float darkening = smoothstep(radius, radius + 0.6, dist) * strength;
    frag_color = vec4(color.rgb * (1.0 - darkening), 1.0);
}
