#pragma once

#include <string>

class Component;

// Creates an empty component from its type name in the scene file:
//   "Camera", "Mesh Renderer", "Free Camera Controller", "Movement"
// Returns nullptr (and prints an error) if the type is unknown. To add a new component type, add it here.
Component* create_component(const std::string& type);
