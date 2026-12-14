#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fstream>
#include <string>

#include "engine/application.hpp"
#include "game/register-game.hpp"

// Usage: lab3.exe [-c <config file>] [-f <frames>] [-s <screenshot.png>]
//   -c  The scene/config file to load (default: config/scene.jsonc). Paths inside it are relative to the working
//       directory, so run the program from the project root.
//   -f  Close after rendering this many frames (useful for testing).
//   -s  With -f, save the last frame to this PNG file.
int main(int argc, char** argv) {
    std::string config_path = "config/scene.jsonc";
    int run_for_frames = 0;
    std::string screenshot_path;

    for(int i = 1; i < argc; i++) {
        if(strcmp(argv[i], "-c") == 0 && i + 1 < argc) config_path = argv[++i];
        else if(strcmp(argv[i], "-f") == 0 && i + 1 < argc) run_for_frames = atoi(argv[++i]);
        else if(strcmp(argv[i], "-s") == 0 && i + 1 < argc) screenshot_path = argv[++i];
        else {
            printf("Usage: %s [-c <config file>] [-f <frames>] [-s <screenshot.png>]\n", argv[0]);
            return 1;
        }
    }

    // Read the config file. Comments (// and /* */) are allowed in it, so the scene files can be documented.
    std::ifstream file(config_path);
    if(!file) {
        printf("Failed to open the config file \"%s\" (run the program from the project root)\n", config_path.c_str());
        return 1;
    }
    json config;
    try {
        config = json::parse(file, nullptr, /*allow_exceptions=*/true, /*ignore_comments=*/true);
    } catch(const json::parse_error& error) {
        printf("Failed to parse the config file \"%s\": %s\n", config_path.c_str(), error.what());
        return 1;
    }

    // The game's components and systems are added to the engine's factories before the scene is loaded.
    register_game_types();

    Application app(config);
    return app.run(run_for_frames, screenshot_path);
}
