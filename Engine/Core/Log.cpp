#include "Engine/Core/Log.h"

#include <chrono>
#include <cstdio>
#include <deque>
#include <mutex>

namespace forge {
namespace {

struct LogState {
    std::mutex            mutex;
    std::deque<LogEntry>  entries;
    std::size_t           counts[4] = {0, 0, 0, 0};
    unsigned long long    version   = 0;
    std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
};

LogState& State() {
    static LogState state;
    return state;
}

}  // namespace

const char* Log::LevelName(LogLevel level) {
    switch (level) {
        case LogLevel::Debug:   return "DEBUG";
        case LogLevel::Info:    return "INFO";
        case LogLevel::Warning: return "WARN";
        case LogLevel::Error:   return "ERROR";
    }
    return "?";
}

void Log::Write(LogLevel level, const std::string& category, const std::string& message) {
    LogState& s = State();
    LogEntry entry;
    {
        std::lock_guard<std::mutex> lock(s.mutex);
        entry.level       = level;
        entry.category    = category;
        entry.message     = message;
        entry.timeSeconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - s.start).count();

        s.entries.push_back(entry);
        ++s.version;
        ++s.counts[static_cast<int>(level)];
        if (s.entries.size() > kMaxEntries) {
            --s.counts[static_cast<int>(s.entries.front().level)];
            s.entries.pop_front();
        }
    }
    std::FILE* out = (level == LogLevel::Error || level == LogLevel::Warning) ? stderr : stdout;
    std::fprintf(out, "[%8.3f] [%-5s] [%s] %s\n", entry.timeSeconds, LevelName(level),
                 category.c_str(), message.c_str());
    std::fflush(out);
}

void Log::Debug(const std::string& c, const std::string& m) { Write(LogLevel::Debug, c, m); }
void Log::Info(const std::string& c, const std::string& m)  { Write(LogLevel::Info, c, m); }
void Log::Warn(const std::string& c, const std::string& m)  { Write(LogLevel::Warning, c, m); }
void Log::Error(const std::string& c, const std::string& m) { Write(LogLevel::Error, c, m); }

std::vector<LogEntry> Log::Snapshot() {
    LogState& s = State();
    std::lock_guard<std::mutex> lock(s.mutex);
    return std::vector<LogEntry>(s.entries.begin(), s.entries.end());
}

std::size_t Log::CountAt(LogLevel level) {
    LogState& s = State();
    std::lock_guard<std::mutex> lock(s.mutex);
    return s.counts[static_cast<int>(level)];
}

std::size_t Log::Count() {
    LogState& s = State();
    std::lock_guard<std::mutex> lock(s.mutex);
    return s.entries.size();
}

unsigned long long Log::Version() {
    LogState& s = State();
    std::lock_guard<std::mutex> lock(s.mutex);
    return s.version;
}

void Log::Clear() {
    LogState& s = State();
    std::lock_guard<std::mutex> lock(s.mutex);
    ++s.version;
    s.entries.clear();
    for (auto& c : s.counts) c = 0;
}

}  // namespace forge
