#pragma once
#include "raylib.h"

namespace forge::ui {

/// Editor color palette and metrics.
namespace theme {
inline constexpr Color Background  = {24, 26, 30, 255};
inline constexpr Color PanelBg     = {32, 35, 41, 255};
inline constexpr Color Bar         = {40, 44, 52, 255};
inline constexpr Color Border      = {58, 63, 74, 255};
inline constexpr Color Text        = {222, 226, 232, 255};
inline constexpr Color TextDim     = {140, 148, 160, 255};
inline constexpr Color Accent      = {255, 140, 40, 255};
inline constexpr Color Warning     = {240, 190, 60, 255};
inline constexpr Color Error       = {235, 90, 90, 255};

inline constexpr int TitleBarHeight  = 34;
inline constexpr int StatusBarHeight = 26;
inline constexpr int FontSize        = 16;
inline constexpr int FontSizeSmall   = 14;
}  // namespace theme

}  // namespace forge::ui
