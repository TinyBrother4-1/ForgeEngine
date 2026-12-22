#pragma once
#include "Editor/EditorContext.h"
#include "Editor/Panels/Panel.h"

namespace forge {

/// Shows and edits the properties of the selected object (name, visibility, transform, mesh, color).
class InspectorPanel : public Panel {
public:
    explicit InspectorPanel(EditorContext& ctx) : m_ctx(ctx) {}
    const char* Title() const override { return "Inspector"; }

protected:
    void OnGui(Rectangle content) override;

private:
    EditorContext& m_ctx;
    float          m_scroll = 0.0f;
};

}  // namespace forge
