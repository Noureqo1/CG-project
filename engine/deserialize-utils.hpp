#pragma once

// Helpers used by every deserialize() function to read values from the scene file (JSON).

#include <string>

#include <glad/gl.h>
#include <glm.hpp>
#include <json/json.hpp>

using json = nlohmann::json;

// This teaches nlohmann::json how to read glm vectors, so we can write `data.value("position", glm::vec3(0))`.
// A vector can be written as an array ([1, 2, 3]) or as a single number (2 -> (2, 2, 2)).
// It is found by the json library through argument-dependent lookup, so it must live in the glm namespace.
namespace glm {
    template<length_t L, typename T, qualifier Q>
    void from_json(const nlohmann::json& data, vec<L, T, Q>& v) {
        if(data.is_number() || data.is_boolean()) {
            v = vec<L, T, Q>(data.get<T>());
            return;
        }
        for(length_t i = 0; i < L && i < (length_t)data.size(); i++) {
            v[i] = data[i].get<T>();
        }
    }
}

// Converts the name of an OpenGL constant (e.g. "GL_LEQUAL") to its value.
// Returns `fallback` (and prints an error) if the name is unknown.
GLenum gl_enum_from_name(const std::string& name, GLenum fallback);

// Reads data[key] as the name of an OpenGL constant. Returns `fallback` if the key is missing.
GLenum read_gl_enum(const json& data, const char* key, GLenum fallback);

// Reads an angle (or a vector of angles) written in degrees in the file and returns it in radians.
template<typename T>
T read_degrees(const json& data, const char* key, T fallback_in_degrees) {
    return glm::radians(data.value(key, fallback_in_degrees));
}
