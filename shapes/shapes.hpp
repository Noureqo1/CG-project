#pragma once

#include "mesh.hpp"

// Each team member owns one shape. Every shape is built in local space,
// centered at the origin with a radius of about 1 and the y-axis pointing up.
// These functions must be called after the OpenGL context is created and GLAD is loaded.
Mesh create_star_mesh();
Mesh create_heart_mesh();
Mesh create_smiley_mesh();

// The basket of the catching game: a rectangle from (-1, -1) to (1, 1).
Mesh create_basket_mesh();
