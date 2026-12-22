#include "Editor/Panels/InspectorPanel.h"

#include <algorithm>
#include <filesystem>

#include "Editor/UI/Ui.h"
#include "Engine/Core/Log.h"

namespace forge {
namespace {

constexpr float kRowH = 24.0f;

void SectionHeader(float x, float y, float w, const char* title) {
    using namespace ui::theme;
    DrawRectangle(static_cast<int>(x), static_cast<int>(y), static_cast<int>(w), 22, Bar);
    ui::Label(x + 8, y + 4, title, Accent);
}

// Three labeled numeric fields on one row. Returns true if any changed.
bool Vec3Row(ui::WidgetId base, float x, float y, float w, const char* label, Vector3& v, float speed,
             float minV = -1.0e30f) {
    using namespace ui::theme;
    ui::Label(x + 8, y + 5, label, TextDim);
    const float labelW = 78.0f;
    const float gap    = 4.0f;
    const float fw     = (w - labelW - 8.0f - gap * 2.0f) / 3.0f;
    const Color axis[3] = {{220, 80, 80, 255}, {90, 200, 90, 255}, {90, 140, 230, 255}};
    float* comp[3] = {&v.x, &v.y, &v.z};
    bool changed = false;
    for (int i = 0; i < 3; ++i) {
        const Rectangle r = {x + labelW + i * (fw + gap), y + 2, fw, kRowH - 4};
        changed |= ui::DragFloat(ui::Id(base, static_cast<unsigned long long>(i)), r, *comp[i], speed, minV, 1.0e30f, "%.2f");
        DrawRectangle(static_cast<int>(r.x), static_cast<int>(r.y) + 1, 2, static_cast<int>(r.height) - 2, axis[i]);
    }
    return changed;
}

}  // namespace

void InspectorPanel::OnGui(Rectangle c) {
    using namespace ui::theme;
    SceneObject* o = m_ctx.scene.Find(m_ctx.selected);
    if (!o) {
        ui::Label(c.x + 14, c.y + 16, "No object selected.", TextDim);
        ui::Label(c.x + 14, c.y + 38, "Click an object in the viewport or hierarchy.", TextDim);
        return;
    }

    float y = c.y - m_scroll + 6.0f;
    const float x = c.x, w = c.width - 8.0f;
    const ui::WidgetId base = ui::Id("inspector", o->id);

    // ---- Object -----------------------------------------------------------
    SectionHeader(x + 4, y, w, "Object");
    y += 28;
    ui::Label(x + 12, y + 5, "Name", TextDim);
    std::string name = o->name;
    if (ui::TextField(ui::Id(base, 1), {x + 82, y + 2, w - 82 - 4, kRowH - 4}, name)) {
        if (!m_ctx.scene.Rename(o->id, name)) Log::Warn("Scene", "Object names cannot be empty");
    }
    y += kRowH + 2;
    ui::Label(x + 12, y + 5, "Visible", TextDim);
    bool visible = o->visible;
    if (ui::Toggle({x + 82, y + 2, 60, kRowH - 4}, visible ? "Yes" : "No", visible)) o->visible = visible;
    y += kRowH + 10;

    // ---- Transform ------------------------------------------------------------
    SectionHeader(x + 4, y, w, "Transform");
    y += 28;
    Vec3Row(ui::Id(base, 10), x + 4, y, w, "Position", o->position, 0.05f);
    y += kRowH + 2;
    Vec3Row(ui::Id(base, 20), x + 4, y, w, "Rotation", o->rotation, 0.5f);
    y += kRowH + 2;
    Vec3Row(ui::Id(base, 30), x + 4, y, w, "Scale", o->scale, 0.02f);
    y += kRowH + 4;
    if (ui::Button({x + 86, y, 90, 22}, "Reset")) {
        o->position = {0, 0, 0}; o->rotation = {0, 0, 0}; o->scale = {1, 1, 1};
    }
    y += 22 + 12;

    // ---- Mesh renderer --------------------------------------------------------------
    SectionHeader(x + 4, y, w, "Mesh Renderer");
    y += 28;
    ui::Label(x + 12, y + 5, "Mesh", TextDim);
    const MeshType types[] = {MeshType::None, MeshType::Cube, MeshType::Sphere, MeshType::Cylinder, MeshType::Plane};
    const char*    labels[] = {"None", "Cube", "Sphr", "Cyl", "Plane"};
    const float    bw = (w - 82 - 4 - 4.0f * 4) / 5.0f;
    for (int i = 0; i < 5; ++i)
        if (ui::Button({x + 82 + i * (bw + 4), y + 2, bw, kRowH - 4}, labels[i], o->mesh == types[i])) o->mesh = types[i];
    y += kRowH + 4;
    if (o->mesh == MeshType::Model) {
        ui::Label(x + 12, y + 5, "Model", TextDim);
        ui::TextIn({x + 82, y + 2, w - 82 - 4, kRowH - 4}, std::filesystem::path(o->modelPath).filename().string(), Text);
        y += kRowH + 2;
    }

    ui::Label(x + 12, y + 5, "Color", TextDim);
    const float cw = (w - 82 - 4 - 4.0f * 3 - 28) / 4.0f;
    float ch[4] = {static_cast<float>(o->color.r), static_cast<float>(o->color.g), static_cast<float>(o->color.b),
                   static_cast<float>(o->color.a)};
    bool colorChanged = false;
    for (int i = 0; i < 4; ++i)
        colorChanged |= ui::DragFloat(ui::Id(base, 40 + static_cast<unsigned long long>(i)),
                                      {x + 82 + i * (cw + 4), y + 2, cw, kRowH - 4}, ch[i], 1.0f, 0.0f, 255.0f, "%.0f");
    if (colorChanged)
        o->color = {static_cast<unsigned char>(ch[0]), static_cast<unsigned char>(ch[1]), static_cast<unsigned char>(ch[2]),
                    static_cast<unsigned char>(ch[3])};
    DrawRectangle(static_cast<int>(x + w - 22), static_cast<int>(y + 3), 18, static_cast<int>(kRowH - 6), o->color);
    DrawRectangleLines(static_cast<int>(x + w - 22), static_cast<int>(y + 3), 18, static_cast<int>(kRowH - 6), Border);
    y += kRowH + 2;
    ui::Label(x + 12, y + 5, "(alpha < 255 = transparent)", TextDim);
    y += kRowH + 8;

    // ---- Material ---------------------------------------------------------------------
    SectionHeader(x + 4, y, w, "Material");
    y += 28;
    ui::Label(x + 12, y + 5, "Texture", TextDim);
    const Rectangle texField = {x + 82, y + 2, w - 82 - 60, kRowH - 4};
    std::string tex = o->surface.texturePath;
    const std::string shown = tex.empty() ? std::string("(none - drop a texture here)") : std::filesystem::path(tex).filename().string();
    if (ui::EditActive(ui::Id(base, 60))) {
        if (ui::TextField(ui::Id(base, 60), texField, tex)) o->surface.texturePath = tex;
    } else {
        // Shows the file name; click to type or paste a full path.
        DrawRectangleRec(texField, Color{26, 28, 33, 255});
        const bool dropHot = m_ctx.assetDrag.active && m_ctx.assetDrag.type == AssetType::Texture;
        DrawRectangleLinesEx(texField, 1.0f, dropHot && ui::IsHovered(texField) ? Accent : Border);
        ui::TextIn(texField, shown, tex.empty() ? TextDim : Text);
        if (ui::LeftPressed() && ui::IsHovered(texField)) ui::StartEditing(ui::Id(base, 60), tex);
    }
    if (m_ctx.assetDrag.dropped && m_ctx.assetDrag.type == AssetType::Texture && ui::IsHovered(texField)) {
        o->surface.texturePath = m_ctx.assetDrag.path;
        Log::Info("Scene", "Assigned texture '" + std::filesystem::path(m_ctx.assetDrag.path).filename().string() + "' to '" + o->name + "'");
    }
    if (ui::Button({x + w - 54, y + 2, 50, kRowH - 4}, "Clear", false, !o->surface.texturePath.empty())) o->surface.texturePath.clear();
    y += kRowH + 2;

    ui::Label(x + 12, y + 5, "Specular", TextDim);
    ui::DragFloat(ui::Id(base, 61), {x + 82, y + 2, (w - 82 - 4 - 4) / 2, kRowH - 4}, o->surface.specular, 0.01f, 0.0f, 4.0f, "%.2f");
    ui::DragFloat(ui::Id(base, 62), {x + 82 + (w - 82 - 4 - 4) / 2 + 4, y + 2, (w - 82 - 4 - 4) / 2, kRowH - 4}, o->surface.shininess, 0.5f, 1.0f, 512.0f, "%.0f");
    y += kRowH + 2;
    ui::Label(x + 12, y + 5, "(strength, shininess)", TextDim);
    y += kRowH;

    ui::Label(x + 12, y + 5, "Emissive", TextDim);
    float em[3] = {static_cast<float>(o->surface.emissive.r), static_cast<float>(o->surface.emissive.g), static_cast<float>(o->surface.emissive.b)};
    bool emChanged = false;
    const float ew = (w - 82 - 4 - 4.0f * 2) / 3.0f;
    for (int i = 0; i < 3; ++i)
        emChanged |= ui::DragFloat(ui::Id(base, 63 + static_cast<unsigned long long>(i)), {x + 82 + i * (ew + 4), y + 2, ew, kRowH - 4}, em[i], 1.0f, 0.0f, 255.0f, "%.0f");
    if (emChanged) o->surface.emissive = {static_cast<unsigned char>(em[0]), static_cast<unsigned char>(em[1]), static_cast<unsigned char>(em[2]), 255};
    y += kRowH + 10;

    // ---- Light ------------------------------------------------------------------------------
    SectionHeader(x + 4, y, w, "Light");
    y += 28;
    ui::Label(x + 12, y + 5, "Type", TextDim);
    const LightType ltypes[] = {LightType::None, LightType::Directional, LightType::Point, LightType::Spot};
    const char*     llabels[] = {"None", "Sun", "Point", "Spot"};
    const float     lw = (w - 82 - 4 - 4.0f * 3) / 4.0f;
    for (int i = 0; i < 4; ++i)
        if (ui::Button({x + 82 + i * (lw + 4), y + 2, lw, kRowH - 4}, llabels[i], o->light.type == ltypes[i])) o->light.type = ltypes[i];
    y += kRowH + 4;
    if (o->light.type != LightType::None) {
        ui::Label(x + 12, y + 5, "Color", TextDim);
        float lc[3] = {static_cast<float>(o->light.color.r), static_cast<float>(o->light.color.g), static_cast<float>(o->light.color.b)};
        bool lcChanged = false;
        for (int i = 0; i < 3; ++i)
            lcChanged |= ui::DragFloat(ui::Id(base, 70 + static_cast<unsigned long long>(i)), {x + 82 + i * (ew + 4), y + 2, ew, kRowH - 4}, lc[i], 1.0f, 0.0f, 255.0f, "%.0f");
        if (lcChanged) o->light.color = {static_cast<unsigned char>(lc[0]), static_cast<unsigned char>(lc[1]), static_cast<unsigned char>(lc[2]), 255};
        y += kRowH + 2;
        ui::Label(x + 12, y + 5, "Intensity", TextDim);
        ui::DragFloat(ui::Id(base, 73), {x + 82, y + 2, w - 82 - 4, kRowH - 4}, o->light.intensity, 0.01f, 0.0f, 20.0f, "%.2f");
        y += kRowH + 2;
        if (o->light.type != LightType::Directional) {
            ui::Label(x + 12, y + 5, "Range", TextDim);
            ui::DragFloat(ui::Id(base, 74), {x + 82, y + 2, w - 82 - 4, kRowH - 4}, o->light.range, 0.05f, 0.1f, 500.0f, "%.1f");
            y += kRowH + 2;
        }
        if (o->light.type == LightType::Spot) {
            ui::Label(x + 12, y + 5, "Cone", TextDim);
            ui::DragFloat(ui::Id(base, 75), {x + 82, y + 2, w - 82 - 4, kRowH - 4}, o->light.spotAngle, 0.25f, 2.0f, 170.0f, "%.0f deg");
            y += kRowH + 2;
        }
        ui::Label(x + 12, y + 3, "Points along the object's -Y axis (rotate to aim).", TextDim);
        y += 20;
    }
    y += 10;

    ui::Label(x + 12, y, "Physics, collision and scripts", TextDim);
    ui::Label(x + 12, y + 18, "components arrive in later stages.", TextDim);
    y += 40;

    ui::ScrollView(c, y + m_scroll - c.y, m_scroll);
}

}  // namespace forge
