#include "system.hpp"

#include <stdio.h>

#include "movement-system.hpp"
#include "free-camera-controller-system.hpp"

System* create_system(const std::string& type) {
    if(type == "movement") return new MovementSystem();
    if(type == "free-camera-controller") return new FreeCameraControllerSystem();
    printf("Unknown system type \"%s\"\n", type.c_str());
    return nullptr;
}
