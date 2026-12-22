#pragma once
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include "raylib.h"

namespace forge {

using ObjectId = std::uint32_t;
constexpr ObjectId kInvalidObject = 0;

/// Built-in primitive shapes an object can render.
enum class MeshType { None = 0, Cube, Sphere, Cylinder, Plane, Model };
const char* MeshTypeName(MeshType type);

/// Light kinds. A light is a property of an object: it uses the object's world position, and for
/// directional / spot lights its world "down" (-Y) axis as the light direction.
enum class LightType { None = 0, Directional, Point, Spot };
const char* LightTypeName(LightType type);

struct LightSettings {
    LightType type      = LightType::None;
    Color     color     = {255, 255, 255, 255};
    float     intensity = 1.0f;
    float     range     = 12.0f;   ///< Point / spot: distance at which the light has faded out.
    float     spotAngle = 40.0f;   ///< Spot: full cone angle in degrees.
};

/// Surface properties beyond the base color (Blinn-Phong for now; PBR can replace this later).
struct SurfaceMaterial {
    std::string texturePath;                 ///< Albedo texture file (empty = none).
    float       specular  = 0.25f;           ///< Specular strength, 0..1.
    float       shininess = 32.0f;           ///< Specular exponent.
    Color       emissive  = {0, 0, 0, 255};  ///< Added light, independent of scene lights.
};

/// One object in the scene. Rotation is stored as Euler angles in degrees
/// (applied in raylib's MatrixRotateXYZ order). Transform values are local to the parent.
struct SceneObject {
    ObjectId              id = kInvalidObject;
    std::string           name;
    ObjectId              parent = kInvalidObject;
    std::vector<ObjectId> children;  ///< Ordered; first created first.

    Vector3  position{0.0f, 0.0f, 0.0f};
    Vector3  rotation{0.0f, 0.0f, 0.0f};  ///< Degrees.
    Vector3  scale{1.0f, 1.0f, 1.0f};
    bool     visible = true;
    MeshType mesh    = MeshType::None;
    Color    color   = {200, 200, 205, 255};  ///< Albedo tint; alpha < 255 makes the object transparent.

    std::string     modelPath;  ///< MeshType::Model: model file (absolute path for now).
    SurfaceMaterial surface;
    LightSettings   light;
};

/// Sets position / rotation / scale of `obj` from a local matrix (inverse of Scene::LocalMatrix).
/// Assumes the matrix contains only translation, rotation and scale (no shear).
void SetLocalFromMatrix(SceneObject& obj, const Matrix& local);

/// Flat object store with parent/child hierarchy. No rendering or UI code in here.
class Scene {
public:
    /// Creates an object. An invalid `parent` makes it a root object. Returns its id.
    ObjectId Create(const std::string& name, MeshType mesh = MeshType::None, ObjectId parent = kInvalidObject);

    /// Destroys an object and all of its descendants. Returns false if the id is unknown.
    bool Destroy(ObjectId id);

    /// Renames an object. Empty (or whitespace-only) names are rejected.
    bool Rename(ObjectId id, const std::string& name);

    /// Moves `id` under `newParent` (kInvalidObject = scene root), appending to its children.
    /// With keepWorld the object keeps its world transform; otherwise its local transform is kept.
    /// Fails (returns false) if either id is unknown, or the move would create a cycle.
    bool SetParent(ObjectId id, ObjectId newParent, bool keepWorld = true);

    /// True if `id` is a (direct or indirect) child of `ancestor`.
    bool IsDescendantOf(ObjectId id, ObjectId ancestor) const;

    SceneObject*       Find(ObjectId id);
    const SceneObject* Find(ObjectId id) const;

    const std::vector<ObjectId>& Roots() const { return m_roots; }
    std::size_t                  Count() const { return m_objects.size(); }
    void                         Clear();

    /// Returns `base`, or "base (2)", "base (3)", ... so that no existing object has that name.
    std::string UniqueName(const std::string& base) const;

    Matrix LocalMatrix(ObjectId id) const;
    Matrix WorldMatrix(ObjectId id) const;
    /// Visible itself and all ancestors visible.
    bool IsEffectivelyVisible(ObjectId id) const;

    /// Calls fn(const SceneObject&) for every object (unspecified order).
    template <typename Fn>
    void ForEach(Fn&& fn) const {
        for (const auto& kv : m_objects) fn(kv.second);
    }

private:
    void Detach(SceneObject& obj);
    void CollectSubtree(ObjectId id, std::vector<ObjectId>& out) const;

    std::unordered_map<ObjectId, SceneObject> m_objects;
    std::vector<ObjectId>                     m_roots;
    ObjectId                                  m_nextId = 1;
};

}  // namespace forge
