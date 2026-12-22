#pragma once
#include <string>

namespace forge {

/// Settings used when creating the main window.
struct WindowConfig {
    int         width        = 1600;
    int         height       = 900;
    int         minWidth     = 960;
    int         minHeight    = 540;
    std::string title        = "Forge Engine";
    bool        vsync        = true;
    bool        msaa4x       = true;
    bool        resizable    = true;
    int         targetFps    = 0;   ///< 0 = no cap (vsync still applies).
    int         maxFrames    = 0;   ///< >0: exit after this many frames (smoke tests).
};

/// Owns the window and main loop. Derive and override the On* hooks.
class Application {
public:
    explicit Application(WindowConfig config);
    virtual ~Application();
    Application(const Application&)            = delete;
    Application& operator=(const Application&) = delete;

    /// Creates the window, runs the loop, shuts down. Returns a process exit code
    /// (0 = success, non-zero = window/OpenGL initialization failed).
    int Run();

    /// Ask the main loop to finish after the current frame.
    void RequestQuit() { m_quitRequested = true; }

    const WindowConfig& Config() const { return m_config; }
    unsigned long long  FrameCount() const { return m_frameCount; }

protected:
    /// Called once after the window and OpenGL context exist. Return false to abort.
    virtual bool OnInit() { return true; }
    /// Called every frame before rendering. dt is in seconds.
    virtual void OnUpdate(float dt) { (void)dt; }
    /// Called every frame between BeginDrawing/EndDrawing.
    virtual void OnRender() {}
    /// Called once before the window is destroyed.
    virtual void OnShutdown() {}

private:
    WindowConfig       m_config;
    bool               m_quitRequested = false;
    unsigned long long m_frameCount    = 0;
};

}  // namespace forge
