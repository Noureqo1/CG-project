#include "deserialize-utils.hpp"

#include <stdio.h>
#include <unordered_map>

// All the OpenGL constants that the scene file may use (pipeline states and sampler parameters).
#define GL_NAME(x) { #x, x }
static const std::unordered_map<std::string, GLenum> gl_enum_names = {
    // Comparison functions (depth testing)
    GL_NAME(GL_NEVER), GL_NAME(GL_LESS), GL_NAME(GL_EQUAL), GL_NAME(GL_LEQUAL),
    GL_NAME(GL_GREATER), GL_NAME(GL_NOTEQUAL), GL_NAME(GL_GEQUAL), GL_NAME(GL_ALWAYS),
    // Faces (face culling)
    GL_NAME(GL_FRONT), GL_NAME(GL_BACK), GL_NAME(GL_FRONT_AND_BACK), GL_NAME(GL_CW), GL_NAME(GL_CCW),
    // Blend equations
    GL_NAME(GL_FUNC_ADD), GL_NAME(GL_FUNC_SUBTRACT), GL_NAME(GL_FUNC_REVERSE_SUBTRACT), GL_NAME(GL_MIN), GL_NAME(GL_MAX),
    // Blend factors
    GL_NAME(GL_ZERO), GL_NAME(GL_ONE),
    GL_NAME(GL_SRC_COLOR), GL_NAME(GL_ONE_MINUS_SRC_COLOR), GL_NAME(GL_DST_COLOR), GL_NAME(GL_ONE_MINUS_DST_COLOR),
    GL_NAME(GL_SRC_ALPHA), GL_NAME(GL_ONE_MINUS_SRC_ALPHA), GL_NAME(GL_DST_ALPHA), GL_NAME(GL_ONE_MINUS_DST_ALPHA),
    GL_NAME(GL_CONSTANT_COLOR), GL_NAME(GL_ONE_MINUS_CONSTANT_COLOR), GL_NAME(GL_CONSTANT_ALPHA), GL_NAME(GL_ONE_MINUS_CONSTANT_ALPHA),
    GL_NAME(GL_SRC_ALPHA_SATURATE),
    // Sampler parameters and their values
    GL_NAME(GL_TEXTURE_MIN_FILTER), GL_NAME(GL_TEXTURE_MAG_FILTER),
    GL_NAME(GL_TEXTURE_WRAP_S), GL_NAME(GL_TEXTURE_WRAP_T), GL_NAME(GL_TEXTURE_WRAP_R),
    GL_NAME(GL_TEXTURE_MIN_LOD), GL_NAME(GL_TEXTURE_MAX_LOD), GL_NAME(GL_TEXTURE_LOD_BIAS), GL_NAME(GL_TEXTURE_BORDER_COLOR),
    GL_NAME(GL_NEAREST), GL_NAME(GL_LINEAR),
    GL_NAME(GL_NEAREST_MIPMAP_NEAREST), GL_NAME(GL_LINEAR_MIPMAP_NEAREST),
    GL_NAME(GL_NEAREST_MIPMAP_LINEAR), GL_NAME(GL_LINEAR_MIPMAP_LINEAR),
    GL_NAME(GL_REPEAT), GL_NAME(GL_MIRRORED_REPEAT), GL_NAME(GL_CLAMP_TO_EDGE), GL_NAME(GL_CLAMP_TO_BORDER),
};
#undef GL_NAME

GLenum gl_enum_from_name(const std::string& name, GLenum fallback) {
    auto it = gl_enum_names.find(name);
    if(it == gl_enum_names.end()) {
        printf("Unknown OpenGL constant \"%s\" in the scene file\n", name.c_str());
        return fallback;
    }
    return it->second;
}

GLenum read_gl_enum(const json& data, const char* key, GLenum fallback) {
    if(!data.is_object() || !data.contains(key)) return fallback;
    return gl_enum_from_name(data[key].get<std::string>(), fallback);
}
