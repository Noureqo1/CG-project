#include "component-deserializer.hpp"

#include <stdio.h>

#include "camera.hpp"
#include "mesh-renderer.hpp"
#include "free-camera-controller.hpp"
#include "movement.hpp"

Component* create_component(const std::string& type) {
    if(type == "Camera") return new CameraComponent();
    if(type == "Mesh Renderer") return new MeshRendererComponent();
    if(type == "Free Camera Controller") return new FreeCameraControllerComponent();
    if(type == "Movement") return new MovementComponent();
    printf("Unknown component type \"%s\"\n", type.c_str());
    return nullptr;
}
