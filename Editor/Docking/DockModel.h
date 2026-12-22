#pragma once
#include <memory>
#include <string>
#include <vector>

#include "raylib.h"

namespace forge {

/// Where a dragged panel group is dropped relative to a target tab group.
enum class DropZone { None, Center, Left, Right, Top, Bottom, TabBar };

/// A node of the dock tree: either a split (two children) or a leaf holding a tab group.
struct DockNode {
    bool                     isSplit    = false;
    bool                     horizontal = true;   ///< Split only: children are side by side (else stacked).
    float                    ratio      = 0.5f;   ///< Split only: share of the space given to child `a`.
    std::unique_ptr<DockNode> a, b;               ///< Split children.
    DockNode*                parent     = nullptr;
    std::vector<std::string> tabs;                ///< Leaf only: panel ids, in tab order.
    int                      active     = 0;      ///< Leaf only: index of the visible tab.

    // Computed by DockModel::ComputeLayout.
    Rectangle rect{0, 0, 0, 0};
    Rectangle splitter{0, 0, 0, 0};  ///< Split only: the draggable divider strip.
    float     axisStart = 0, axisTotal = 1;
};

/// The dock layout as pure data + operations (no drawing, no input). Panel ownership lives
/// in the tree: every registered panel id appears in exactly one leaf.
class DockModel {
public:
    /// Registers a panel id. Ids must contain no whitespace.
    void AddPanelId(const std::string& id);
    const std::vector<std::string>& PanelIds() const { return m_ids; }

    /// Builds the default layout (hierarchy | viewport over console+assets | inspector).
    void ResetToDefault();

    DockNode* Root() const { return m_root.get(); }

    /// Computes every node's rectangle inside `area`.
    void ComputeLayout(Rectangle area, float splitterWidth, float minPaneSize);

    std::vector<DockNode*> Leaves() const;
    std::vector<DockNode*> Splits() const;
    DockNode*              FindLeafWithPanel(const std::string& id) const;
    DockNode*              LeafAt(Vector2 point) const;

    /// Sets a split's ratio from a mouse position (call after ComputeLayout).
    void SetSplitRatioFromMouse(DockNode* split, Vector2 mouse);

    /// Moves panels (all must currently be docked) into `target`:
    ///  Center -> appended as tabs; TabBar -> inserted at `insertIndex`;
    ///  Left/Right/Top/Bottom -> target is split and the panels get the new side.
    /// Returns false (changing nothing) for no-op or invalid moves, e.g. docking a group onto itself.
    bool MovePanels(const std::vector<std::string>& ids, DockNode* target, DropZone zone, int insertIndex = 0);

    /// Docks panels along an outer edge of the whole layout (Left/Right/Top/Bottom only).
    bool DockAtRootEdge(const std::vector<std::string>& ids, DropZone edge);

    /// Checks structural invariants. On failure returns false and fills `error`.
    bool Validate(std::string* error = nullptr) const;

    /// Versioned, human-readable text form of the layout.
    std::string Serialize() const;
    /// Replaces the layout. Unknown panel ids are dropped, missing ones are added to the first tab
    /// group. On parse failure nothing changes and false is returned with a message in `error`.
    bool Deserialize(const std::string& text, std::string* error = nullptr);

    static constexpr int kFormatVersion = 1;

private:
    std::unique_ptr<DockNode>& SlotOf(DockNode* n);
    void Layout(DockNode* n, Rectangle r);
    void RemovePanel(const std::string& id);
    void RemoveLeaf(DockNode* leaf);
    /// Drops unknown/duplicate ids, removes empty leaves, adds missing panels. False if no root remains.
    bool Sanitize();

    std::unique_ptr<DockNode> m_root;
    std::vector<std::string>  m_ids;
    float                     m_splitterW = 5.0f;
    float                     m_minPane   = 100.0f;
};

}  // namespace forge
