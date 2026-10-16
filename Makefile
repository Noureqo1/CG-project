# Build & run commands for the project (Windows, MSVC + CMake + Ninja).
# Usage: make [target]   e.g. make run
#   make / make build   Configure (if needed) and build
#   make run            Build, then run the app from the build folder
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

# Prefix that loads the MSVC compiler environment before running a command.
MSVC := call "$(VCVARS)" >nul 2>&1 &&

.PHONY: all configure build run clean rebuild

all: build

configure:
	$(MSVC) cmake -B "$(BUILD_DIR)" -G Ninja

# Configure only if the build folder has not been generated yet (Ninja re-runs CMake by itself when CMakeLists.txt changes).
build:
	$(MSVC) (if not exist "$(BUILD_DIR)\build.ninja" cmake -B "$(BUILD_DIR)" -G Ninja) && cmake --build "$(BUILD_DIR)"

# The app loads shaders from ../shaders, so it must run from inside the build folder.
run: build
	cd /d "$(BUILD_DIR)" && $(EXE)

clean:
	if exist "$(BUILD_DIR)" rmdir /s /q "$(BUILD_DIR)"

rebuild: clean build
