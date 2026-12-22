#include "Editor/EditorApplication.h"

#include <algorithm>
#include <cstdio>
#include <utility>

#include "Editor/UI/Ui.h"
#include "Engine/Core/Log.h"
#include "Engine/Core/Version.h"
#include "raylib.h"
#include "rlgl.h"

namespace forge {
namespace {

const char* GlVersionName(int v) {
    switch (v) {
        case RL_OPENGL_11:    return "OpenGL 1.1";
        case RL_OPENGL_21:    return "OpenGL 2.1";
        case RL_OPENGL_33:    return "OpenGL 3.3";
        case RL_OPENGL_43:    return "OpenGL 4.3";
        case RL_OPENGL_ES_20: return "OpenGL ES 2.0";
        case RL_OPENGL_ES_30: return "OpenGL ES 3.0";
        default:              return "OpenGL (unknown)";
    }
}

}  // namespace

EditorApplication::EditorApplication(WindowConfig config, EditorOptions options)
    : Application(std::move(config)),
      m_options(std::move(options)),
      m_hierarchy(m_ctx),
      m_inspector(m_ctx),
      m_assets(m_ctx),
      m_viewport(m_ctx) {
    m_dock.RegisterPanel(&m_hierarchy);
    m_dock.RegisterPanel(&m_inspector);
    m_dock.RegisterPanel(&m_console);
    m_dock.RegisterPanel(&m_assets);
    m_dock.RegisterPanel(&m_viewport);
    m_dock.ResetToDefault();
}

bool EditorApplication::OnInit() {
    m_glVersion = GlVersionName(rlGetVersion());
    Log::Info("Renderer", "Graphics backend: " + m_glVersion + " (via raylib/rlgl)");

    if (!m_viewport.Init()) Log::Error("Editor", "Viewport could not be initialized; continuing without it");
    m_assets.SetRoot(m_options.assetsDir.empty() ? "Assets" : m_options.assetsDir);
    m_ctx.BuildStarterScene();
    m_dock.LoadLayout(LayoutFile());  // keeps the default layout if the file is missing or invalid
    Log::Info("Editor", "Editor ready (" + std::to_string(m_ctx.scene.Count()) + " starter objects)");
    return true;
}

void EditorApplication::OnUpdate(float dt) {
    const float ms = dt * 1000.0f;
    m_smoothedFrameMs = (m_smoothedFrameMs == 0.0f) ? ms : m_smoothedFrameMs * 0.95f + ms * 0.05f;
    m_fps = GetFPS();
}

std::filesystem::path EditorApplication::LayoutFile() const {
    return std::filesystem::path(m_options.configDir.empty() ? "Config" : m_options.configDir) / "EditorLayout.forgelayout";
}

void EditorApplication::SaveLayout() const { m_dock.SaveLayout(LayoutFile()); }

void EditorApplication::OnRender() {
    using namespace ui::theme;
    const int w = GetScreenWidth(), h = GetScreenHeight();
    const float gap = 2.0f;
    const Rectangle area = {gap, TitleBarHeight + gap, w - 2 * gap, static_cast<float>(h - TitleBarHeight - StatusBarHeight) - 2 * gap};

    ui::BeginFrame();
    m_ctx.assetDrag.dropped = m_ctx.assetDrag.active && ui::LeftReleased();

    // Global hotkeys (ignored while typing in a text box).
    if (!ui::IsEditingText() && IsKeyPressed(KEY_DELETE)) m_ctx.DeleteSelected();

    m_dock.Update(area);

    // The viewport renders into a texture, so it must run before any panel clipping begins.
    Rectangle viewportRect{};
    if (m_dock.GetVisibleContent("Viewport", viewportRect)) m_viewport.PrepareRender(viewportRect);

    ClearBackground(Background);
    m_dock.Draw();
    DrawTitleBar(w);
    if (ui::Button({static_cast<float>(w) - 132.0f, 5.0f, 120.0f, 24.0f}, "Reset Layout")) {
        m_dock.ResetToDefault();
        Log::Info("Dock", "Layout reset to default");
        SaveLayout();
    }
    DrawStatusBar(w, h);
    ui::DrawOverlays();
    ui::EndFrame();
    if (m_ctx.assetDrag.dropped) m_ctx.assetDrag = AssetDrag{};  // the drop has been offered to every panel

    if (m_dock.ConsumeLayoutChanged()) SaveLayout();

    if (!m_options.screenshotPath.empty() && Config().maxFrames > 0 &&
        FrameCount() + 1 >= static_cast<unsigned long long>(Config().maxFrames)) {
        rlDrawRenderBatchActive();
        Image img = LoadImageFromScreen();
        if (ExportImage(img, m_options.screenshotPath.c_str()))
            Log::Info("Editor", "Screenshot written to " + m_options.screenshotPath);
        else
            Log::Error("Editor", "Could not write screenshot to " + m_options.screenshotPath);
        UnloadImage(img);
    }
}

void EditorApplication::OnShutdown() {
    SaveLayout();
    m_viewport.Shutdown();
    Log::Info("Editor", "Editor closing");
}

void EditorApplication::DrawTitleBar(int width) const {
    using namespace ui::theme;
    DrawRectangle(0, 0, width, TitleBarHeight, Bar);
    DrawRectangle(0, TitleBarHeight - 1, width, 1, Border);
    DrawRectangle(0, 0, 6, TitleBarHeight, Accent);
    DrawText(FORGE_ENGINE_NAME, 16, (TitleBarHeight - FontSize) / 2, FontSize, Text);
    DrawText("v" FORGE_VERSION_STRING, 16 + MeasureText(FORGE_ENGINE_NAME, FontSize) + 10,
             (TitleBarHeight - FontSizeSmall) / 2 + 1, FontSizeSmall, TextDim);
}

void EditorApplication::DrawStatusBar(int width, int height) const {
    using namespace ui::theme;
    const int y = height - StatusBarHeight;
    DrawRectangle(0, y, width, StatusBarHeight, Bar);
    DrawRectangle(0, y, width, 1, Border);

    const int ty = y + (StatusBarHeight - FontSizeSmall) / 2;
    char left[200];
    std::snprintf(left, sizeof(left), "%d FPS   %.2f ms   %zu objects   %s", m_fps, m_smoothedFrameMs,
                  m_ctx.scene.Count(), m_glVersion.c_str());
    DrawText(left, 12, ty, FontSizeSmall, TextDim);

    const std::size_t errors = Log::CountAt(LogLevel::Error), warnings = Log::CountAt(LogLevel::Warning);
    char right[96];
    std::snprintf(right, sizeof(right), "%zu errors   %zu warnings", errors, warnings);
    const int rw = MeasureText(right, FontSizeSmall);
    DrawText(right, width - rw - 12, ty, FontSizeSmall, errors ? Error : (warnings ? Warning : TextDim));
}

}  // namespace forge
