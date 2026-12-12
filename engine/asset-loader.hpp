#pragma once

#include <stdio.h>
#include <string>
#include <unordered_map>

#include "deserialize-utils.hpp"

struct ShaderProgram;
struct Texture2D;
struct Sampler;
struct Mesh;
struct Material;

// An AssetLoader<T> keeps all the assets of type T (shaders, textures, samplers, meshes or materials) in a map from
// their name (as written in the scene file) to the asset. Everything is static, so there is one loader per asset type
// for the whole program (a singleton): components and systems call AssetLoader<T>::get(name) to find shared assets.
template<typename T>
class AssetLoader {
    static inline std::unordered_map<std::string, T*> assets;

public:
    // Loads every asset described in `data`, an object mapping each asset name to its description.
    // It is specialized for each asset type in asset-loader.cpp.
    static void deserialize(const json& data);

    // Adds an asset under a name. If there was already an asset with this name, it is destroyed and replaced.
    static void add(const std::string& name, T* asset) {
        auto it = assets.find(name);
        if(it != assets.end()) {
            it->second->destroy();
            delete it->second;
        }
        assets[name] = asset;
    }

    // Returns the asset with this name, or nullptr (with an error message) if there is none.
    static T* get(const std::string& name) {
        auto it = assets.find(name);
        if(it == assets.end()) {
            printf("Asset \"%s\" was not found\n", name.c_str());
            return nullptr;
        }
        return it->second;
    }

    static const std::unordered_map<std::string, T*>& get_all() { return assets; }

    // Destroys (frees the OpenGL objects of) and deletes every asset of this type.
    static void clear() {
        for(auto& [name, asset] : assets) {
            asset->destroy();
            delete asset;
        }
        assets.clear();
    }
};

template<> void AssetLoader<ShaderProgram>::deserialize(const json& data);
template<> void AssetLoader<Texture2D>::deserialize(const json& data);
template<> void AssetLoader<Sampler>::deserialize(const json& data);
template<> void AssetLoader<Mesh>::deserialize(const json& data);
template<> void AssetLoader<Material>::deserialize(const json& data);

// Loads all the assets in the scene file's "assets" section. The order matters: materials are loaded last,
// since they refer to shaders, textures and samplers by name.
void deserialize_all_assets(const json& assets);

// Frees every asset (called when the application closes).
void clear_all_assets();
