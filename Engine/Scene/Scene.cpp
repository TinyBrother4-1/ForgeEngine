#include "Engine/Scene/Scene.h"

#include <algorithm>
#include <cmath>

#include "raymath.h"

namespace forge {

const char* MeshTypeName(MeshType type) {
    switch (type) {
        case MeshType::None:     return "Empty";
        case MeshType::Cube:     return "Cube";
        case MeshType::Sphere:   return "Sphere";
        case MeshType::Cylinder: return "Cylinder";
        case MeshType::Plane:    return "Plane";
        case MeshType::Model:    return "Model";
    }
    return "?";
}

const char* LightTypeName(LightType type) {
    switch (type) {
        case LightType::None:        return "None";
        case LightType::Directional: return "Directional";
        case LightType::Point:       return "Point";
        case LightType::Spot:        return "Spot";
    }
    return "?";
}

void SetLocalFromMatrix(SceneObject& obj, const Matrix& m) {
    obj.position = {m.m12, m.m13, m.m14};

    const float sx = std::sqrt(m.m0 * m.m0 + m.m1 * m.m1 + m.m2 * m.m2);
    const float sy = std::sqrt(m.m4 * m.m4 + m.m5 * m.m5 + m.m6 * m.m6);
    const float sz = std::sqrt(m.m8 * m.m8 + m.m9 * m.m9 + m.m10 * m.m10);
    obj.scale = {sx, sy, sz};
    if (sx < 1e-8f || sy < 1e-8f || sz < 1e-8f) return;  // degenerate: keep previous rotation

    // Invert MatrixRotateXYZ (which negates its angles internally).
    const float r0 = m.m0 / sx, r4 = m.m4 / sy, r8 = m.m8 / sz, r9 = m.m9 / sz, r10 = m.m10 / sz;
    const float ay = std::asin(Clamp(r8, -1.0f, 1.0f));
    float ax, az;
    if (std::fabs(r8) < 0.99999f) {
        ax = std::atan2(-r9, r10);
        az = std::atan2(-r4, r0);
    } else {  // gimbal lock: fold z rotation into x
        const float r1 = m.m1 / sx, r5 = m.m5 / sy;
        az = 0.0f;
        ax = std::atan2(r1, r5);
    }
    obj.rotation = {ax * RAD2DEG + 0.0f, ay * RAD2DEG + 0.0f, az * RAD2DEG + 0.0f};  // +0 avoids -0
}

SceneObject* Scene::Find(ObjectId id) {
    auto it = m_objects.find(id);
    return it == m_objects.end() ? nullptr : &it->second;
}
const SceneObject* Scene::Find(ObjectId id) const {
    auto it = m_objects.find(id);
    return it == m_objects.end() ? nullptr : &it->second;
}

ObjectId Scene::Create(const std::string& name, MeshType mesh, ObjectId parent) {
    if (parent != kInvalidObject && !Find(parent)) parent = kInvalidObject;
    SceneObject obj;
    obj.id     = m_nextId++;
    obj.name   = name.empty() ? "Object" : name;
    obj.mesh   = mesh;
    obj.parent = parent;
    const ObjectId id = obj.id;
    m_objects.emplace(id, std::move(obj));
    if (parent == kInvalidObject) m_roots.push_back(id);
    else Find(parent)->children.push_back(id);
    return id;
}

void Scene::Detach(SceneObject& obj) {
    auto& list = (obj.parent == kInvalidObject) ? m_roots : Find(obj.parent)->children;
    list.erase(std::remove(list.begin(), list.end(), obj.id), list.end());
}

void Scene::CollectSubtree(ObjectId id, std::vector<ObjectId>& out) const {
    out.push_back(id);
    if (const SceneObject* o = Find(id))
        for (ObjectId c : o->children) CollectSubtree(c, out);
}

bool Scene::Destroy(ObjectId id) {
    SceneObject* obj = Find(id);
    if (!obj) return false;
    std::vector<ObjectId> doomed;
    CollectSubtree(id, doomed);
    Detach(*obj);
    for (ObjectId d : doomed) m_objects.erase(d);
    return true;
}

bool Scene::Rename(ObjectId id, const std::string& name) {
    SceneObject* obj = Find(id);
    if (!obj) return false;
    const auto first = name.find_first_not_of(" \t");
    if (first == std::string::npos) return false;
    const auto last = name.find_last_not_of(" \t");
    obj->name = name.substr(first, last - first + 1);
    return true;
}

bool Scene::IsDescendantOf(ObjectId id, ObjectId ancestor) const {
    const SceneObject* o = Find(id);
    while (o && o->parent != kInvalidObject) {
        if (o->parent == ancestor) return true;
        o = Find(o->parent);
    }
    return false;
}

bool Scene::SetParent(ObjectId id, ObjectId newParent, bool keepWorld) {
    SceneObject* obj = Find(id);
    if (!obj) return false;
    if (newParent != kInvalidObject && !Find(newParent)) return false;
    if (newParent == id || IsDescendantOf(newParent, id)) return false;
    if (obj->parent == newParent) return true;

    const Matrix world = WorldMatrix(id);
    Detach(*obj);
    obj->parent = newParent;
    if (newParent == kInvalidObject) m_roots.push_back(id);
    else Find(newParent)->children.push_back(id);

    if (keepWorld) {
        const Matrix parentWorld = (newParent == kInvalidObject) ? MatrixIdentity() : WorldMatrix(newParent);
        SetLocalFromMatrix(*obj, MatrixMultiply(world, MatrixInvert(parentWorld)));
    }
    return true;
}

void Scene::Clear() {
    m_objects.clear();
    m_roots.clear();
    m_nextId = 1;
}

std::string Scene::UniqueName(const std::string& base) const {
    auto taken = [&](const std::string& n) {
        for (const auto& kv : m_objects)
            if (kv.second.name == n) return true;
        return false;
    };
    if (!taken(base)) return base;
    for (int i = 2;; ++i) {
        std::string candidate = base + " (" + std::to_string(i) + ")";
        if (!taken(candidate)) return candidate;
    }
}

Matrix Scene::LocalMatrix(ObjectId id) const {
    const SceneObject* o = Find(id);
    if (!o) return MatrixIdentity();
    const Vector3 rad = {o->rotation.x * DEG2RAD, o->rotation.y * DEG2RAD, o->rotation.z * DEG2RAD};
    Matrix m = MatrixMultiply(MatrixScale(o->scale.x, o->scale.y, o->scale.z), MatrixRotateXYZ(rad));
    return MatrixMultiply(m, MatrixTranslate(o->position.x, o->position.y, o->position.z));
}

Matrix Scene::WorldMatrix(ObjectId id) const {
    const SceneObject* o = Find(id);
    if (!o) return MatrixIdentity();
    Matrix local = LocalMatrix(id);
    return o->parent == kInvalidObject ? local : MatrixMultiply(local, WorldMatrix(o->parent));
}

bool Scene::IsEffectivelyVisible(ObjectId id) const {
    for (const SceneObject* o = Find(id); o; o = Find(o->parent)) {
        if (!o->visible) return false;
        if (o->parent == kInvalidObject) break;
    }
    return Find(id) != nullptr;
}

}  // namespace forge
