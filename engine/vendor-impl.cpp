// The single-header libraries contain their implementation in the header too, behind a macro.
// The implementation must be compiled exactly once in the whole program, so it is done here and nowhere else.

#define STB_IMAGE_IMPLEMENTATION
#include <stb/stb_image.h>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb/stb_image_write.h>

#define TINYOBJLOADER_IMPLEMENTATION
#include <tinyobj/tiny_obj_loader.h>
