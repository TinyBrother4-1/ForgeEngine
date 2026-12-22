#include "Editor/UI/Ui.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "Engine/Core/Log.h"

namespace forge::ui {
namespace {

struct EditState {
    WidgetId    id = 0;
    std::string buffer;
    bool        selectAll = false;
    bool        seen      = false;
};

struct State {
    Vector2 mouse{0, 0};
    Vector2 pressOrigin{0, 0};
    Vector2 lastPressPos{0, 0};
    double  lastPressTime = -10.0;
    bool    pressed = false, down = false, released = false, doubleClick = false;
    float   wheel = 0.0f;

    std::vector<Rectangle> clips;
    bool                   blocked = false;

    EditState edit;
    bool      editingAtFrameStart = false;

    WidgetId dragId        = 0;
    float    dragStartX    = 0.0f;
    float    dragStartValue = 0.0f;
    bool     dragMoved     = false;

    std::vector<std::function<void()>> overlays;
} g;

Rectangle Intersect(Rectangle a, Rectangle b) {
    const float x1 = std::max(a.x, b.x), y1 = std::max(a.y, b.y);
    const float x2 = std::min(a.x + a.width, b.x + b.width), y2 = std::min(a.y + a.height, b.y + b.height);
    return {x1, y1, std::max(0.0f, x2 - x1), std::max(0.0f, y2 - y1)};
}

bool InRect(Vector2 p, Rectangle r) { return CheckCollisionPointRec(p, r); }

void AppendUtf8(std::string& s, int codepoint) {
    int size = 0;
    const char* bytes = CodepointToUTF8(codepoint, &size);
    if (bytes && size > 0) s.append(bytes, static_cast<std::size_t>(size));
}

void PopUtf8(std::string& s) {
    if (s.empty()) return;
    do { s.pop_back(); } while (!s.empty() && (static_cast<unsigned char>(s.back()) & 0xC0) == 0x80);
}

}  // namespace

WidgetId Id(const char* text, WidgetId seed) {
    WidgetId h = seed;
    for (const char* p = text; *p; ++p) { h ^= static_cast<unsigned char>(*p); h *= 1099511628211ULL; }
    return h;
}
WidgetId Id(WidgetId seed, unsigned long long n) {
    WidgetId h = seed ^ (n + 0x9e3779b97f4a7c15ULL + (seed << 6) + (seed >> 2));
    return h * 1099511628211ULL;
}

void BeginFrame() {
    g.mouse    = GetMousePosition();
    g.pressed  = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    g.down     = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    g.released = IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
    g.wheel    = GetMouseWheelMove();
    g.doubleClick = false;
    if (g.pressed) {
        const double now = GetTime();
        const float dx = g.mouse.x - g.lastPressPos.x, dy = g.mouse.y - g.lastPressPos.y;
        g.doubleClick   = (now - g.lastPressTime < 0.35) && (dx * dx + dy * dy < 36.0f);
        g.lastPressTime = g.doubleClick ? -10.0 : now;
        g.lastPressPos  = g.mouse;
        g.pressOrigin   = g.mouse;
    }
    g.clips.clear();
    g.blocked = false;
    // An edit whose widget was not drawn last frame (panel scrolled away etc.) is cancelled.
    if (g.edit.id != 0 && !g.edit.seen) g.edit.id = 0;
    g.edit.seen = false;
    g.editingAtFrameStart = g.edit.id != 0;
}

void EndFrame() {
    g.overlays.clear();
    if (!g.down && g.dragId != 0 && !g.released) g.dragId = 0;
}

Vector2 MousePos() { return g.mouse; }
bool    LeftPressed() { return g.pressed; }
bool    LeftDown() { return g.down; }
bool    LeftReleased() { return g.released; }
bool    LeftDoubleClicked() { return g.doubleClick; }
Vector2 PressOrigin() { return g.pressOrigin; }
float   Wheel() { return g.wheel; }
bool    IsEditingText() { return g.editingAtFrameStart || g.edit.id != 0; }

void SetInputBlocked(bool blocked) { g.blocked = blocked; }

bool IsHovered(Rectangle r) {
    if (g.blocked || !InRect(g.mouse, r)) return false;
    return g.clips.empty() || InRect(g.mouse, g.clips.back());
}

void PushClip(Rectangle r) {
    if (!g.clips.empty()) r = Intersect(r, g.clips.back());
    g.clips.push_back(r);
    BeginScissorMode(static_cast<int>(r.x), static_cast<int>(r.y), static_cast<int>(r.width), static_cast<int>(r.height));
}

void PopClip() {
    if (g.clips.empty()) return;
    g.clips.pop_back();
    if (g.clips.empty()) {
        EndScissorMode();
    } else {
        const Rectangle r = g.clips.back();
        BeginScissorMode(static_cast<int>(r.x), static_cast<int>(r.y), static_cast<int>(r.width), static_cast<int>(r.height));
    }
}

void Label(float x, float y, const std::string& text, Color color, int size) {
    DrawText(text.c_str(), static_cast<int>(x), static_cast<int>(y), size, color);
}

std::string FitText(const std::string& text, int maxWidth, int size) {
    if (MeasureText(text.c_str(), size) <= maxWidth) return text;
    std::string s = text;
    while (!s.empty() && MeasureText((s + "...").c_str(), size) > maxWidth) PopUtf8(s);
    return s + "...";
}

void TextIn(Rectangle r, const std::string& text, Color color, int size, bool center) {
    const std::string t = FitText(text, static_cast<int>(r.width) - 4, size);
    const int w = MeasureText(t.c_str(), size);
    const float x = center ? r.x + (r.width - static_cast<float>(w)) * 0.5f : r.x + 2.0f;
    DrawText(t.c_str(), static_cast<int>(x), static_cast<int>(r.y + (r.height - static_cast<float>(size)) * 0.5f), size, color);
}

void AddOverlay(std::function<void()> draw) { g.overlays.push_back(std::move(draw)); }
void DrawOverlays() {
    for (auto& fn : g.overlays) fn();
}

bool Button(Rectangle r, const char* label, bool active, bool enabled) {
    using namespace theme;
    const bool hover = enabled && IsHovered(r);
    Color bg = active ? Color{255, 140, 40, 70} : Bar;
    if (hover) bg = active ? Color{255, 140, 40, 100} : Color{55, 60, 72, 255};
    DrawRectangleRec(r, bg);
    DrawRectangleLinesEx(r, 1.0f, active ? Accent : Border);
    TextIn(r, label, enabled ? Text : TextDim, FontSizeSmall, true);
    return enabled && g.released && hover && InRect(g.pressOrigin, r);
}

bool Toggle(Rectangle r, const char* label, bool& value) {
    if (Button(r, label, value)) { value = !value; return true; }
    return false;
}

void StartEditing(WidgetId id, const std::string& initial) {
    g.edit.id        = id;
    g.edit.buffer    = initial;
    g.edit.selectAll = true;
    g.edit.seen      = true;  // grace for the frame in which editing starts
}

bool EditActive(WidgetId id) { return g.edit.id == id && id != 0; }

bool EditBox(WidgetId id, Rectangle r, std::string& out) {
    using namespace theme;
    if (!EditActive(id)) return false;
    g.edit.seen = true;
    EditState& e = g.edit;

    int cp;
    while ((cp = GetCharPressed()) > 0) {
        if (cp < 32) continue;
        if (e.selectAll) { e.buffer.clear(); e.selectAll = false; }
        AppendUtf8(e.buffer, cp);
    }
    if (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) {
        if (e.selectAll) { e.buffer.clear(); e.selectAll = false; }
        else PopUtf8(e.buffer);
    }
    if ((IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL)) && IsKeyPressed(KEY_V)) {
        if (const char* clip = GetClipboardText()) {
            if (e.selectAll) { e.buffer.clear(); e.selectAll = false; }
            for (const char* p = clip; *p && *p != '\n' && *p != '\r'; ++p) e.buffer.push_back(*p);
        }
    }

    bool committed = false;
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
        out = e.buffer; committed = true; e.id = 0;
    } else if (IsKeyPressed(KEY_ESCAPE)) {
        e.id = 0;
    } else if (g.pressed && !IsHovered(r)) {
        out = e.buffer; committed = true; e.id = 0;
    }
    if (e.id == 0) return committed;

    DrawRectangleRec(r, Color{18, 20, 24, 255});
    DrawRectangleLinesEx(r, 1.0f, Accent);
    const int fs = FontSizeSmall;
    const int tw = MeasureText(e.buffer.c_str(), fs);
    const int ty = static_cast<int>(r.y + (r.height - static_cast<float>(fs)) * 0.5f);
    if (e.selectAll) DrawRectangle(static_cast<int>(r.x) + 3, ty - 1, tw + 2, fs + 2, Color{255, 140, 40, 110});
    DrawText(e.buffer.c_str(), static_cast<int>(r.x) + 4, ty, fs, Text);
    if (!e.selectAll && static_cast<int>(GetTime() * 2.0) % 2 == 0)
        DrawRectangle(static_cast<int>(r.x) + 5 + tw, ty, 1, fs, Text);
    return false;
}

bool TextField(WidgetId id, Rectangle r, std::string& value) {
    using namespace theme;
    if (EditActive(id)) {
        std::string out;
        if (EditBox(id, r, out)) { value = out; return true; }
        return false;
    }
    const bool hover = IsHovered(r);
    DrawRectangleRec(r, hover ? Color{36, 40, 48, 255} : Color{26, 28, 33, 255});
    DrawRectangleLinesEx(r, 1.0f, Border);
    TextIn(r, value, Text);
    if (g.pressed && hover) StartEditing(id, value);
    return false;
}

bool DragFloat(WidgetId id, Rectangle r, float& value, float speed, float minValue, float maxValue, const char* format) {
    using namespace theme;
    bool changed = false;

    if (EditActive(id)) {
        std::string out;
        if (EditBox(id, r, out)) {
            char* end = nullptr;
            const float parsed = std::strtof(out.c_str(), &end);
            while (end && *end == ' ') ++end;
            if (end == out.c_str() || (end && *end != '\0')) {
                Log::Warn("Editor", "Not a valid number: '" + out + "'");
            } else {
                const float clamped = std::min(std::max(parsed, minValue), maxValue);
                changed = clamped != value;
                value   = clamped;
            }
        }
        return changed;
    }

    const bool hover = IsHovered(r);
    if (g.pressed && hover && g.dragId == 0) {
        g.dragId = id; g.dragStartX = g.mouse.x; g.dragStartValue = value; g.dragMoved = false;
    }
    if (g.dragId == id) {
        if (g.down) {
            const float dx = g.mouse.x - g.dragStartX;
            if (std::fabs(dx) > 3.0f) g.dragMoved = true;
            if (g.dragMoved) {
                const float nv = std::min(std::max(g.dragStartValue + dx * speed, minValue), maxValue);
                changed = nv != value;
                value   = nv;
            }
        }
        if (g.released) {
            if (!g.dragMoved) {
                char text[48];
                std::snprintf(text, sizeof(text), format, static_cast<double>(value + 0.0f));
                StartEditing(id, text);
            }
            g.dragId = 0;
        }
    }

    const bool active = g.dragId == id && g.dragMoved;
    DrawRectangleRec(r, active ? Color{50, 56, 70, 255} : (hover ? Color{36, 40, 48, 255} : Color{26, 28, 33, 255}));
    DrawRectangleLinesEx(r, 1.0f, active ? Accent : Border);
    char text[48];
    std::snprintf(text, sizeof(text), format, static_cast<double>(value + 0.0f));
    TextIn(r, text, Text, FontSizeSmall, true);
    return changed;
}

void ScrollView(Rectangle view, float contentHeight, float& offset) {
    const float maxOffset = std::max(0.0f, contentHeight - view.height);
    if (IsHovered(view) && g.wheel != 0.0f) offset -= g.wheel * 36.0f;
    offset = std::min(std::max(offset, 0.0f), maxOffset);
    if (maxOffset > 0.0f) {
        const float trackH = view.height;
        const float thumbH = std::max(24.0f, trackH * (view.height / contentHeight));
        const float thumbY = view.y + (trackH - thumbH) * (offset / maxOffset);
        DrawRectangle(static_cast<int>(view.x + view.width - 6), static_cast<int>(thumbY), 4, static_cast<int>(thumbH),
                      Color{90, 98, 112, 160});
    }
}

}  // namespace forge::ui
