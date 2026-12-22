#include "Editor/Panels/AssetBrowserPanel.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <system_error>

#include "Editor/UI/Ui.h"
#include "Engine/Assets/AssetType.h"
#include "Engine/Core/Log.h"

namespace fs = std::filesystem;

namespace forge {
namespace {

constexpr float kTileW = 86.0f;
constexpr float kTileH = 92.0f;

Color TypeColor(AssetType t) {
    switch (t) {
        case AssetType::Model:       return {96, 150, 230, 255};
        case AssetType::Texture:     return {110, 190, 120, 255};
        case AssetType::Material:    return {220, 120, 170, 255};
        case AssetType::Audio:       return {170, 120, 220, 255};
        case AssetType::Script:      return {200, 200, 110, 255};
        case AssetType::Scene:       return {230, 140, 70, 255};
        case AssetType::Prefab:      return {80, 190, 200, 255};
        case AssetType::ForgeScript: return {255, 110, 60, 255};
        default:                     return {120, 128, 140, 255};
    }
}

std::string Lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
    return s;
}

bool ValidFileName(const std::string& n) {
    if (n.empty() || n == "." || n == "..") return false;
    return n.find_first_of("/\\:*?\"<>|") == std::string::npos;
}

}  // namespace

bool AssetBrowserPanel::SetRoot(const fs::path& root) {
    std::error_code ec;
    fs::create_directories(root, ec);
    if (ec) {
        Log::Error("Assets", "Cannot create asset folder '" + root.string() + "': " + ec.message());
        m_ready = false;
        return false;
    }
    for (const char* sub : {"Models", "Textures", "Materials", "Audio", "Scripts", "Scenes", "Prefabs"}) {
        fs::create_directories(root / sub, ec);
        if (ec) Log::Warn("Assets", std::string("Cannot create folder '") + sub + "': " + ec.message());
    }
    m_root    = fs::absolute(root, ec);
    m_current = m_root;
    m_ready   = true;
    Log::Info("Assets", "Asset root: " + m_root.string());
    Refresh();
    return true;
}

void AssetBrowserPanel::Refresh() {
    m_entries.clear();
    m_selected = -1;
    m_renaming = -1;
    if (!m_ready) return;
    std::error_code ec;
    for (fs::directory_iterator it(m_current, ec), end; !ec && it != end; it.increment(ec)) {
        Entry e;
        e.path  = it->path();
        e.name  = e.path.filename().string();
        e.isDir = it->is_directory(ec);
        m_entries.push_back(std::move(e));
    }
    if (ec) Log::Error("Assets", "Cannot read '" + m_current.string() + "': " + ec.message());
    std::sort(m_entries.begin(), m_entries.end(), [](const Entry& a, const Entry& b) {
        if (a.isDir != b.isDir) return a.isDir;
        return Lower(a.name) < Lower(b.name);
    });
}

void AssetBrowserPanel::Navigate(const fs::path& dir) {
    m_current = dir;
    m_scroll  = 0.0f;
    Refresh();
}

std::string AssetBrowserPanel::RelativeLabel() const {
    std::error_code ec;
    fs::path rel = fs::relative(m_current, m_root, ec);
    std::string s = "Assets";
    if (!ec && rel != ".") s += "/" + rel.generic_string();
    return s;
}

void AssetBrowserPanel::BeginRename(int index) {
    if (index < 0 || index >= static_cast<int>(m_entries.size())) return;
    m_renaming = index;
    ui::StartEditing(ui::Id("asset_rename"), m_entries[index].name);
}

bool AssetBrowserPanel::ApplyRename(int index, const std::string& newName) {
    if (index < 0 || index >= static_cast<int>(m_entries.size())) return false;
    const Entry& e = m_entries[index];
    if (newName == e.name) return true;
    if (!ValidFileName(newName)) {
        Log::Warn("Assets", "Invalid name '" + newName + "'");
        return false;
    }
    const fs::path target = e.path.parent_path() / newName;
    std::error_code ec;
    if (fs::exists(target, ec)) {
        Log::Warn("Assets", "'" + newName + "' already exists");
        return false;
    }
    fs::rename(e.path, target, ec);
    if (ec) {
        Log::Error("Assets", "Rename failed: " + ec.message());
        return false;
    }
    Log::Info("Assets", "Renamed '" + e.name + "' to '" + newName + "'");
    Refresh();
    for (int i = 0; i < static_cast<int>(m_entries.size()); ++i)
        if (m_entries[i].name == newName) m_selected = i;
    return true;
}

void AssetBrowserPanel::DeleteEntry(int index) {
    if (index < 0 || index >= static_cast<int>(m_entries.size())) return;
    const Entry e = m_entries[index];
    std::error_code ec;
    fs::remove_all(e.path, ec);
    if (ec) Log::Error("Assets", "Delete failed for '" + e.name + "': " + ec.message());
    else Log::Info("Assets", "Deleted '" + e.name + "'");
    Refresh();
}

void AssetBrowserPanel::CreateFolder() {
    std::string name = "New Folder";
    std::error_code ec;
    for (int i = 2; fs::exists(m_current / name, ec); ++i) name = "New Folder " + std::to_string(i);
    fs::create_directory(m_current / name, ec);
    if (ec) {
        Log::Error("Assets", "Cannot create folder: " + ec.message());
        return;
    }
    Log::Info("Assets", "Created folder '" + name + "'");
    Refresh();
    for (int i = 0; i < static_cast<int>(m_entries.size()); ++i)
        if (m_entries[i].name == name) { m_selected = i; BeginRename(i); }
}

void AssetBrowserPanel::ImportDropped(const Rectangle& area) {
    if (!IsFileDropped()) return;
    FilePathList list = LoadDroppedFiles();
    if (!ui::IsHovered(area)) {
        Log::Warn("Assets", "Drop files onto the Assets panel to import them");
        UnloadDroppedFiles(list);
        return;
    }
    int imported = 0;
    for (unsigned int i = 0; i < list.count; ++i) {
        const fs::path src = list.paths[i];
        const fs::path dst = m_current / src.filename();
        std::error_code ec;
        if (fs::exists(dst, ec)) {
            Log::Warn("Assets", "Skipped '" + src.filename().string() + "': already exists in this folder");
            continue;
        }
        if (fs::is_directory(src, ec)) fs::copy(src, dst, fs::copy_options::recursive, ec);
        else fs::copy_file(src, dst, ec);
        if (ec) {
            Log::Error("Assets", "Import of '" + src.string() + "' failed: " + ec.message());
        } else {
            ++imported;
            Log::Info("Assets", "Imported '" + src.filename().string() + "' (" +
                                    AssetTypeName(ClassifyAsset(src.filename().string())) + ")");
        }
    }
    UnloadDroppedFiles(list);
    if (imported > 0) Refresh();
}

void AssetBrowserPanel::OnGui(Rectangle c) {
    using namespace ui::theme;
    if (!m_ready) {
        ui::Label(c.x + 12, c.y + 12, "Asset folder is not available (see Console).", Error);
        return;
    }

    // ---- toolbar ------------------------------------------------------------
    float x = c.x + 6.0f;
    const float y = c.y + 4.0f;
    const bool atRoot = m_current == m_root;
    if (ui::Button({x, y, 40, 22}, "Up", false, !atRoot)) Navigate(m_current.parent_path());
    x += 44;
    if (ui::Button({x, y, 92, 22}, "New Folder")) CreateFolder();
    x += 96;
    const bool hasSel = m_selected >= 0 && m_selected < static_cast<int>(m_entries.size());
    if (ui::Button({x, y, 60, 22}, "Rename", false, hasSel)) BeginRename(m_selected);
    x += 64;
    const bool armed = GetTime() < m_deleteArmedUntil;
    if (ui::Button({x, y, 70, 22}, armed ? "Confirm?" : "Delete", armed, hasSel)) {
        if (armed) { DeleteEntry(m_selected); m_deleteArmedUntil = 0.0; }
        else m_deleteArmedUntil = GetTime() + 3.0;
    }
    if (!hasSel) m_deleteArmedUntil = 0.0;
    x += 74;
    if (ui::Button({x, y, 64, 22}, "Refresh")) Refresh();
    x += 72;
    ui::TextIn({x, y, c.x + c.width - x - 6.0f, 22.0f}, RelativeLabel(), TextDim);

    // ---- tile grid ----------------------------------------------------------------
    const Rectangle area = {c.x, c.y + 30, c.width, c.height - 30};
    DrawRectangle(static_cast<int>(c.x), static_cast<int>(area.y - 1), static_cast<int>(c.width), 1, Border);
    ImportDropped(area);

    const int cols = std::max(1, static_cast<int>((area.width - 8) / kTileW));
    const int rowsN = (static_cast<int>(m_entries.size()) + cols - 1) / cols;
    ui::ScrollView(area, static_cast<float>(rowsN) * kTileH + 8, m_scroll);

    ui::PushClip(area);
    const Vector2 mouse = ui::MousePos();
    int hoverTile = -1;
    for (int i = 0; i < static_cast<int>(m_entries.size()); ++i) {
        const int col = i % cols, row = i / cols;
        const Rectangle t = {area.x + 6 + col * kTileW, area.y + 6 + row * kTileH - m_scroll, kTileW - 4, kTileH - 4};
        if (t.y + t.height < area.y || t.y > area.y + area.height) continue;
        const Entry& e = m_entries[i];
        const bool hover = ui::IsHovered(t);
        if (hover) hoverTile = i;

        if (i == m_selected) DrawRectangleRec(t, Color{255, 140, 40, 60});
        else if (hover) DrawRectangleRec(t, Color{255, 255, 255, 14});

        const Rectangle icon = {t.x + (t.width - 52) * 0.5f, t.y + 6, 52, 52};
        if (e.isDir) {
            const Color fc = {230, 190, 90, 255};
            DrawRectangle(static_cast<int>(icon.x), static_cast<int>(icon.y) + 6, 22, 8, fc);
            DrawRectangle(static_cast<int>(icon.x), static_cast<int>(icon.y) + 12, 52, 36, fc);
        } else {
            const AssetType type = ClassifyAsset(e.name);
            DrawRectangleRec(icon, TypeColor(type));
            std::string ext = fs::path(e.name).extension().string();
            if (!ext.empty()) ext.erase(0, 1);
            for (auto& ch : ext) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            if (ext.size() > 5) ext.resize(5);
            ui::TextIn(icon, ext.empty() ? "FILE" : ext, Color{20, 22, 26, 255}, FontSizeSmall, true);
        }

        const Rectangle nameR = {t.x, t.y + 62, t.width, 22};
        if (m_renaming == i && ui::EditActive(ui::Id("asset_rename"))) {
            std::string out;
            if (ui::EditBox(ui::Id("asset_rename"), nameR, out)) ApplyRename(i, out);
        } else {
            ui::TextIn(nameR, e.name, Text, FontSizeSmall, true);
        }
    }
    if (m_renaming >= 0 && !ui::EditActive(ui::Id("asset_rename"))) m_renaming = -1;

    if (ui::LeftPressed() && ui::IsHovered(area)) {
        m_pressTile = hoverTile;
        if (hoverTile >= 0 && m_renaming != hoverTile) {
            m_selected = hoverTile;
            if (ui::LeftDoubleClicked() && m_entries[hoverTile].isDir) {
                Navigate(m_entries[hoverTile].path);
                ui::PopClip();
                return;
            }
        } else if (hoverTile < 0) {
            m_selected = -1;
        }
    }

    // Start dragging a model / texture file out of the panel.
    if (m_pressTile >= 0 && m_pressTile < static_cast<int>(m_entries.size()) && ui::LeftDown() && !m_ctx.assetDrag.active) {
        const Vector2 o = ui::PressOrigin();
        const Entry& e = m_entries[static_cast<std::size_t>(m_pressTile)];
        const AssetType type = e.isDir ? AssetType::Unknown : ClassifyAsset(e.name);
        if (std::hypot(mouse.x - o.x, mouse.y - o.y) > 6.0f && (type == AssetType::Model || type == AssetType::Texture)) {
            m_ctx.assetDrag.active = true;
            m_ctx.assetDrag.path   = e.path.string();
            m_ctx.assetDrag.type   = type;
        }
    }
    if (!ui::LeftDown()) m_pressTile = -1;
    if (m_ctx.assetDrag.active) {
        if (IsKeyPressed(KEY_ESCAPE)) {
            m_ctx.assetDrag = AssetDrag{};
        } else {
            const std::string label = fs::path(m_ctx.assetDrag.path).filename().string();
            const Color col = TypeColor(m_ctx.assetDrag.type);
            ui::AddOverlay([label, col, mouse]() {
                const int w = MeasureText(label.c_str(), FontSizeSmall) + 20;
                DrawRectangle(static_cast<int>(mouse.x) + 12, static_cast<int>(mouse.y) + 8, w, 22, col);
                DrawText(label.c_str(), static_cast<int>(mouse.x) + 22, static_cast<int>(mouse.y) + 12, FontSizeSmall, Color{20, 22, 26, 255});
            });
        }
    }
    if (m_entries.empty()) ui::Label(c.x + 12, area.y + 12, "This folder is empty. Drop files here to import them.", TextDim);
    ui::PopClip();
}

}  // namespace forge
