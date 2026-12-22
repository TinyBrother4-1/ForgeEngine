#include "Editor/Panels/HierarchyPanel.h"

#include <cmath>

#include "Editor/UI/Ui.h"
#include "Engine/Core/Log.h"

namespace forge {
namespace {
constexpr float kRowH   = 22.0f;
constexpr float kIndent = 16.0f;
}  // namespace

void HierarchyPanel::BuildRows(ObjectId id, int depth, std::vector<Row>& out) const {
    const SceneObject* o = m_ctx.scene.Find(id);
    if (!o) return;
    out.push_back({id, depth});
    if (m_expanded.count(id))
        for (ObjectId c : o->children) BuildRows(c, depth + 1, out);
}

void HierarchyPanel::BeginRename(ObjectId id) {
    const SceneObject* o = m_ctx.scene.Find(id);
    if (!o) return;
    m_renaming = id;
    ui::StartEditing(ui::Id("hier_rename", id), o->name);
}

void HierarchyPanel::OnGui(Rectangle c) {
    using namespace ui::theme;
    Scene& scene = m_ctx.scene;

    // ---- toolbar -----------------------------------------------------------
    const struct { const char* label; MeshType type; } kinds[] = {
        {"Group", MeshType::None}, {"Cube", MeshType::Cube}, {"Sphere", MeshType::Sphere},
        {"Cyl", MeshType::Cylinder}, {"Plane", MeshType::Plane}};
    const float gap = 4.0f;
    const float bw  = (c.width - 12.0f - gap * 4.0f) / 5.0f;
    // New objects become children of the selected Group, otherwise roots.
    auto createParent = [&]() {
        const SceneObject* sel = scene.Find(m_ctx.selected);
        return (sel && sel->mesh == MeshType::None && sel->light.type == LightType::None) ? sel->id : kInvalidObject;
    };
    for (int i = 0; i < 5; ++i) {
        const Rectangle r = {c.x + 6.0f + i * (bw + gap), c.y + 6.0f, bw, 22.0f};
        if (ui::Button(r, kinds[i].label)) {
            const ObjectId parent = createParent();
            m_ctx.CreateObject(kinds[i].type, parent);
            if (parent) m_expanded.insert(parent);
        }
    }
    const struct { const char* label; LightType type; } lights[] = {
        {"Sun", LightType::Directional}, {"Point", LightType::Point}, {"Spot", LightType::Spot}};
    const float lw = (c.width - 12.0f - gap * 2.0f) / 3.0f;
    for (int i = 0; i < 3; ++i) {
        if (ui::Button({c.x + 6.0f + i * (lw + gap), c.y + 32.0f, lw, 22.0f}, lights[i].label)) {
            const ObjectId parent = createParent();
            m_ctx.CreateLight(lights[i].type, parent);
            if (parent) m_expanded.insert(parent);
        }
    }
    const bool hasSel = scene.Find(m_ctx.selected) != nullptr;
    const float hw = (c.width - 12.0f - gap) / 2.0f;
    if (ui::Button({c.x + 6.0f, c.y + 58.0f, hw, 22.0f}, "Rename", false, hasSel)) BeginRename(m_ctx.selected);
    if (ui::Button({c.x + 6.0f + hw + gap, c.y + 58.0f, hw, 22.0f}, "Delete", false, hasSel)) m_ctx.DeleteSelected();

    // ---- list -----------------------------------------------------------------
    const Rectangle list = {c.x, c.y + 88.0f, c.width, c.height - 88.0f};
    DrawRectangle(static_cast<int>(c.x), static_cast<int>(list.y - 2), static_cast<int>(c.width), 1, Border);
    std::vector<Row> rows;
    for (ObjectId root : scene.Roots()) BuildRows(root, 0, rows);
    const float contentH = static_cast<float>(rows.size()) * kRowH + 8.0f;
    ui::ScrollView(list, contentH, m_scroll);

    ui::PushClip(list);
    const Vector2 mouse = ui::MousePos();
    const bool listHover = ui::IsHovered(list);
    int hoverIndex = -1;
    if (listHover) {
        const int idx = static_cast<int>(std::floor((mouse.y - list.y + m_scroll) / kRowH));
        if (idx >= 0 && idx < static_cast<int>(rows.size())) hoverIndex = idx;
    }

    auto rowRect = [&](int i) { return Rectangle{list.x, list.y + i * kRowH - m_scroll, list.width - 6.0f, kRowH}; };
    auto eyeRect = [&](Rectangle r) { return Rectangle{r.x + r.width - 24.0f, r.y, 22.0f, r.height}; };
    auto arrowRect = [&](Rectangle r, int depth) { return Rectangle{r.x + 6.0f + depth * kIndent, r.y, 16.0f, r.height}; };

    // Input.
    bool consumed = false;
    if (ui::LeftPressed() && hoverIndex >= 0) {
        const Row row = rows[hoverIndex];
        const Rectangle rr = rowRect(hoverIndex);
        const SceneObject* o = scene.Find(row.id);
        if (CheckCollisionPointRec(mouse, eyeRect(rr))) {
            scene.Find(row.id)->visible = !o->visible;
            consumed = true;
        } else if (!o->children.empty() && CheckCollisionPointRec(mouse, arrowRect(rr, row.depth))) {
            if (!m_expanded.erase(row.id)) m_expanded.insert(row.id);
            consumed = true;
        } else if (ui::LeftDoubleClicked()) {
            m_ctx.Select(row.id);
            BeginRename(row.id);
            consumed = true;
        } else {
            m_pressRow = row.id;
            m_ctx.Select(row.id);
        }
    } else if (ui::LeftPressed() && listHover) {
        m_pressBlank = true;
    }
    if (m_pressRow && !m_dragging && ui::LeftDown()) {
        const Vector2 o = ui::PressOrigin();
        if (std::hypot(mouse.x - o.x, mouse.y - o.y) > 6.0f) m_dragging = true;
    }
    (void)consumed;

    // Drag ghost + drop target highlight.
    ObjectId dropTarget = kInvalidObject;
    bool dropToRoot = false;
    if (m_dragging) {
        if (hoverIndex >= 0) {
            const ObjectId t = rows[hoverIndex].id;
            if (t != m_pressRow && !scene.IsDescendantOf(t, m_pressRow)) dropTarget = t;
        } else if (listHover) {
            dropToRoot = true;
        }
    }

    // Rows.
    const ObjectId rename = m_renaming;
    for (int i = 0; i < static_cast<int>(rows.size()); ++i) {
        const Rectangle rr = rowRect(i);
        if (rr.y + rr.height < list.y || rr.y > list.y + list.height) continue;
        const Row row = rows[i];
        const SceneObject* o = scene.Find(row.id);
        if (!o) continue;

        if (row.id == m_ctx.selected) DrawRectangleRec(rr, Color{255, 140, 40, 60});
        else if (i == hoverIndex && !m_dragging) DrawRectangleRec(rr, Color{255, 255, 255, 14});
        if (row.id == dropTarget) DrawRectangleLinesEx(rr, 2.0f, Accent);

        const float x0 = rr.x + 6.0f + row.depth * kIndent;
        if (!o->children.empty()) {
            const float cx = x0 + 6.0f, cy = rr.y + kRowH * 0.5f;
            if (m_expanded.count(row.id)) DrawTriangle({cx - 4, cy - 2}, {cx, cy + 3}, {cx + 4, cy - 2}, TextDim);
            else DrawTriangle({cx - 2, cy - 4}, {cx - 2, cy + 4}, {cx + 3, cy}, TextDim);
        }
        // Icon: filled square in object color for meshes, hollow for groups.
        const Rectangle icon = {x0 + 20.0f, rr.y + 6.0f, 10.0f, 10.0f};
        if (o->light.type != LightType::None) DrawCircleV({icon.x + 5.0f, icon.y + 5.0f}, 5.0f, o->light.color);
        else if (o->mesh == MeshType::None) DrawRectangleLinesEx(icon, 1.0f, TextDim);
        else DrawRectangleRec(icon, o->color);

        const Rectangle nameR = {x0 + 36.0f, rr.y, rr.width - (x0 - rr.x) - 36.0f - 28.0f, kRowH};
        if (row.id == rename && ui::EditActive(ui::Id("hier_rename", row.id))) {
            std::string out;
            if (ui::EditBox(ui::Id("hier_rename", row.id), nameR, out)) {
                if (!scene.Rename(row.id, out)) Log::Warn("Scene", "Object names cannot be empty");
            }
        } else {
            ui::TextIn(nameR, o->name, o->visible ? Text : TextDim);
        }

        // Eye (visibility).
        const Rectangle er = eyeRect(rr);
        const Vector2 ec = {er.x + er.width * 0.5f, er.y + er.height * 0.5f};
        if (o->visible) DrawCircleV(ec, 4.0f, TextDim);
        else DrawCircleLinesV(ec, 4.0f, Color{90, 96, 108, 255});
    }
    if (m_renaming && !ui::EditActive(ui::Id("hier_rename", m_renaming))) m_renaming = kInvalidObject;

    // Release handling.
    if (ui::LeftReleased()) {
        if (m_dragging && m_pressRow) {
            ObjectId newParent = kInvalidObject;
            bool doDrop = false;
            if (dropTarget) { newParent = dropTarget; doDrop = true; }
            else if (dropToRoot) { doDrop = true; }
            if (doDrop) {
                if (scene.SetParent(m_pressRow, newParent)) {
                    if (newParent) m_expanded.insert(newParent);
                    Log::Info("Scene", "Moved '" + scene.Find(m_pressRow)->name + "' " +
                                           (newParent ? "under '" + scene.Find(newParent)->name + "'" : std::string("to the scene root")));
                } else {
                    Log::Warn("Scene", "Cannot move the object there");
                }
            }
        } else if (m_pressBlank && listHover && hoverIndex < 0 && !m_dragging) {
            m_ctx.Select(kInvalidObject);
        }
        m_pressRow = kInvalidObject; m_pressBlank = false; m_dragging = false;
    }

    if (m_dragging) {
        const SceneObject* o = scene.Find(m_pressRow);
        if (o) {
            const std::string name = o->name;
            ui::AddOverlay([name, mouse]() {
                const int w = MeasureText(name.c_str(), FontSizeSmall) + 16;
                DrawRectangle(static_cast<int>(mouse.x) + 12, static_cast<int>(mouse.y) + 6, w, 20, Color{255, 140, 40, 200});
                DrawText(name.c_str(), static_cast<int>(mouse.x) + 20, static_cast<int>(mouse.y) + 9, FontSizeSmall, Color{20, 20, 20, 255});
            });
        }
    }

    if (rows.empty()) ui::Label(c.x + 12, list.y + 10, "Scene is empty. Use the buttons above to create objects.", TextDim);
    ui::PopClip();

    // Keyboard: F2 renames selection when the pointer is over this panel.
    if (!ui::IsEditingText() && IsKeyPressed(KEY_F2) && ui::IsHovered(c) && scene.Find(m_ctx.selected)) BeginRename(m_ctx.selected);
}

}  // namespace forge
