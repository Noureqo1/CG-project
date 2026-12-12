#pragma once

#include <string>

#include "mesh.hpp"

namespace mesh_utils {
    // Loads a mesh from an OBJ file (positions, texture coordinates, normals and vertex colors if present).
    // Returns nullptr (and prints an error) on failure.
    Mesh* load_obj(const std::string& path);

    // Creates one of the meshes built into the engine:
    //   "cube"   1x1x1 cube centered at the origin
    //   "sphere" UV sphere of radius 1 (also used for the sky)
    //   "plane"  1x1 plane on the XZ plane facing +Y
    //   "star", "heart", "smiley"  the team's Phase 1 shapes (flat, on the XY plane facing +Z)
    // Returns nullptr if the name is unknown.
    Mesh* create_builtin(const std::string& name);

    // Loads a mesh from a scene file value: "builtin:<name>" or a path to an OBJ file.
    Mesh* load(const std::string& value);
}
