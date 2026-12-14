# Build & run commands for the project (Windows, MSVC + CMake + Ninja).
# Usage: make [target]   e.g. make run
#   make / make build   Configure (if needed) and build
#   make run            Build, then run the engine with the scene in CONFIG (from the project root)
#   make play           Build, then run the game (config/game.jsonc)
#   make configure      (Re)generate the CMake/Ninja build files
#   make clean          Delete the build folder
#   make rebuild        clean + build

# Run every recipe through cmd.exe so the MSVC environment script can be used.
SHELL := cmd.exe

# Override on the command line if Visual Studio is installed elsewhere, e.g.
#   make VCVARS="C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat"
VCVARS ?= C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat
BUILD_DIR ?= build
EXE := lab3.exe
# The scene file to load, e.g.  make run CONFIG=config/scene-ortho.jsonc
CONFIG ?= config/scene.jsonc

# Prefix that loads the MSVC compiler environment before running a command.
MSVC := call "$(VCVARS)" >nul 2>&1 &&

.PHONY: all configure build run play clean rebuild

all: build

configure:
	$(MSVC) cmake -B "$(BUILD_DIR)" -G Ninja

# Configure only if the build folder has not been generated yet (Ninja re-runs CMake by itself when CMakeLists.txt changes).
build:
	$(MSVC) (if not exist "$(BUILD_DIR)\build.ninja" cmake -B "$(BUILD_DIR)" -G Ninja) && cmake --build "$(BUILD_DIR)"

# The scene files use paths relative to the project root (assets/..., config/...), so the app runs from here.
run: build
	"$(BUILD_DIR)\$(EXE)" -c "$(CONFIG)"

# The game: the same engine with the game scene.
play: build
	"$(BUILD_DIR)\$(EXE)" -c config/game.jsonc

clean:
	if exist "$(BUILD_DIR)" rmdir /s /q "$(BUILD_DIR)"

rebuild: clean build
