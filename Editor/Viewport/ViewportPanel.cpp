#include "Editor/Viewport/ViewportPanel.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <limits>

#include "Editor/UI/Ui.h"
#include "Editor/Viewport/GizmoMath.h"
#include "Engine/Core/Log.h"
#include "raymath.h"
#include "rlgl.h"

namespace forge {

bool ViewportPanel::Init() {
    if (!m_renderer.Init()) return false;
    m_ready = true;
    Log::Info("Renderer", "Viewport initialized");
    return true;
}

void ViewportPanel::Shutdown() {
    if (!m_ready) return;
    if (m_target.id != 0) UnloadRenderTexture(m_target);
    m_target = RenderTexture2D{};
    m_renderer.Shutdown();
    m_ready = false;
}

void ViewportPanel::EnsureTarget(int w, int h) {
    if (w < 1 || h < 1) return;
    if (m_target.id != 0 && w == m_w && h == m_h) return;
    if (m_target.id != 0) UnloadRenderTexture(m_target);
    m_target = LoadRenderTexture(w, h);
    m_w = w; m_h = h;
}

void ViewportPanel::PrepareRender(Rectangle content) {
    if (!m_ready) return;
    m_contentRect = content;
    m_toolbar = {content.x + 8.0f, content.y + 8.0f, 4 * 62.0f + 3 * 4.0f, 26.0f};
    const int w = static_cast<int>(content.width), h = static_cast<int>(content.height);
    if (w < 8 || h < 8) return;
    EnsureTarget(w, h);
    HandleInput(content);
    RenderScene(m_camera.ToCamera());
}

void ViewportPanel::HandleInput(Rectangle c) {
    const bool hover = ui::IsHovered(c);
    const Vector2 mouse = ui::MousePos();
    const Vector2 delta = GetMouseDelta();
    const bool editing = ui::IsEditingText();
    const bool overToolbar = CheckCollisionPointRec(mouse, m_toolbar);

    // Camera drags keep working after the pointer leaves the viewport.
    if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) && hover) m_rmb = true;
    if (IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE) && hover) m_mmb = true;
    if (!IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) m_rmb = false;
    if (!IsMouseButtonDown(MOUSE_BUTTON_MIDDLE)) m_mmb = false;

    if (!editing) {
        const bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
        if (m_rmb && !shift) m_camera.Orbit(delta.x * 0.3f, delta.y * 0.3f);
        if (m_mmb || (m_rmb && shift)) m_camera.Pan(delta.x, delta.y);
        if (m_rmb) {  // fly with WASD (+ Q/E down/up) while the right button is held
            const float dt = GetFrameTime();
            const float fwd = (IsKeyDown(KEY_W) ? 1.0f : 0.0f) - (IsKeyDown(KEY_S) ? 1.0f : 0.0f);
            const float right = (IsKeyDown(KEY_D) ? 1.0f : 0.0f) - (IsKeyDown(KEY_A) ? 1.0f : 0.0f);
            const float up = (IsKeyDown(KEY_E) ? 1.0f : 0.0f) - (IsKeyDown(KEY_Q) ? 1.0f : 0.0f);
            if (fwd != 0.0f || right != 0.0f || up != 0.0f) m_camera.Fly(fwd, right, up, dt);
        } else if (hover) {
            if (ui::Wheel() != 0.0f) m_camera.Zoom(ui::Wheel());
            if (IsKeyPressed(KEY_Q)) m_ctx.tool = Tool::Select;
            if (IsKeyPressed(KEY_W)) m_ctx.tool = Tool::Translate;
            if (IsKeyPressed(KEY_E)) m_ctx.tool = Tool::Rotate;
            if (IsKeyPressed(KEY_R)) m_ctx.tool = Tool::Scale;
            if (IsKeyPressed(KEY_F)) {
                if (const SceneObject* o = m_ctx.scene.Find(m_ctx.selected)) {
                    const Matrix wm = m_ctx.scene.WorldMatrix(o->id);
                    const float s = std::max({std::fabs(o->scale.x), std::fabs(o->scale.y), std::fabs(o->scale.z), 1.0f});
                    m_camera.Focus({wm.m12, wm.m13, wm.m14}, s);
                }
            }
        }
    }

    const Camera3D cam = m_camera.ToCamera();
    const Vector2 local = {mouse.x - c.x, mouse.y - c.y};
    const int w = static_cast<int>(c.width), h = static_cast<int>(c.height);

    // Gizmo first: it decides whether a click is a handle drag or an object pick.
    Gizmo::Input in;
    in.mouse = local; in.width = w; in.height = h;
    in.mouseInside = hover && !overToolbar && !m_rmb && !m_mmb;
    in.pressed = ui::LeftPressed(); in.down = ui::LeftDown(); in.released = ui::LeftReleased();
    const bool gizmoBusy = m_gizmo.Update(m_ctx.scene, m_ctx.selected, m_ctx.tool, cam, in);

    if (ui::LeftPressed()) m_pressedInside = hover && !overToolbar && !gizmoBusy;
    if (ui::LeftReleased()) {
        const Vector2 o = ui::PressOrigin();
        const bool smallMove = std::hypot(mouse.x - o.x, mouse.y - o.y) < 5.0f;
        if (m_pressedInside && hover && smallMove) m_ctx.Select(Pick(cam, local, w, h));
        m_pressedInside = false;
    }

    if (m_ctx.assetDrag.dropped && hover) HandleAssetDrop(cam, local, w, h);
}

void ViewportPanel::HandleAssetDrop(const Camera3D& cam, Vector2 local, int w, int h) {
    const AssetDrag& d = m_ctx.assetDrag;
    namespace fs = std::filesystem;
    if (d.type == AssetType::Model) {
        if (!m_renderer.LoadModel(d.path)) return;  // error already logged by the renderer
        Vector3 pos{0, 0, 0};
        const Ray ray = GetScreenToWorldRayEx(local, cam, w, h);
        gizmo::RayPlane(ray, {0, 0, 0}, {0, 1, 0}, &pos);
        const std::string name = m_ctx.scene.UniqueName(fs::path(d.path).stem().string());
        const ObjectId id = m_ctx.scene.Create(name, MeshType::Model);
        SceneObject* o = m_ctx.scene.Find(id);
        o->modelPath = d.path;
        o->position = pos;
        m_ctx.selected = id;
        Log::Info("Scene", "Placed model '" + name + "' from the asset browser");
    } else if (d.type == AssetType::Texture) {
        const ObjectId id = Pick(cam, local, w, h);
        if (SceneObject* o = m_ctx.scene.Find(id)) {
            o->surface.texturePath = d.path;
            m_ctx.selected = id;
            Log::Info("Scene", "Assigned texture '" + fs::path(d.path).filename().string() + "' to '" + o->name + "'");
        } else {
            Log::Warn("Scene", "Drop a texture onto an object to assign it");
        }
    }
}

ObjectId ViewportPanel::Pick(const Camera3D& camera, Vector2 localMouse, int width, int height) {
    const Ray ray = GetScreenToWorldRayEx(localMouse, camera, width, height);
    ObjectId best = kInvalidObject;
    float bestDist = std::numeric_limits<float>::max();

    m_ctx.scene.ForEach([&](const SceneObject& o) {
        if (!m_ctx.scene.IsEffectivelyVisible(o.id)) return;
        const Matrix world = m_ctx.scene.WorldMatrix(o.id);
        float d = std::numeric_limits<float>::max();

        if (o.mesh == MeshType::None) {  // groups and lights: a world-space marker sphere that scales with distance
            const Vector3 p = {world.m12, world.m13, world.m14};
            const float r = std::max(0.25f, Vector3Distance(p, camera.position) * 0.03f);
            const RayCollision hit = GetRayCollisionSphere(ray, p, r);
            if (hit.hit) d = hit.distance;
        } else {
            BoundingBox box;
            if (!m_renderer.GetLocalBounds(o, box)) return;
            const Matrix inv = MatrixInvert(world);
            const Vector3 lo = Vector3Transform(ray.position, inv);
            const Vector3 lp = Vector3Transform(Vector3Add(ray.position, ray.direction), inv);
            const Ray local{lo, Vector3Normalize(Vector3Subtract(lp, lo))};
            const RayCollision hit = o.mesh == MeshType::Sphere ? GetRayCollisionSphere(local, {0, 0, 0}, 0.5f)
                                                                : GetRayCollisionBox(local, box);
            if (hit.hit) {
                const Vector3 worldHit = Vector3Transform(Vector3Add(lo, Vector3Scale(local.direction, hit.distance)), world);
                d = Vector3Distance(ray.position, worldHit);
            }
        }
        if (d < bestDist) { bestDist = d; best = o.id; }
    });
    return best;
}

void ViewportPanel::DrawSelectionOutline(const SceneObject& obj, const Matrix& world) {
    const Color c = ui::theme::Accent;
    rlPushMatrix();
    const float16 f = MatrixToFloatV(world);
    rlMultMatrixf(f.v);
    switch (obj.mesh) {
        case MeshType::Cube:     DrawCubeWires({0, 0, 0}, 1.005f, 1.005f, 1.005f, c); break;
        case MeshType::Sphere:   DrawSphereWires({0, 0, 0}, 0.505f, 12, 20, c); break;
        case MeshType::Cylinder: DrawCylinderWires({0, -0.5f, 0}, 0.505f, 0.505f, 1.0f, 24, c); break;
        case MeshType::Plane:    DrawCubeWires({0, 0, 0}, 1.0f, 0.01f, 1.0f, c); break;
        case MeshType::Model: {
            BoundingBox b;
            if (m_renderer.GetLocalBounds(obj, b)) DrawBoundingBox(b, c);
            break;
        }
        case MeshType::None:
            DrawLine3D({-0.3f, 0, 0}, {0.3f, 0, 0}, c);
            DrawLine3D({0, -0.3f, 0}, {0, 0.3f, 0}, c);
            DrawLine3D({0, 0, -0.3f}, {0, 0, 0.3f}, c);
            break;
    }
    rlPopMatrix();
}

void ViewportPanel::DrawLightIcons(const Camera3D& cam, int w, int h) {
    const Scene& scene = m_ctx.scene;
    const Vector3 fwd = Vector3Normalize(Vector3Subtract(cam.target, cam.position));
    scene.ForEach([&](const SceneObject& o) {
        if (o.light.type == LightType::None || !scene.IsEffectivelyVisible(o.id)) return;
        const Matrix wm = scene.WorldMatrix(o.id);
        const Vector3 p = {wm.m12, wm.m13, wm.m14};
        if (Vector3DotProduct(fwd, Vector3Subtract(p, cam.position)) <= 0.1f) return;
        const Vector2 s = GetWorldToScreenEx(p, cam, w, h);
        const Color col = o.light.color;
        const Color ring = o.id == m_ctx.selected ? ui::theme::Accent : Color{235, 235, 240, 230};
        DrawCircleV(s, 7.0f, Color{20, 22, 26, 200});
        DrawCircleLinesV(s, 8.0f, ring);
        switch (o.light.type) {
            case LightType::Directional:
                DrawCircleV(s, 3.5f, col);
                for (int i = 0; i < 8; ++i) {
                    const float a = i * PI / 4.0f;
                    DrawLineV({s.x + std::cos(a) * 11, s.y + std::sin(a) * 11}, {s.x + std::cos(a) * 15, s.y + std::sin(a) * 15}, ring);
                }
                break;
            case LightType::Point: DrawCircleV(s, 5.0f, col); break;
            default: DrawTriangle({s.x, s.y - 5}, {s.x - 5, s.y + 4}, {s.x + 5, s.y + 4}, col); break;
        }
    });
}

void ViewportPanel::RenderScene(const Camera3D& camera) {
    BeginTextureMode(m_target);
    ClearBackground({38, 41, 48, 255});
    BeginMode3D(camera);

    DrawGrid(40, 1.0f);
    DrawLine3D({-50, 0.001f, 0}, {50, 0.001f, 0}, {200, 70, 70, 255});
    DrawLine3D({0, 0.001f, -50}, {0, 0.001f, 50}, {70, 110, 220, 255});
    DrawLine3D({0, 0, 0}, {0, 50, 0}, {80, 200, 80, 255});

    const Scene& scene = m_ctx.scene;
    m_renderer.DrawScene(scene, camera);

    scene.ForEach([&](const SceneObject& o) {
        if (!scene.IsEffectivelyVisible(o.id)) return;
        const Matrix world = scene.WorldMatrix(o.id);
        if (o.light.type == LightType::Directional || o.light.type == LightType::Spot) {  // direction line
            const Vector3 p = {world.m12, world.m13, world.m14};
            const Vector3 d = SceneRenderer::LightDirection(scene, o.id);
            DrawLine3D(p, Vector3Add(p, Vector3Scale(d, o.light.type == LightType::Spot ? std::min(o.light.range, 3.0f) : 2.0f)), o.light.color);
        }
        if (o.mesh == MeshType::None && o.light.type == LightType::None && o.id != m_ctx.selected) {  // group marker
            rlPushMatrix();
            const float16 f = MatrixToFloatV(world);
            rlMultMatrixf(f.v);
            DrawLine3D({-0.15f, 0, 0}, {0.15f, 0, 0}, {150, 155, 165, 255});
            DrawLine3D({0, -0.15f, 0}, {0, 0.15f, 0}, {150, 155, 165, 255});
            DrawLine3D({0, 0, -0.15f}, {0, 0, 0.15f}, {150, 155, 165, 255});
            rlPopMatrix();
        }
    });
    if (const SceneObject* sel = scene.Find(m_ctx.selected))
        if (scene.IsEffectivelyVisible(sel->id)) DrawSelectionOutline(*sel, scene.WorldMatrix(sel->id));

    EndMode3D();

    DrawLightIcons(camera, m_w, m_h);
    m_gizmo.Draw(scene, m_ctx.selected, m_ctx.tool, camera, m_w, m_h);
    EndTextureMode();
}

void ViewportPanel::OnGui(Rectangle c) {
    using namespace ui::theme;
    if (!m_ready || m_target.id == 0) {
        ui::Label(c.x + 12, c.y + 12, "Viewport unavailable (see Console).", Error);
        return;
    }
    const Rectangle src = {0, 0, static_cast<float>(m_w), -static_cast<float>(m_h)};  // render textures are flipped
    DrawTexturePro(m_target.texture, src, {c.x, c.y, static_cast<float>(m_w), static_cast<float>(m_h)}, {0, 0}, 0.0f, WHITE);

    const char* labels[4] = {"Select", "Move", "Rotate", "Scale"};
    const Tool tools[4] = {Tool::Select, Tool::Translate, Tool::Rotate, Tool::Scale};
    for (int i = 0; i < 4; ++i) {
        if (ui::Button({m_toolbar.x + i * 66.0f, m_toolbar.y, 62.0f, m_toolbar.height}, labels[i], m_ctx.tool == tools[i]))
            m_ctx.tool = tools[i];
    }
    ui::Label(c.x + 10, c.y + c.height - 22,
              "Q/W/E/R tools   RMB orbit (+WASD QE fly)   Shift+RMB / MMB pan   Wheel zoom   F focus   Del delete",
              {200, 205, 215, 150});
    if (m_renderer.LastUsedDefaultLight())
        ui::Label(c.x + 10, c.y + c.height - 40, "No lights in the scene: using a default light", {240, 190, 60, 200});
}

}  // namespace forge
