#include "pipeline-state.hpp"

void PipelineState::setup() const {
    if(face_culling.enabled) {
        glEnable(GL_CULL_FACE);
        glCullFace(face_culling.culled_face);
        glFrontFace(face_culling.front_face);
    } else {
        glDisable(GL_CULL_FACE);
    }

    if(depth_testing.enabled) {
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(depth_testing.function);
    } else {
        glDisable(GL_DEPTH_TEST);
    }

    if(blending.enabled) {
        glEnable(GL_BLEND);
        glBlendEquation(blending.equation);
        glBlendFunc(blending.source_factor, blending.destination_factor);
        glBlendColor(blending.constant_color.r, blending.constant_color.g, blending.constant_color.b, blending.constant_color.a);
    } else {
        glDisable(GL_BLEND);
    }

    glColorMask(color_mask.r, color_mask.g, color_mask.b, color_mask.a);
    glDepthMask(depth_mask);
}

void PipelineState::deserialize(const json& data) {
    if(!data.is_object()) return;

    if(data.contains("faceCulling")) {
        const json& culling = data["faceCulling"];
        face_culling.enabled = culling.value("enabled", face_culling.enabled);
        face_culling.culled_face = read_gl_enum(culling, "culledFace", face_culling.culled_face);
        face_culling.front_face = read_gl_enum(culling, "frontFace", face_culling.front_face);
    }

    if(data.contains("depthTesting")) {
        const json& depth = data["depthTesting"];
        depth_testing.enabled = depth.value("enabled", depth_testing.enabled);
        depth_testing.function = read_gl_enum(depth, "function", depth_testing.function);
    }

    if(data.contains("blending")) {
        const json& blend = data["blending"];
        blending.enabled = blend.value("enabled", blending.enabled);
        blending.equation = read_gl_enum(blend, "equation", blending.equation);
        blending.source_factor = read_gl_enum(blend, "sourceFactor", blending.source_factor);
        blending.destination_factor = read_gl_enum(blend, "destinationFactor", blending.destination_factor);
        blending.constant_color = blend.value("constantColor", blending.constant_color);
    }

    color_mask = data.value("colorMask", color_mask);
    depth_mask = data.value("depthMask", depth_mask);
}
