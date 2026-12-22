// Standalone test for forge::Log (no window needed).
#include <cstdio>
#include <thread>
#include <vector>

#include "Engine/Core/Log.h"

using forge::Log;
using forge::LogLevel;

static int g_failures = 0;
#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) {                                                           \
            std::fprintf(stderr, "CHECK FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++g_failures;                                                        \
        }                                                                        \
    } while (0)

int main() {
    Log::Clear();
    CHECK(Log::Count() == 0);

    Log::Info("Test", "hello");
    Log::Warn("Test", "careful");
    Log::Error("Test", "boom");
    CHECK(Log::Count() == 3);
    CHECK(Log::CountAt(LogLevel::Info) == 1);
    CHECK(Log::CountAt(LogLevel::Warning) == 1);
    CHECK(Log::CountAt(LogLevel::Error) == 1);

    auto snap = Log::Snapshot();
    CHECK(snap.size() == 3);
    CHECK(snap[0].message == "hello" && snap[2].level == LogLevel::Error);

    Log::Clear();
    CHECK(Log::Count() == 0 && Log::CountAt(LogLevel::Error) == 0);

    // Bounded history: oldest entries are dropped and counters stay consistent.
    for (std::size_t i = 0; i < Log::kMaxEntries + 10; ++i) Log::Debug("Test", "x");
    CHECK(Log::Count() == Log::kMaxEntries);
    CHECK(Log::CountAt(LogLevel::Debug) == Log::kMaxEntries);

    // Thread safety smoke check.
    Log::Clear();
    std::vector<std::thread> threads;
    for (int t = 0; t < 4; ++t)
        threads.emplace_back([] { for (int i = 0; i < 200; ++i) Log::Info("Thread", "msg"); });
    for (auto& th : threads) th.join();
    CHECK(Log::Count() == 800);

    if (g_failures == 0) std::puts("test_log: all checks passed");
    return g_failures == 0 ? 0 : 1;
}
