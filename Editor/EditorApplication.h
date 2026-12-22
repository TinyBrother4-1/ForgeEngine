#pragma once
#include <filesystem>
#include <string>

#include "Editor/Docking/DockSpace.h"
#include "Editor/EditorContext.h"
#include "Editor/Panels/AssetBrowserPanel.h"
#include "Editor/Panels/ConsolePanel.h"
#include "Editor/Panels/HierarchyPanel.h"
#include "Editor/Panels/InspectorPanel.h"
#include "Editor/Viewport/ViewportPanel.h"
#include "Engine/Core/Application.h"

namespace forge {

/// Command-line options specific to the editor.
struct EditorOptions {
    std::string assetsDir;       ///< Asset root folder (default "Assets" in the working directory).
    std::string configDir;       ///< Folder for editor settings such as the saved layout (default "Config").
    std::string screenshotPath;  ///< If set, a PNG of the last frame is written here (with --smoke-test).
};

/// The Forge editor window: dockable panels (viewport, hierarchy, inspector, console, assets)
/// with a persisted layout.
class EditorApplication : public Application {
public:
    EditorApplication(WindowConfig config, EditorOptions options);

protected:
    bool OnInit() override;
    void OnUpdate(float dt) override;
    void OnRender() override;
    void OnShutdown() override;

private:
    std::filesystem::path LayoutFile() const;
    void SaveLayout() const;
    void DrawTitleBar(int width) const;
    void DrawStatusBar(int width, int height) const;

    EditorOptions m_options;
    EditorContext m_ctx;
    HierarchyPanel    m_hierarchy;
    InspectorPanel    m_inspector;
    ConsolePanel      m_console;
    AssetBrowserPanel m_assets;
    ViewportPanel     m_viewport;
    DockSpace         m_dock;

    std::string m_glVersion;
    float       m_smoothedFrameMs = 0.0f;
    int         m_fps             = 0;
};

}  // namespace forge
