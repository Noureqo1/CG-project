#include "texture2d.hpp"

#include <stdio.h>

#include <stb/stb_image.h>

Texture2D* texture_utils::load_image(const std::string& path, bool generate_mipmap) {
    // Images are stored from the top row to the bottom row, but OpenGL expects the first row to be the bottom one
    // (texture coordinate v = 0 at the bottom), so we flip the image while loading it.
    stbi_set_flip_vertically_on_load(true);
    int width, height, channels;
    // We always ask for 4 channels (RGBA), whatever the file contains.
    unsigned char* pixels = stbi_load(path.c_str(), &width, &height, &channels, 4);
    if(!pixels) {
        printf("Failed to load image \"%s\": %s\n", path.c_str(), stbi_failure_reason());
        return nullptr;
    }

    Texture2D* texture = new Texture2D();
    texture->size = glm::ivec2(width, height);
    glGenTextures(1, &texture->name);
    glBindTexture(GL_TEXTURE_2D, texture->name);
    // Each row of an RGBA8 image is a multiple of 4 bytes, which matches OpenGL's default unpack alignment.
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    // Mipmaps are smaller copies of the image (1/2, 1/4, ...), used when the texture is far away to avoid aliasing.
    if(generate_mipmap) glGenerateMipmap(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, 0);

    stbi_image_free(pixels);
    return texture;
}

Texture2D* texture_utils::empty(GLenum internal_format, glm::ivec2 size) {
    // glTexImage2D needs a format and a type even when there is no data, and they must match the internal format.
    bool is_depth = internal_format == GL_DEPTH_COMPONENT16 || internal_format == GL_DEPTH_COMPONENT24 || internal_format == GL_DEPTH_COMPONENT32F;
    GLenum format = is_depth ? GL_DEPTH_COMPONENT : GL_RGBA;
    GLenum type = is_depth ? GL_FLOAT : GL_UNSIGNED_BYTE;

    Texture2D* texture = new Texture2D();
    texture->size = size;
    glGenTextures(1, &texture->name);
    glBindTexture(GL_TEXTURE_2D, texture->name);
    glTexImage2D(GL_TEXTURE_2D, 0, internal_format, size.x, size.y, 0, format, type, nullptr);
    // There are no mipmaps, so the texture's own filter must not use them (a sampler usually overrides this anyway).
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);
    return texture;
}
