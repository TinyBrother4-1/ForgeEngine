#pragma once
#include <cstddef>
#include <string>
#include <vector>

namespace forge {

enum class LogLevel { Debug = 0, Info, Warning, Error };

/// One recorded log message.
struct LogEntry {
    LogLevel    level;
    std::string category;  ///< Subsystem name, e.g. "Core", "Window", "raylib".
    std::string message;
    double      timeSeconds;  ///< Seconds since the first log call.
};

/// Thread-safe engine log. Every message is echoed to stdout/stderr and kept
/// in a bounded history (the editor Console panel will read it in Stage 2).
class Log {
public:
    static void Write(LogLevel level, const std::string& category, const std::string& message);

    static void Debug(const std::string& category, const std::string& message);
    static void Info(const std::string& category, const std::string& message);
    static void Warn(const std::string& category, const std::string& message);
    static void Error(const std::string& category, const std::string& message);

    /// Copy of the stored history, oldest first.
    static std::vector<LogEntry> Snapshot();
    /// Number of stored entries at the given level.
    static std::size_t CountAt(LogLevel level);
    /// Total stored entries.
    static std::size_t Count();
    /// Counter that changes whenever the history changes (cheap change detection for UI).
    static unsigned long long Version();
    /// Remove all stored entries.
    static void Clear();

    static const char* LevelName(LogLevel level);

    /// Maximum number of entries kept; oldest are dropped first.
    static constexpr std::size_t kMaxEntries = 5000;
};

}  // namespace forge
