#pragma once

#include <string>

#include <glad/gl.h>
#include <glm.hpp>

// A 2D texture: an image stored on the GPU. How it is sampled (filtering, wrapping) is defined by a separate Sampler.
struct Texture2D {
    GLuint name = 0;
    glm::ivec2 size = glm::ivec2(0, 0);

    void bind() const { glBindTexture(GL_TEXTURE_2D, name); }
    static void unbind() { glBindTexture(GL_TEXTURE_2D, 0); }

    void destroy() {
        if(name) glDeleteTextures(1, &name);
        name = 0;
    }
};

namespace texture_utils {
    // Loads an image file (PNG, JPG, ...) into a new RGBA8 texture and generates its mipmaps.
    // Returns nullptr (and prints an error) on failure.
    Texture2D* load_image(const std::string& path, bool generate_mipmap = true);

    // Creates a texture with no content, used as a framebuffer attachment (e.g. GL_RGBA8 for color, GL_DEPTH_COMPONENT24 for depth).
    Texture2D* empty(GLenum internal_format, glm::ivec2 size);
}
