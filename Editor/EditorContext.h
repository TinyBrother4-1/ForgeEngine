#pragma once
#include <string>

#include "Editor/Viewport/Gizmo.h"
#include "Engine/Assets/AssetType.h"
#include "Engine/Scene/Scene.h"

namespace forge {

/// An asset being dragged out of the asset browser. `dropped` is true for exactly the frame in which
/// the mouse button was released, so drop targets (viewport, inspector) can react.
struct AssetDrag {
    bool        active  = false;
    bool        dropped = false;
    std::string path;
    AssetType   type = AssetType::Unknown;
};

/// State shared by all editor panels: the scene being edited, the selection and the active tool.
class EditorContext {
public:
    Scene     scene;
    ObjectId  selected = kInvalidObject;
    Tool      tool     = Tool::Translate;
    AssetDrag assetDrag;

    /// Creates an object of the given type at a sensible default position and selects it.
    ObjectId CreateObject(MeshType type, ObjectId parent = kInvalidObject);
    /// Creates a light object and selects it.
    ObjectId CreateLight(LightType type, ObjectId parent = kInvalidObject);
    /// Deletes the selected object (and its children). No-op if nothing is selected.
    void DeleteSelected();
    void Select(ObjectId id);
    /// Fills the scene with a small starter scene.
    void BuildStarterScene();
};

}  // namespace forge
