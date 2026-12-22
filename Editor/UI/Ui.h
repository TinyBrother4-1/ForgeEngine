#pragma once
#include <functional>
#include <string>

#include "Editor/UI/Theme.h"
#include "raylib.h"

namespace forge::ui {

/// Tiny immediate-mode UI toolkit for the editor. Call BeginFrame() once per frame before any
/// widget, and DrawOverlays() + EndFrame() at the end. All state lives in this module.
using WidgetId = unsigned long long;

WidgetId Id(const char* text, WidgetId seed = 1469598103934665603ULL);
WidgetId Id(WidgetId seed, unsigned long long n);

void BeginFrame();
void EndFrame();

// ---- input ----------------------------------------------------------------
Vector2 MousePos();
bool    LeftPressed();
bool    LeftDown();
bool    LeftReleased();
bool    LeftDoubleClicked();   ///< True on the press that completes a double click.
Vector2 PressOrigin();         ///< Where the latest left press started.
float   Wheel();
/// Mouse is over `r` and inside the active clip rectangle.
bool    IsHovered(Rectangle r);
/// While blocked (during dock drags) IsHovered() always returns false so panels ignore the mouse.
void    SetInputBlocked(bool blocked);
/// True while a text edit box is (or was at the start of this frame) active; hotkeys should be ignored.
bool    IsEditingText();

// ---- clipping -------------------------------------------------------------
/// Clips drawing and hit-testing to `r` (intersected with the current clip). Must be paired with PopClip().
void PushClip(Rectangle r);
void PopClip();

// ---- drawing helpers --------------------------------------------------------
void        Label(float x, float y, const std::string& text, Color color, int size = theme::FontSizeSmall);
std::string FitText(const std::string& text, int maxWidth, int size = theme::FontSizeSmall);
/// Draws text truncated with "..." to fit r, vertically centered.
void TextIn(Rectangle r, const std::string& text, Color color, int size = theme::FontSizeSmall, bool center = false);
/// Queue drawing for the end of the frame (drag ghosts, popups), outside any clip.
void AddOverlay(std::function<void()> draw);
void DrawOverlays();

// ---- widgets --------------------------------------------------------------
/// Returns true when clicked (pressed and released inside).
bool Button(Rectangle r, const char* label, bool active = false, bool enabled = true);
/// Toggle button, returns true when `value` changed.
bool Toggle(Rectangle r, const char* label, bool& value);

/// Click-to-edit text box. Returns true on the frame the edit is committed (Enter / click away).
bool TextField(WidgetId id, Rectangle r, std::string& value);
/// Numeric field: drag horizontally to scrub, click without moving to type a value.
/// Returns true when `value` changed.
bool DragFloat(WidgetId id, Rectangle r, float& value, float speed = 0.05f, float minValue = -1.0e30f,
               float maxValue = 1.0e30f, const char* format = "%.3f");

// Low-level text editing, used for inline renames inside lists.
void StartEditing(WidgetId id, const std::string& initial);
bool EditActive(WidgetId id);
/// Draws and processes the edit box for `id` (must be active). Returns true if committed, text in `out`.
bool EditBox(WidgetId id, Rectangle r, std::string& out);

// ---- scrolling ------------------------------------------------------------
/// Mouse-wheel scrolling for a view; clamps `offset`, draws a scrollbar.
void ScrollView(Rectangle view, float contentHeight, float& offset);

}  // namespace forge::ui
