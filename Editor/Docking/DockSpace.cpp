#include "Editor/Docking/DockSpace.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <system_error>

#include "Editor/UI/Ui.h"
#include "Engine/Core/Log.h"

namespace fs = std::filesystem;

namespace forge {
namespace {

bool Contains(const std::vector<std::string>& v, const std::string& s) {
    return std::find(v.begin(), v.end(), s) != v.end();
}

Rectangle Inflate(Rectangle r, float by) { return {r.x - by, r.y - by, r.width + 2 * by, r.height + 2 * by}; }

const char* ZoneName(DropZone z) {
    switch (z) {
        case DropZone::Left:   return "left";
        case DropZone::Right:  return "right";
        case DropZone::Top:    return "top";
        case DropZone::Bottom: return "bottom";
        case DropZone::TabBar: return "tab bar";
        default:               return "tabs";
    }
}

}  // namespace

void DockSpace::RegisterPanel(Panel* panel) {
    const std::string id = panel->Title();
    if (id.empty() || id.find_first_of(" \t\n") != std::string::npos) {
        Log::Error("Dock", "Panel id '" + id + "' is invalid (empty or contains whitespace)");
        return;
    }
    m_panels[id] = panel;
    m_model.AddPanelId(id);
}

void DockSpace::ResetToDefault() {
    m_splitDrag = nullptr;
    m_pending   = Pending{};
    m_drag      = Drag{};
    m_model.ResetToDefault();
}

bool DockSpace::LoadLayout(const fs::path& file) {
    std::error_code ec;
    if (!fs::exists(file, ec)) return false;
    std::ifstream in(file);
    if (!in) {
        Log::Warn("Dock", "Cannot open layout file '" + file.string() + "'");
        return false;
    }
    std::stringstream buffer;
    buffer << in.rdbuf();
    std::string error;
    if (!m_model.Deserialize(buffer.str(), &error)) {
        Log::Warn("Dock", "Ignoring layout file '" + file.string() + "': " + error);
        return false;
    }
    Log::Info("Dock", "Layout loaded from '" + file.string() + "'");
    return true;
}

bool DockSpace::SaveLayout(const fs::path& file) const {
    std::error_code ec;
    if (file.has_parent_path()) fs::create_directories(file.parent_path(), ec);
    std::ofstream out(file, std::ios::trunc);
    if (!out) {
        Log::Error("Dock", "Cannot write layout file '" + file.string() + "'");
        return false;
    }
    out << m_model.Serialize();
    out.flush();
    if (!out) {
        Log::Error("Dock", "Failed while writing layout file '" + file.string() + "'");
        return false;
    }
    return true;
}

bool DockSpace::ConsumeLayoutChanged() {
    const bool c = m_changed;
    m_changed = false;
    return c;
}

Rectangle DockSpace::ContentRectOf(const DockNode* leaf) const {
    const Rectangle r = leaf->rect;
    return {r.x, r.y + kTabBarHeight, r.width, std::max(0.0f, r.height - kTabBarHeight)};
}

std::vector<Rectangle> DockSpace::TabRects(const DockNode* leaf) const {
    std::vector<float> widths;
    float total = 0;
    for (const auto& t : leaf->tabs) {
        const float w = static_cast<float>(MeasureText(t.c_str(), ui::theme::FontSizeSmall)) + 26.0f;
        widths.push_back(w);
        total += w;
    }
    const float avail = std::max(1.0f, leaf->rect.width - 4.0f);
    const float scale = total > avail ? avail / total : 1.0f;
    std::vector<Rectangle> rects;
    float x = leaf->rect.x + 2.0f;
    for (float w : widths) {
        rects.push_back({x, leaf->rect.y + 2.0f, w * scale, kTabBarHeight - 2.0f});
        x += w * scale;
    }
    return rects;
}

bool DockSpace::GetVisibleContent(const std::string& id, Rectangle& out) const {
    const DockNode* leaf = m_model.FindLeafWithPanel(id);
    if (!leaf || leaf->tabs[static_cast<std::size_t>(leaf->active)] != id) return false;
    out = ContentRectOf(leaf);
    return out.width > 1.0f && out.height > 1.0f;
}

DockSpace::DropTarget DockSpace::ComputeTarget() const {
    DropTarget t;
    if (!m_drag.active) return t;
    const Vector2 m = ui::MousePos();

    // Outer edges of the whole dock area.
    const Rectangle a = m_area;
    if (CheckCollisionPointRec(m, a)) {
        const float dl = m.x - a.x, dr = a.x + a.width - m.x, dt = m.y - a.y, db = a.y + a.height - m.y;
        const float mn = std::min(std::min(dl, dr), std::min(dt, db));
        if (mn < 18.0f) {
            t.rootEdge = true;
            t.zone = mn == dl ? DropZone::Left : mn == dr ? DropZone::Right : mn == dt ? DropZone::Top : DropZone::Bottom;
            t.valid = m_drag.ids.size() < m_model.PanelIds().size();
            switch (t.zone) {
                case DropZone::Left:   t.preview = {a.x, a.y, a.width * 0.25f, a.height}; break;
                case DropZone::Right:  t.preview = {a.x + a.width * 0.75f, a.y, a.width * 0.25f, a.height}; break;
                case DropZone::Top:    t.preview = {a.x, a.y, a.width, a.height * 0.25f}; break;
                default:               t.preview = {a.x, a.y + a.height * 0.75f, a.width, a.height * 0.25f}; break;
            }
            return t;
        }
    }

    DockNode* leaf = m_model.LeafAt(m);
    if (!leaf) return t;
    bool allIn = true;
    for (const auto& tab : leaf->tabs)
        if (!Contains(m_drag.ids, tab)) { allIn = false; break; }
    if (allIn) return t;  // hovering the group being dragged: nothing to preview

    const Rectangle r = leaf->rect;
    const Rectangle bar = {r.x, r.y, r.width, kTabBarHeight};
    t.node = leaf;
    t.valid = true;
    if (CheckCollisionPointRec(m, bar)) {
        const auto rects = TabRects(leaf);
        int idx = static_cast<int>(rects.size());
        for (int i = 0; i < static_cast<int>(rects.size()); ++i)
            if (m.x < rects[static_cast<std::size_t>(i)].x + rects[static_cast<std::size_t>(i)].width * 0.5f) { idx = i; break; }
        const float bx = idx < static_cast<int>(rects.size()) ? rects[static_cast<std::size_t>(idx)].x
                                                              : (rects.empty() ? r.x : rects.back().x + rects.back().width);
        t.zone = DropZone::TabBar;
        t.index = idx;
        t.insertBar = {bx - 1.0f, r.y + 2.0f, 3.0f, kTabBarHeight - 4.0f};
        t.preview = bar;
        return t;
    }

    const Rectangle c = ContentRectOf(leaf);
    const float u = (m.x - c.x) / std::max(1.0f, c.width), v = (m.y - c.y) / std::max(1.0f, c.height);
    const float dl = u, dr = 1.0f - u, dt = v, db = 1.0f - v;
    const float mn = std::min(std::min(dl, dr), std::min(dt, db));
    if (mn < 0.25f) {
        t.zone = mn == dl ? DropZone::Left : mn == dr ? DropZone::Right : mn == dt ? DropZone::Top : DropZone::Bottom;
        switch (t.zone) {
            case DropZone::Left:   t.preview = {r.x, r.y, r.width * 0.5f, r.height}; break;
            case DropZone::Right:  t.preview = {r.x + r.width * 0.5f, r.y, r.width * 0.5f, r.height}; break;
            case DropZone::Top:    t.preview = {r.x, r.y, r.width, r.height * 0.5f}; break;
            default:               t.preview = {r.x, r.y + r.height * 0.5f, r.width, r.height * 0.5f}; break;
        }
    } else {
        t.zone = DropZone::Center;
        t.preview = r;
    }
    return t;
}

void DockSpace::Update(Rectangle area) {
    m_area = area;
    m_model.ComputeLayout(area, kSplitterWidth, kMinPaneSize);

    const Vector2 m = ui::MousePos();
    const bool pressed = ui::LeftPressed(), down = ui::LeftDown();
    m_hoverSplit = nullptr;

    if (m_splitDrag) {
        if (down) {
            m_model.SetSplitRatioFromMouse(m_splitDrag, m);
            m_model.ComputeLayout(area, kSplitterWidth, kMinPaneSize);
        } else {
            m_splitDrag = nullptr;
            m_changed = true;
        }
    } else if (!m_drag.active) {
        for (DockNode* s : m_model.Splits()) {
            if (CheckCollisionPointRec(m, Inflate(s->splitter, 3.0f))) { m_hoverSplit = s; break; }
        }
        if (m_hoverSplit && pressed) m_splitDrag = m_hoverSplit;

        if (!m_splitDrag && pressed) {
            if (DockNode* leaf = m_model.LeafAt(m)) {
                const Rectangle bar = {leaf->rect.x, leaf->rect.y, leaf->rect.width, kTabBarHeight};
                if (CheckCollisionPointRec(m, bar)) {
                    const auto rects = TabRects(leaf);
                    int hit = -1;
                    for (int i = 0; i < static_cast<int>(rects.size()); ++i)
                        if (CheckCollisionPointRec(m, rects[static_cast<std::size_t>(i)])) hit = i;
                    m_pending = Pending{};
                    m_pending.valid = true;
                    m_pending.origin = m;
                    if (hit >= 0) {
                        leaf->active = hit;
                        m_pending.ids = {leaf->tabs[static_cast<std::size_t>(hit)]};
                        m_pending.label = m_pending.ids.front();
                    } else {  // empty part of the tab bar drags the whole group
                        m_pending.ids = leaf->tabs;
                        m_pending.label = leaf->tabs.size() > 1 ? std::to_string(leaf->tabs.size()) + " panels" : leaf->tabs.front();
                    }
                }
            }
        }
        if (m_pending.valid) {
            if (!down) {
                m_pending = Pending{};
            } else if (std::hypot(m.x - m_pending.origin.x, m.y - m_pending.origin.y) > 6.0f) {
                m_drag.active = true;
                m_drag.ids = m_pending.ids;
                m_drag.label = m_pending.label;
                m_pending = Pending{};
            }
        }
    }

    if (m_drag.active) {
        m_target = ComputeTarget();
        if (IsKeyPressed(KEY_ESCAPE)) {
            m_drag = Drag{};
            m_target = DropTarget{};
        } else if (!down) {
            bool ok = false;
            if (m_target.valid) {
                ok = m_target.rootEdge ? m_model.DockAtRootEdge(m_drag.ids, m_target.zone)
                                       : m_model.MovePanels(m_drag.ids, m_target.node, m_target.zone, m_target.index);
            }
            if (ok) {
                m_changed = true;
                Log::Info("Dock", "Moved '" + m_drag.label + "' to " + (m_target.rootEdge ? "the window " : "") + ZoneName(m_target.zone));
            }
            m_drag = Drag{};
            m_target = DropTarget{};
            m_model.ComputeLayout(area, kSplitterWidth, kMinPaneSize);
        }
    }

    if (m_splitDrag || m_hoverSplit) {
        const DockNode* s = m_splitDrag ? m_splitDrag : m_hoverSplit;
        SetMouseCursor(s->horizontal ? MOUSE_CURSOR_RESIZE_EW : MOUSE_CURSOR_RESIZE_NS);
    } else {
        SetMouseCursor(MOUSE_CURSOR_DEFAULT);
    }
    ui::SetInputBlocked(m_splitDrag != nullptr || m_drag.active);
}

void DockSpace::DrawLeaf(DockNode* leaf) {
    using namespace ui::theme;
    const Rectangle r = leaf->rect;
    const Color tabBg = {26, 28, 33, 255};
    DrawRectangleRec(r, PanelBg);
    DrawRectangle(static_cast<int>(r.x), static_cast<int>(r.y), static_cast<int>(r.width), static_cast<int>(kTabBarHeight), tabBg);
    DrawRectangle(static_cast<int>(r.x), static_cast<int>(r.y + kTabBarHeight - 1), static_cast<int>(r.width), 1, Border);

    const auto rects = TabRects(leaf);
    for (int i = 0; i < static_cast<int>(rects.size()); ++i) {
        const Rectangle tr = rects[static_cast<std::size_t>(i)];
        const std::string& id = leaf->tabs[static_cast<std::size_t>(i)];
        const bool active = i == leaf->active;
        const bool dragged = m_drag.active && Contains(m_drag.ids, id);
        Color bg = active ? PanelBg : (ui::IsHovered(tr) ? Color{40, 44, 52, 255} : tabBg);
        DrawRectangleRec(tr, bg);
        if (active) DrawRectangle(static_cast<int>(tr.x), static_cast<int>(tr.y), static_cast<int>(tr.width), 2, Accent);
        ui::TextIn(tr, id, dragged ? Color{90, 96, 108, 255} : (active ? Text : TextDim), FontSizeSmall, true);
    }

    if (!leaf->tabs.empty()) {
        const std::string& id = leaf->tabs[static_cast<std::size_t>(leaf->active)];
        auto it = m_panels.find(id);
        if (it != m_panels.end()) it->second->Draw(ContentRectOf(leaf));
    }
    DrawRectangleLinesEx(r, 1.0f, Border);
}

void DockSpace::Draw() {
    using namespace ui::theme;
    for (DockNode* leaf : m_model.Leaves()) DrawLeaf(leaf);

    for (DockNode* s : m_model.Splits()) {
        const bool hot = s == m_splitDrag || (s == m_hoverSplit && !m_drag.active);
        if (hot) DrawRectangleRec(s->splitter, Color{255, 140, 40, 150});
    }

    if (m_drag.active) {
        const DropTarget t = m_target;
        const std::string label = m_drag.label;
        const Vector2 mouse = ui::MousePos();
        ui::AddOverlay([t, label, mouse]() {
            if (t.valid) {
                DrawRectangleRec(t.preview, Color{255, 140, 40, 60});
                DrawRectangleLinesEx(t.preview, 2.0f, Accent);
                if (t.zone == DropZone::TabBar) DrawRectangleRec(t.insertBar, Accent);
            }
            const int w = MeasureText(label.c_str(), FontSizeSmall) + 24;
            DrawRectangle(static_cast<int>(mouse.x) + 10, static_cast<int>(mouse.y) + 8, w, 24, Color{255, 140, 40, 220});
            DrawText(label.c_str(), static_cast<int>(mouse.x) + 22, static_cast<int>(mouse.y) + 14, FontSizeSmall, Color{20, 20, 20, 255});
        });
    }
}

}  // namespace forge
