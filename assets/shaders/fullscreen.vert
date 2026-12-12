#version 330 core

// Draws one triangle that covers the whole screen, used by the post-processing effects.
// No vertex buffer is needed: the 3 vertices are made up from gl_VertexID (0, 1, 2).
// The triangle goes past the screen corners; the parts outside are clipped away, leaving exactly the screen.
//
//   (-1,3)
//     |\
//     |  \
//     |----\  <- the screen is the square from (-1,-1) to (1,1)
//     |    | \
//     |____|___\
//   (-1,-1)     (3,-1)

out vec2 tex_coord;

void main() {
    const vec2 positions[3] = vec2[3](vec2(-1.0, -1.0), vec2(3.0, -1.0), vec2(-1.0, 3.0));
    vec2 position = positions[gl_VertexID];
    gl_Position = vec4(position, 0.0, 1.0);
    // Map clip coordinates [-1, 1] to texture coordinates [0, 1]
    tex_coord = position * 0.5 + 0.5;
}
