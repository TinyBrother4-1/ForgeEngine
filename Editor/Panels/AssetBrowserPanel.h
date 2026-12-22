#pragma once
#include <filesystem>
#include <string>
#include <vector>

#include "Editor/EditorContext.h"
#include "Editor/Panels/Panel.h"

namespace forge {

/// Browses a real folder on disk (the project's asset root). Supports navigation, new folder,
/// rename, delete (with confirmation) and importing files by dropping them onto the panel.
/// Model and texture files can be dragged out into the viewport / inspector.
class AssetBrowserPanel : public Panel {
public:
    explicit AssetBrowserPanel(EditorContext& ctx) : m_ctx(ctx) {}

    /// Sets the asset root folder. It and the standard sub-folders are created if missing.
    /// Returns false (and logs an error) if the folder cannot be created.
    bool SetRoot(const std::filesystem::path& root);

    const char* Title() const override { return "Assets"; }

protected:
    void OnGui(Rectangle content) override;

private:
    struct Entry {
        std::string          name;
        bool                 isDir = false;
        std::filesystem::path path;
    };
    void Refresh();
    void Navigate(const std::filesystem::path& dir);
    void ImportDropped(const Rectangle& area);
    void BeginRename(int index);
    bool ApplyRename(int index, const std::string& newName);
    void DeleteEntry(int index);
    void CreateFolder();
    std::string RelativeLabel() const;

    EditorContext&        m_ctx;
    int                   m_pressTile = -1;
    std::filesystem::path m_root;
    std::filesystem::path m_current;
    std::vector<Entry>    m_entries;
    int                   m_selected = -1;
    int                   m_renaming = -1;
    double                m_deleteArmedUntil = 0.0;
    float                 m_scroll = 0.0f;
    bool                  m_ready = false;
};

}  // namespace forge
