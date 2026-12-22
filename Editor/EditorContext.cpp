#include "Editor/EditorContext.h"

#include "Engine/Core/Log.h"

namespace forge {

ObjectId EditorContext::CreateObject(MeshType type, ObjectId parent) {
    const std::string name = scene.UniqueName(type == MeshType::None ? "Group" : MeshTypeName(type));
    const ObjectId id = scene.Create(name, type, parent);
    if (SceneObject* o = scene.Find(id)) {
        if (type == MeshType::Cube || type == MeshType::Sphere || type == MeshType::Cylinder) o->position.y = 0.5f;
    }
    selected = id;
    Log::Info("Scene", "Created '" + name + "'");
    return id;
}

ObjectId EditorContext::CreateLight(LightType type, ObjectId parent) {
    const std::string name = scene.UniqueName(std::string(LightTypeName(type)) + " Light");
    const ObjectId id = scene.Create(name, MeshType::None, parent);
    if (SceneObject* o = scene.Find(id)) {
        o->light.type = type;
        o->position = {0.0f, type == LightType::Directional ? 4.0f : 3.0f, 0.0f};
        if (type == LightType::Directional) o->rotation = {35.0f, 0.0f, -25.0f};
        if (type == LightType::Point) o->light.range = 10.0f;
        if (type == LightType::Spot) o->light.range = 14.0f;
    }
    selected = id;
    Log::Info("Scene", "Created '" + name + "'");
    return id;
}

void EditorContext::DeleteSelected() {
    const SceneObject* o = scene.Find(selected);
    if (!o) return;
    const std::string name = o->name;
    scene.Destroy(selected);
    selected = kInvalidObject;
    Log::Info("Scene", "Deleted '" + name + "'");
}

void EditorContext::Select(ObjectId id) { selected = scene.Find(id) ? id : kInvalidObject; }

void EditorContext::BuildStarterScene() {
    scene.Clear();
    selected = kInvalidObject;

    ObjectId ground = scene.Create("Ground", MeshType::Plane);
    scene.Find(ground)->scale = {20, 1, 20};
    scene.Find(ground)->color = {90, 96, 104, 255};

    ObjectId cube = scene.Create("Cube", MeshType::Cube);
    scene.Find(cube)->position = {-2.5f, 0.5f, 0.0f};
    scene.Find(cube)->color    = {230, 110, 60, 255};

    ObjectId sphere = scene.Create("Sphere", MeshType::Sphere);
    scene.Find(sphere)->position = {0.0f, 0.5f, 0.0f};
    scene.Find(sphere)->color    = {80, 160, 230, 255};

    ObjectId sun = scene.Create("Sun", MeshType::None);
    scene.Find(sun)->position = {-4.0f, 6.0f, 3.0f};
    scene.Find(sun)->rotation = {-35.0f, 0.0f, 40.0f};
    scene.Find(sun)->light.type = LightType::Directional;
    scene.Find(sun)->light.intensity = 0.85f;

    ObjectId lamp = scene.Create("Lamp", MeshType::None);
    scene.Find(lamp)->position = {1.5f, 2.2f, 1.8f};
    scene.Find(lamp)->light.type = LightType::Point;
    scene.Find(lamp)->light.color = {255, 190, 120, 255};
    scene.Find(lamp)->light.intensity = 1.4f;
    scene.Find(lamp)->light.range = 7.0f;

    ObjectId glass = scene.Create("Glass", MeshType::Cube);
    scene.Find(glass)->position = {-0.8f, 0.6f, 2.0f};
    scene.Find(glass)->scale = {1.2f, 1.2f, 0.2f};
    scene.Find(glass)->color = {140, 210, 255, 110};
    scene.Find(glass)->surface.specular = 0.8f;
    scene.Find(glass)->surface.shininess = 96.0f;

    ObjectId group = scene.Create("Tower", MeshType::None);
    scene.Find(group)->position = {3.0f, 0.0f, 0.0f};
    ObjectId base = scene.Create("Base", MeshType::Cylinder, group);
    scene.Find(base)->position = {0.0f, 0.5f, 0.0f};
    scene.Find(base)->color    = {120, 200, 120, 255};
    ObjectId top = scene.Create("Top", MeshType::Cube, group);
    scene.Find(top)->position = {0.0f, 1.5f, 0.0f};
    scene.Find(top)->rotation = {0.0f, 35.0f, 0.0f};
    scene.Find(top)->scale    = {0.8f, 1.0f, 0.8f};
    scene.Find(top)->color    = {220, 200, 90, 255};
}

}  // namespace forge
