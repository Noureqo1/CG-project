#include "sampler.hpp"

void Sampler::deserialize(const json& data) {
    create();
    // Default options, used for any parameter the file does not set.
    set(GL_TEXTURE_MIN_FILTER, (GLint)GL_LINEAR_MIPMAP_LINEAR);
    set(GL_TEXTURE_MAG_FILTER, (GLint)GL_LINEAR);
    set(GL_TEXTURE_WRAP_S, (GLint)GL_REPEAT);
    set(GL_TEXTURE_WRAP_T, (GLint)GL_REPEAT);

    if(!data.is_object()) return;
    for(auto& [key, value] : data.items()) {
        GLenum parameter = gl_enum_from_name("GL_TEXTURE_" + key, GL_NONE);
        if(parameter == GL_NONE) continue;
        if(value.is_string()) set(parameter, (GLint)gl_enum_from_name(value.get<std::string>(), GL_NONE)); // e.g. GL_LINEAR
        else if(value.is_number()) set(parameter, value.get<GLfloat>());                                     // e.g. LOD values
        else if(value.is_array()) set(parameter, value.get<glm::vec4>());                                    // e.g. the border color
    }
}
