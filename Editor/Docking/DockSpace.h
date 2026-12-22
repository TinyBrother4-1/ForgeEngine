#pragma once
#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

#include "Editor/Docking/DockModel.h"
#include "Editor/Panels/Panel.h"

namespace forge {

/// Interactive dock space: draws tab bars and panels, and handles tab dragging (re-order, merge,
/// split, dock to outer edges) with drop previews, splitter resizing, and layout save/load.
class DockSpace {
public:
    static constexpr float kTabBarHeight = 26.0f;
    static constexpr float kSplitterWidth = 5.0f;
    static constexpr float kMinPaneSize = 120.0f;

    /// Registers a panel (not owned). Its Title() is its id. Register all panels before layout use.
    void RegisterPanel(Panel* panel);

    void ResetToDefault();
    /// Loads a layout file. Returns false (layout unchanged) if missing or invalid; the reason is logged
    /// unless the file simply does not exist.
    bool LoadLayout(const std::filesystem::path& file);
    bool SaveLayout(const std::filesystem::path& file) const;

    /// Computes the layout inside `area` and processes mouse/keyboard interaction.
    void Update(Rectangle area);
    /// Draws all panels, tab bars, splitters and drag previews.
    void Draw();

    /// If `panelId` is the visible tab of its group, returns true and its content rectangle.
    bool GetVisibleContent(const std::string& panelId, Rectangle& out) const;

    /// True once after the user changed the layout (drop or splitter release).
    bool ConsumeLayoutChanged();

    const DockModel& Model() const { return m_model; }

private:
    struct DropTarget {
        bool      valid = false;
        bool      rootEdge = false;
        DockNode* node = nullptr;
        DropZone  zone = DropZone::None;
        int       index = 0;
        Rectangle preview{0, 0, 0, 0};
        Rectangle insertBar{0, 0, 0, 0};
    };
    struct Drag {
        bool                     active = false;
        std::vector<std::string> ids;
        std::string              label;
    };
    struct Pending {
        bool                     valid = false;
        std::vector<std::string> ids;
        std::string              label;
        Vector2                  origin{0, 0};
    };

    Rectangle ContentRectOf(const DockNode* leaf) const;
    std::vector<Rectangle> TabRects(const DockNode* leaf) const;
    DropTarget ComputeTarget() const;
    void DrawLeaf(DockNode* leaf);

    DockModel m_model;
    std::unordered_map<std::string, Panel*> m_panels;
    Rectangle m_area{0, 0, 0, 0};

    DockNode* m_splitDrag = nullptr;
    DockNode* m_hoverSplit = nullptr;
    Pending   m_pending;
    Drag      m_drag;
    DropTarget m_target;
    bool      m_changed = false;
};

}  // namespace forge
