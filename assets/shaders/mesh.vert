#version 330 core

// The vertex shader shared by the tinted and textured materials.

// The attributes read from the vertex buffer. The locations match ATTRIB_LOC_* in engine/mesh/mesh.hpp.
layout(location = 0) in vec3 position;
layout(location = 1) in vec4 color;
layout(location = 2) in vec2 tex_coord;
layout(location = 3) in vec3 normal; // Not used yet (it will be used for lighting)

// The varyings sent to the fragment shader (interpolated over each triangle).
out Varyings {
    vec4 color;
    vec2 tex_coord;
} vs_out;

// The combined Model-View-Projection matrix: local space -> clip space.
uniform mat4 MVP;

void main() {
    gl_Position = MVP * vec4(position, 1.0);
    vs_out.color = color;
    vs_out.tex_coord = tex_coord;
}
