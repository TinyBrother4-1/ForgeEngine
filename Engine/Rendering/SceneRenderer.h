#pragma once
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "Engine/Scene/Scene.h"
#include "raylib.h"

namespace forge {

/// Draws a Scene with raylib/OpenGL: lit primitives and loaded models, textures, transparency.
/// Owns the shader, primitive meshes and the model / texture caches. Contains no editor code, so a
/// game camera can reuse it later. All methods need a valid OpenGL context.
class SceneRenderer {
public:
    static constexpr int kMaxLights = 8;

    bool Init();
    void Shutdown();
    bool Ready() const { return m_ready; }

    /// Draws the scene. Call between BeginMode3D / EndMode3D. Uses up to kMaxLights visible lights,
    /// or a built-in directional light when the scene has none.
    void DrawScene(const Scene& scene, const Camera3D& camera);

    /// Object-space bounding box used for picking and outlines. Returns false for objects with no volume
    /// (groups, lights, models that failed to load).
    bool GetLocalBounds(const SceneObject& obj, BoundingBox& out);

    /// Loads (or fetches from cache) a model. Returns false and logs once if it cannot be loaded.
    bool LoadModel(const std::string& path);

    int  LastLightCount() const { return m_lastLightCount; }
    bool LastUsedDefaultLight() const { return m_lastUsedDefault; }

    /// World-space direction a light shines in: the object's world -Y axis.
    static Vector3 LightDirection(const Scene& scene, ObjectId id);

private:
    struct ModelEntry {
        Model                model{};
        BoundingBox          bounds{};
        std::vector<Color>   baseColors;
        std::vector<Texture2D> baseTextures;
    };
    struct LightLocs { int type, position, direction, color, intensity, range, cosInner, cosOuter; };

    const Texture2D* GetTexture(const std::string& path);
    ModelEntry*      GetModel(const std::string& path);
    void             UploadLights(const Scene& scene, const Camera3D& camera);
    void             DrawObject(const SceneObject& obj, const Matrix& world);
    const Mesh&      PrimitiveMesh(MeshType type) const;

    bool     m_ready = false;
    Shader   m_shader{};
    Material m_material{};
    Mesh     m_cube{}, m_sphere{}, m_cylinder{}, m_plane{};
    int      m_locViewPos = -1, m_locAmbient = -1, m_locEmissive = -1, m_locSpecular = -1, m_locShininess = -1, m_locLightCount = -1;
    LightLocs m_lightLocs[kMaxLights]{};

    std::unordered_map<std::string, Texture2D>   m_textures;
    std::unordered_set<std::string>              m_failedTextures;
    std::unordered_map<std::string, ModelEntry>  m_models;
    std::unordered_set<std::string>              m_failedModels;

    int  m_lastLightCount = 0;
    bool m_lastUsedDefault = false;
    bool m_warnedTooManyLights = false;
};

}  // namespace forge
