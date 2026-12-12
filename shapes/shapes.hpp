#pragma once

#include "engine/mesh/mesh.hpp"

// Each team member owns one shape. Every shape is built in local space,
// centered at the origin with a radius of about 1 and the y-axis pointing up.
// These functions must be called after the OpenGL context is created and GLAD is loaded.
Mesh create_star_mesh();
Mesh create_heart_mesh();
Mesh create_smiley_mesh();

