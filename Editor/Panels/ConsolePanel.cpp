#include "Editor/Panels/ConsolePanel.h"

#include <algorithm>
#include <cstdio>

#include "Editor/UI/Ui.h"

namespace forge {
namespace {
constexpr float kLineH = 17.0f;

Color LevelColor(LogLevel l) {
    using namespace ui::theme;
    switch (l) {
        case LogLevel::Debug:   return TextDim;
        case LogLevel::Warning: return Warning;
        case LogLevel::Error:   return Error;
        default:                return Text;
    }
}
}  // namespace

void ConsolePanel::Refresh() {
    const unsigned long long v = Log::Version();
    bool filtersChanged = false;
    for (int i = 0; i < 4; ++i) filtersChanged |= (m_filters[i] != m_lastFilters[i]);
    if (v == m_version && !filtersChanged) return;
    m_version = v;
    for (int i = 0; i < 4; ++i) m_lastFilters[i] = m_filters[i];
    m_entries = Log::Snapshot();
    m_visible.clear();
    for (int i = 0; i < static_cast<int>(m_entries.size()); ++i)
        if (m_filters[static_cast<int>(m_entries[i].level)]) m_visible.push_back(i);
}

void ConsolePanel::OnGui(Rectangle c) {
    using namespace ui::theme;

    // Toolbar.
    float x = c.x + 6.0f;
    if (ui::Button({x, c.y + 4, 56, 22}, "Clear")) Log::Clear();
    x += 62;
    const LogLevel levels[4] = {LogLevel::Debug, LogLevel::Info, LogLevel::Warning, LogLevel::Error};
    for (int i = 0; i < 4; ++i) {
        char label[40];
        std::snprintf(label, sizeof(label), "%s %zu", Log::LevelName(levels[i]), Log::CountAt(levels[i]));
        const float w = static_cast<float>(MeasureText(label, FontSizeSmall)) + 16.0f;
        ui::Toggle({x, c.y + 4, w, 22}, label, m_filters[i]);
        x += w + 4;
    }
    ui::Toggle({x + 6, c.y + 4, 90, 22}, "Auto-scroll", m_autoScroll);

    Refresh();

    const Rectangle list = {c.x, c.y + 30, c.width, c.height - 30};
    DrawRectangle(static_cast<int>(c.x), static_cast<int>(list.y - 1), static_cast<int>(c.width), 1, Border);
    const float contentH = static_cast<float>(m_visible.size()) * kLineH + 6.0f;
    const float before = m_scroll;
    if (m_autoScroll) m_scroll = 1.0e9f;
    ui::ScrollView(list, contentH, m_scroll);
    // Scrolling up with the wheel switches auto-scroll off (the toggle switches it back on).
    if (m_autoScroll && ui::IsHovered(list) && ui::Wheel() > 0.0f) m_autoScroll = false;
    (void)before;

    ui::PushClip(list);
    const int first = std::max(0, static_cast<int>(m_scroll / kLineH));
    const int last  = std::min(static_cast<int>(m_visible.size()), first + static_cast<int>(list.height / kLineH) + 2);
    for (int i = first; i < last; ++i) {
        const LogEntry& e = m_entries[m_visible[i]];
        const float y = list.y + 3 + i * kLineH - m_scroll;
        char head[96];
        std::snprintf(head, sizeof(head), "%8.3f  [%s]", e.timeSeconds, e.category.c_str());
        const Color col = LevelColor(e.level);
        ui::Label(c.x + 8, y, head, TextDim);
        ui::Label(c.x + 8 + 150, y, e.message, col);
    }
    if (m_visible.empty()) ui::Label(c.x + 10, list.y + 8, "No messages for the current filters.", TextDim);
    ui::PopClip();
}

}  // namespace forge
