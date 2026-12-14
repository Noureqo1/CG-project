#pragma once

#include <functional>
#include <string>

class Component;

// Creates an empty component from its type name in the scene file:
//   "Camera", "Mesh Renderer", "Free Camera Controller", "Movement", "Collider", "Character Controller",
//   or any type added with register_component_type.
// Returns nullptr (and prints an error) if the type is unknown.
Component* create_component(const std::string& type);

// Lets code outside the engine (e.g. a game) add its own component types without editing the engine.
// Once registered, create_component(name) calls `factory` to create the component.
void register_component_type(const std::string& name, std::function<Component*()> factory);
