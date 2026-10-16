#pragma once

#include <stdio.h>
#include <stdlib.h>

#include <glad/gl.h>

// All the code for loading shaders lives in this struct.
struct Shader {
    GLuint program = 0;

    // Load a shader from a file
    static GLuint load_shader(const char* file_path, GLenum shader_type) {
        // Load and read the file
        FILE* file = fopen(file_path, "rb");
        if(!file) {
            printf("Failed to open file: %s\n", file_path);
            return 0;
        }
        fseek(file, 0, SEEK_END);
        long file_size = ftell(file);
        fseek(file, 0, SEEK_SET);
        char* file_content = (char*)malloc(file_size + 1);
        fread(file_content, file_size, 1, file);
        file_content[file_size] = '\0';
        fclose(file);

        // Create the shader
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
            printf("Shader \"%s\" compilation failed: %s\n", file_path, info_log);
            free(info_log);
            glDeleteShader(shader);
            return 0;
        }

        return shader;
    }

    // Load a program from a vertex and fragment shader
    static GLuint load_program(const char* vertex_shader_path, const char* fragment_shader_path) {
        GLuint vertex_shader = load_shader(vertex_shader_path, GL_VERTEX_SHADER);
        if(!vertex_shader) {
            printf("Failed to load vertex shader\n");
            return 0;
        }

        GLuint fragment_shader = load_shader(fragment_shader_path, GL_FRAGMENT_SHADER);
        if(!fragment_shader) {
            printf("Failed to load fragment shader\n");
            glDeleteShader(vertex_shader);
            return 0;
        }

        // Create the program, attach the 2 shaders and link the program
        GLuint program = glCreateProgram();
        glAttachShader(program, vertex_shader);
        glAttachShader(program, fragment_shader);
        glLinkProgram(program);

        // We no longer need the shaders; their source code has been compiled and linked into the program.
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
            printf("Linking %s & %s failed: %s\n", vertex_shader_path, fragment_shader_path, log);
            free(log);
            glDeleteProgram(program);
            return 0;
        }

        return program;
    }

    void create(const char* vertex_shader_path, const char* fragment_shader_path) {
        program = load_program(vertex_shader_path, fragment_shader_path);
    }

    void destroy() {
        if(program) glDeleteProgram(program);
        program = 0;
    }

    GLint get_uniform_location(const char* name) const {
        return glGetUniformLocation(program, name);
    }
};
