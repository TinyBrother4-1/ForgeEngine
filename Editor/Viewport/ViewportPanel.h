#pragma once
#include "Editor/EditorContext.h"
#include "Editor/Panels/Panel.h"
#include "Editor/Viewport/EditorCamera.h"
#include "Editor/Viewport/Gizmo.h"
#include "Engine/Rendering/SceneRenderer.h"
#include "raylib.h"

namespace forge {

/// 3D scene view: orbit / pan / zoom / fly camera, click-to-select, transform gizmos, selection outline,
/// grid and axes, light icons, and drag-and-drop of models and textures from the asset browser.
/// The scene is drawn via PrepareRender() (outside any UI clip) and blitted by the normal Panel::Draw path.
class ViewportPanel : public Panel {
public:
    explicit ViewportPanel(EditorContext& ctx) : m_ctx(ctx) {}
    const char* Title() const override { return "Viewport"; }

    /// Creates GPU resources. Call after the window exists. Returns false on failure.
    bool Init();
    /// Releases GPU resources. Call before the window is closed.
    void Shutdown();
    /// Handles input and renders the scene into the internal texture for a viewport drawn at `content`.
    void PrepareRender(Rectangle content);

    SceneRenderer& Renderer() { return m_renderer; }

protected:
    void OnGui(Rectangle content) override;

private:
    void HandleInput(Rectangle content);
    void HandleAssetDrop(const Camera3D& camera, Vector2 localMouse, int w, int h);
    void RenderScene(const Camera3D& camera);
    void DrawSelectionOutline(const SceneObject& obj, const Matrix& world);
    void DrawLightIcons(const Camera3D& camera, int w, int h);
    ObjectId Pick(const Camera3D& camera, Vector2 localMouse, int width, int height);
    void EnsureTarget(int width, int height);

    EditorContext&  m_ctx;
    EditorCamera    m_camera;
    SceneRenderer   m_renderer;
    Gizmo           m_gizmo;
    RenderTexture2D m_target{};
    int             m_w = 0, m_h = 0;
    bool            m_ready = false;
    bool            m_pressedInside = false;
    bool            m_rmb = false, m_mmb = false;
    Rectangle       m_contentRect{0, 0, 0, 0};
    Rectangle       m_toolbar{0, 0, 0, 0};
};

}  // namespace forge
