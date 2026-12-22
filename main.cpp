// Forge Engine - editor entry point.
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "Editor/EditorApplication.h"
#include "Engine/Core/Version.h"

static void PrintUsage() {
    std::printf(
        "%s %s\n"
        "Usage: ForgeEditor [options]\n"
        "  --smoke-test N   Run N frames, then exit (0 = success). For automated checks.\n"
        "  --screenshot F   With --smoke-test: save a PNG of the last frame to F.\n"
        "  --assets DIR     Asset folder to browse (default: ./Assets).\n"
        "  --config DIR     Folder for editor settings / saved layout (default: ./Config).\n"
        "  --help           Show this message.\n",
        FORGE_ENGINE_NAME, FORGE_VERSION_STRING);
}

int main(int argc, char** argv) {
    forge::WindowConfig config;
    forge::EditorOptions options;
    config.title = std::string(FORGE_ENGINE_NAME) + " " + FORGE_VERSION_STRING;

    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--help") == 0) {
            PrintUsage();
            return 0;
        } else if (std::strcmp(argv[i], "--smoke-test") == 0 && i + 1 < argc) {
            config.maxFrames = std::atoi(argv[++i]);
            if (config.maxFrames <= 0) {
                std::fprintf(stderr, "--smoke-test needs a positive frame count\n");
                return 1;
            }
        } else if (std::strcmp(argv[i], "--screenshot") == 0 && i + 1 < argc) {
            options.screenshotPath = argv[++i];
        } else if (std::strcmp(argv[i], "--config") == 0 && i + 1 < argc) {
            options.configDir = argv[++i];
        } else if (std::strcmp(argv[i], "--assets") == 0 && i + 1 < argc) {
            options.assetsDir = argv[++i];
        } else {
            std::fprintf(stderr, "Unknown or incomplete option: %s\n", argv[i]);
            PrintUsage();
            return 1;
        }
    }

    forge::EditorApplication editor(config, options);
    return editor.Run();
}
