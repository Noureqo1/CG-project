#include "shader-program.hpp"

#include <stdio.h>
#include <stdlib.h>

// Load a shader from a file and compile it. Returns 0 on failure.
static GLuint load_shader(const std::string& file_path, GLenum shader_type) {
    FILE* file = fopen(file_path.c_str(), "rb");
    if(!file) {
        printf("Failed to open shader file: %s\n", file_path.c_str());
        return 0;
    }
    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    fseek(file, 0, SEEK_SET);
    char* file_content = (char*)malloc(file_size + 1);
    fread(file_content, file_size, 1, file);
    file_content[file_size] = '\0';
    fclose(file);

    GLuint shader = glCreateShader(shader_type);
    glShaderSource(shader, 1, &file_content, NULL);
    glCompileShader(shader);
    free(file_content);

    // Check if we have compilation errors
    int success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if(!success) {
        int log_length;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &log_length);
        GLchar* info_log = (GLchar*)malloc(log_length * sizeof(GLchar));
        glGetShaderInfoLog(shader, log_length, NULL, info_log);
        printf("Shader \"%s\" compilation failed: %s\n", file_path.c_str(), info_log);
        free(info_log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

bool ShaderProgram::create(const std::string& vertex_shader_path, const std::string& fragment_shader_path) {
    GLuint vertex_shader = load_shader(vertex_shader_path, GL_VERTEX_SHADER);
    if(!vertex_shader) return false;

    GLuint fragment_shader = load_shader(fragment_shader_path, GL_FRAGMENT_SHADER);
    if(!fragment_shader) {
        glDeleteShader(vertex_shader);
        return false;
    }

    // Create the program, attach the 2 shaders and link the program
    program = glCreateProgram();
    glAttachShader(program, vertex_shader);
    glAttachShader(program, fragment_shader);
    glLinkProgram(program);

    // We no longer need the shaders; their code has been linked into the program.
    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);

    // Check if we have linking errors
    int success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if(!success) {
        int log_length;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &log_length);
        char* log = (char*)malloc(log_length * sizeof(char));
        glGetProgramInfoLog(program, log_length, NULL, log);
        printf("Linking %s & %s failed: %s\n", vertex_shader_path.c_str(), fragment_shader_path.c_str(), log);
        free(log);
        glDeleteProgram(program);
        program = 0;
        return false;
    }
    uniform_locations.clear();
    return true;
}

bool ShaderProgram::deserialize(const json& data) {
    if(!data.is_object() || !data.contains("vs") || !data.contains("fs")) {
        printf("A shader must have a \"vs\" and an \"fs\" path\n");
        return false;
    }
    return create(data["vs"].get<std::string>(), data["fs"].get<std::string>());
}

GLint ShaderProgram::get_uniform_location(const std::string& name) {
    auto it = uniform_locations.find(name);
    if(it != uniform_locations.end()) return it->second;
    GLint location = glGetUniformLocation(program, name.c_str());
    uniform_locations[name] = location;
    return location;
}

void ShaderProgram::set_from_json(const json& uniforms) {
    if(!uniforms.is_object()) return;
    for(auto& [name, value] : uniforms.items()) {
        if(value.is_boolean()) set(name, (GLint)value.get<bool>());
        else if(value.is_number()) set(name, value.get<GLfloat>());
        else if(value.is_array() && value.size() == 2) set(name, value.get<glm::vec2>());
        else if(value.is_array() && value.size() == 3) set(name, value.get<glm::vec3>());
        else if(value.is_array() && value.size() == 4) set(name, value.get<glm::vec4>());
        else printf("Unsupported value for uniform \"%s\"\n", name.c_str());
    }
}

void ShaderProgram::destroy() {
    if(program) glDeleteProgram(program);
    program = 0;
    uniform_locations.clear();
}
