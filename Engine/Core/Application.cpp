#include "Engine/Core/Application.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>
#include <utility>

#include "Engine/Core/Log.h"
#include "Engine/Core/Version.h"
#include "raylib.h"

namespace forge {
namespace {

// Routes raylib's internal TraceLog output into the Forge log.
void RaylibTraceCallback(int logLevel, const char* text, va_list args) {
    char buffer[1024];
    std::vsnprintf(buffer, sizeof(buffer), text, args);
    LogLevel level = LogLevel::Info;
    switch (logLevel) {
        case LOG_TRACE:
        case LOG_DEBUG:   level = LogLevel::Debug;   break;
        case LOG_WARNING: level = LogLevel::Warning; break;
        case LOG_ERROR:
        case LOG_FATAL:   level = LogLevel::Error;   break;
        default:          level = LogLevel::Info;    break;
    }
    // raylib's OBJ loader uploads each mesh twice and warns about it; harmless, so keep it out of the warning count.
    if (level == LogLevel::Warning && std::strstr(buffer, "re-load an already loaded mesh")) level = LogLevel::Debug;
    Log::Write(level, "raylib", buffer);
}

}  // namespace

Application::Application(WindowConfig config) : m_config(std::move(config)) {}
Application::~Application() = default;

int Application::Run() {
    Log::Info("Core", std::string(FORGE_ENGINE_NAME) + " " + FORGE_VERSION_STRING + " starting");

    SetTraceLogCallback(RaylibTraceCallback);

    unsigned int flags = 0;
    if (m_config.vsync)     flags |= FLAG_VSYNC_HINT;
    if (m_config.msaa4x)    flags |= FLAG_MSAA_4X_HINT;
    if (m_config.resizable) flags |= FLAG_WINDOW_RESIZABLE;
    SetConfigFlags(flags);

    InitWindow(m_config.width, m_config.height, m_config.title.c_str());
    if (!IsWindowReady()) {
        Log::Error("Window", "Could not create the window / OpenGL context. "
                             "Check your graphics driver supports OpenGL 3.3 or newer.");
        return 2;
    }
    SetWindowMinSize(m_config.minWidth, m_config.minHeight);
    SetExitKey(KEY_NULL);  // Esc must not close the editor.
    if (m_config.targetFps > 0) SetTargetFPS(m_config.targetFps);

    Log::Info("Window", "Window created: " + std::to_string(GetScreenWidth()) + "x" +
                            std::to_string(GetScreenHeight()));

    int exitCode = 0;
    if (!OnInit()) {
        Log::Error("Core", "Application initialization failed");
        exitCode = 3;
    } else {
        while (!m_quitRequested && !WindowShouldClose()) {
            OnUpdate(GetFrameTime());
            BeginDrawing();
            OnRender();
            EndDrawing();
            ++m_frameCount;
            if (m_config.maxFrames > 0 && m_frameCount >= static_cast<unsigned long long>(m_config.maxFrames))
                break;
        }
        OnShutdown();
    }

    CloseWindow();
    Log::Info("Core", "Shut down after " + std::to_string(m_frameCount) + " frames");
    return exitCode;
}

}  // namespace forge
