#pragma once

#include <string>
#include <unordered_map>

#include <glad/gl.h>
#include <glm.hpp>

#include "../deserialize-utils.hpp"

// A shader program (vertex + fragment shader) with helpers to send uniforms.
// Uniform locations are cached in a map so glGetUniformLocation is called only once per uniform name.
struct ShaderProgram {
    GLuint program = 0;
    std::unordered_map<std::string, GLint> uniform_locations;

    // Compiles both shader files and links them into a program. Returns false (and prints the error) on failure.
    bool create(const std::string& vertex_shader_path, const std::string& fragment_shader_path);

    // Reads {"vs": "path.vert", "fs": "path.frag"} from the scene file and creates the program.
    bool deserialize(const json& data);

    void use() const { glUseProgram(program); }

    GLint get_uniform_location(const std::string& name);

    // Uniform setters. They do nothing if the shader has no uniform with this name (location -1).
    void set(const std::string& name, GLint value)            { glUniform1i(get_uniform_location(name), value); }
    void set(const std::string& name, GLfloat value)          { glUniform1f(get_uniform_location(name), value); }
    void set(const std::string& name, const glm::vec2& value) { glUniform2fv(get_uniform_location(name), 1, &value[0]); }
    void set(const std::string& name, const glm::vec3& value) { glUniform3fv(get_uniform_location(name), 1, &value[0]); }
    void set(const std::string& name, const glm::vec4& value) { glUniform4fv(get_uniform_location(name), 1, &value[0]); }
    void set(const std::string& name, const glm::mat4& value) { glUniformMatrix4fv(get_uniform_location(name), 1, GL_FALSE, &value[0][0]); }

    // Sets uniforms from a JSON object such as {"strength": 0.5, "color": [1, 0, 0]}:
    // a number becomes a float, a boolean an int, and an array of 2/3/4 numbers a vec2/vec3/vec4.
    void set_from_json(const json& uniforms);

    void destroy();
};
