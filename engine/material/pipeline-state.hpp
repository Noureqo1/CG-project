#pragma once

#include <glad/gl.h>
#include <glm.hpp>

#include "../deserialize-utils.hpp"

// The configuration of the fixed-function parts of the OpenGL pipeline used while drawing with a material.
struct PipelineState {
    // Face culling: skip triangles whose winding (as seen by the camera) marks them as back (or front) faces.
    struct {
        bool enabled = false;
        GLenum culled_face = GL_BACK; // Which faces to skip: GL_BACK, GL_FRONT or GL_FRONT_AND_BACK
        GLenum front_face = GL_CCW;   // Which winding order is considered "front": GL_CCW or GL_CW
    } face_culling;

    // Depth testing: keep a fragment only if its depth passes the comparison with the depth already in the buffer.
    struct {
        bool enabled = false;
        GLenum function = GL_LEQUAL;
    } depth_testing;

    // Blending: final color = equation(source_factor * new color, destination_factor * color already in the buffer).
    struct {
        bool enabled = false;
        GLenum equation = GL_FUNC_ADD;
        GLenum source_factor = GL_SRC_ALPHA;
        GLenum destination_factor = GL_ONE_MINUS_SRC_ALPHA;
        glm::vec4 constant_color = glm::vec4(0.0f, 0.0f, 0.0f, 0.0f); // Used by the GL_CONSTANT_* factors
    } blending;

    // Masks: which channels of the color buffer, and whether the depth buffer, can be written.
    glm::bvec4 color_mask = glm::bvec4(true, true, true, true);
    bool depth_mask = true;

    // Applies this state to OpenGL. Every option is set (enabled or disabled), so no state leaks from the previous draw call.
    void setup() const;

    // Reads the state from the scene file, e.g.
    // {"faceCulling": {"enabled": true, "culledFace": "GL_BACK", "frontFace": "GL_CCW"},
    //  "depthTesting": {"enabled": true, "function": "GL_LEQUAL"},
    //  "blending": {"enabled": true, "equation": "GL_FUNC_ADD", "sourceFactor": "GL_SRC_ALPHA",
    //               "destinationFactor": "GL_ONE_MINUS_SRC_ALPHA", "constantColor": [0, 0, 0, 0]},
    //  "colorMask": [true, true, true, true], "depthMask": true}
    void deserialize(const json& data);
};
