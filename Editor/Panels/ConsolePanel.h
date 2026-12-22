#pragma once
#include <vector>

#include "Engine/Core/Log.h"
#include "Editor/Panels/Panel.h"

namespace forge {

/// Displays the engine log with per-level filters, clear and auto-scroll.
class ConsolePanel : public Panel {
public:
    const char* Title() const override { return "Console"; }

protected:
    void OnGui(Rectangle content) override;

private:
    void Refresh();

    std::vector<LogEntry> m_entries;       ///< Snapshot of the log.
    std::vector<int>      m_visible;       ///< Indices into m_entries passing the filter.
    unsigned long long    m_version = ~0ULL;
    bool                  m_filters[4] = {false, true, true, true};  // Debug, Info, Warning, Error
    bool                  m_lastFilters[4] = {true, true, true, true};
    bool                  m_autoScroll = true;
    float                 m_scroll = 0.0f;
};

}  // namespace forge
