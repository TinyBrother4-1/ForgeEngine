#pragma once
#include <string>

namespace forge {

/// Kinds of files the asset browser distinguishes (by file extension).
enum class AssetType { Unknown = 0, Model, Texture, Material, Audio, Script, Scene, Prefab, ForgeScript };

/// Classifies a file name or extension (with or without leading dot, any case).
AssetType ClassifyAsset(const std::string& fileNameOrExtension);
const char* AssetTypeName(AssetType type);

}  // namespace forge
