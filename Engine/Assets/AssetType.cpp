#include "Engine/Assets/AssetType.h"

#include <algorithm>
#include <cctype>
#include <initializer_list>

namespace forge {

AssetType ClassifyAsset(const std::string& input) {
    std::string ext = input;
    const auto dot = ext.find_last_of('.');
    if (dot != std::string::npos) ext = ext.substr(dot + 1);
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return std::tolower(c); });

    auto in = [&](std::initializer_list<const char*> list) {
        for (const char* e : list)
            if (ext == e) return true;
        return false;
    };
    if (in({"obj", "gltf", "glb", "iqm", "vox", "m3d", "fbx"})) return AssetType::Model;
    if (in({"png", "jpg", "jpeg", "bmp", "tga", "dds", "hdr", "gif"})) return AssetType::Texture;
    if (in({"wav", "ogg", "mp3", "flac", "xm", "mod"})) return AssetType::Audio;
    if (in({"forgemat"})) return AssetType::Material;
    if (in({"forgescene"})) return AssetType::Scene;
    if (in({"forgeprefab"})) return AssetType::Prefab;
    if (in({"forge"})) return AssetType::ForgeScript;
    if (in({"cpp", "h", "hpp", "c", "lua", "py", "txt"})) return AssetType::Script;
    return AssetType::Unknown;
}

const char* AssetTypeName(AssetType type) {
    switch (type) {
        case AssetType::Model:       return "Model";
        case AssetType::Texture:     return "Texture";
        case AssetType::Material:    return "Material";
        case AssetType::Audio:       return "Audio";
        case AssetType::Script:      return "Script";
        case AssetType::Scene:       return "Scene";
        case AssetType::Prefab:      return "Prefab";
        case AssetType::ForgeScript: return "Forge Script";
        default:                     return "File";
    }
}

}  // namespace forge
