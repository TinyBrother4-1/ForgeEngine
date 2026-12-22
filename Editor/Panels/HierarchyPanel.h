#pragma once
#include <unordered_set>
#include <vector>

#include "Editor/EditorContext.h"
#include "Editor/Panels/Panel.h"

namespace forge {

/// Scene hierarchy: tree of objects with create / delete / rename / reparent (drag) / show-hide.
class HierarchyPanel : public Panel {
public:
    explicit HierarchyPanel(EditorContext& ctx) : m_ctx(ctx) {}
    const char* Title() const override { return "Hierarchy"; }

protected:
    void OnGui(Rectangle content) override;

private:
    struct Row { ObjectId id; int depth; };
    void BuildRows(ObjectId id, int depth, std::vector<Row>& out) const;
    void BeginRename(ObjectId id);

    EditorContext&              m_ctx;
    std::unordered_set<ObjectId> m_expanded;
    float                       m_scroll = 0.0f;
    ObjectId                    m_renaming = kInvalidObject;

    ObjectId m_pressRow = kInvalidObject;
    bool     m_pressBlank = false;
    bool     m_dragging = false;
};

}  // namespace forge
