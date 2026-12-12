#pragma once

#include <glad/gl.h>
#include <glm.hpp>

#include "../deserialize-utils.hpp"

// A sampler object holds the sampling options (filtering, wrapping, ...).
// It is bound to a texture unit and overrides the options stored in the texture bound to the same unit,
// so one texture can be sampled differently by different materials.
struct Sampler {
    GLuint name = 0;

    void create() { glGenSamplers(1, &name); }

    void bind(GLuint texture_unit) const { glBindSampler(texture_unit, name); }
    static void unbind(GLuint texture_unit) { glBindSampler(texture_unit, 0); }

    void set(GLenum parameter, GLint value) const { glSamplerParameteri(name, parameter, value); }
    void set(GLenum parameter, GLfloat value) const { glSamplerParameterf(name, parameter, value); }
    void set(GLenum parameter, const glm::vec4& value) const { glSamplerParameterfv(name, parameter, &value[0]); }

    // Creates the sampler and reads its parameters, e.g.
    // {"MIN_FILTER": "GL_LINEAR_MIPMAP_LINEAR", "MAG_FILTER": "GL_LINEAR", "WRAP_S": "GL_REPEAT", "BORDER_COLOR": [1, 0, 0, 1]}
    // Each key is the parameter name without its "GL_TEXTURE_" prefix.
    void deserialize(const json& data);

    void destroy() {
        if(name) glDeleteSamplers(1, &name);
        name = 0;
    }
};
