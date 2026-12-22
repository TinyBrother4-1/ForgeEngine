// Standalone tests for forge::DockModel (no window needed).
#include <cmath>
#include <cstdio>

#include "Editor/Docking/DockModel.h"

using namespace forge;

static int g_failures = 0;
#define CHECK(cond)                                                                      \
    do {                                                                                 \
        if (!(cond)) {                                                                   \
            std::fprintf(stderr, "CHECK FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++g_failures;                                                                \
        }                                                                                \
    } while (0)

static DockModel MakeModel() {
    DockModel m;
    for (const char* id : {"Hierarchy", "Inspector", "Console", "Assets", "Viewport"}) m.AddPanelId(id);
    m.ResetToDefault();
    return m;
}

static bool Valid(const DockModel& m) {
    std::string err;
    const bool ok = m.Validate(&err);
    if (!ok) std::fprintf(stderr, "  validate: %s\n", err.c_str());
    return ok;
}

int main() {
    // ---- default layout ----------------------------------------------------
    DockModel m = MakeModel();
    CHECK(Valid(m));
    CHECK(m.Leaves().size() == 5);
    CHECK(m.Splits().size() == 4);

    m.ComputeLayout({0, 0, 1600, 800}, 5.0f, 100.0f);
    for (DockNode* leaf : m.Leaves()) {
        CHECK(leaf->rect.width > 50 && leaf->rect.height > 50);
        CHECK(leaf->rect.x >= 0 && leaf->rect.y >= 0);
        CHECK(leaf->rect.x + leaf->rect.width <= 1600.01f && leaf->rect.y + leaf->rect.height <= 800.01f);
    }
    CHECK(m.LeafAt({10, 400}) == m.FindLeafWithPanel("Hierarchy"));
    CHECK(m.FindLeafWithPanel("Nope") == nullptr);

    // ---- merge into tabs (Center) ---------------------------------------------
    DockNode* hier = m.FindLeafWithPanel("Hierarchy");
    CHECK(m.MovePanels({"Console"}, hier, DropZone::Center));
    CHECK(Valid(m));
    CHECK(m.Leaves().size() == 4);  // Console's old group disappeared
    CHECK(hier->tabs.size() == 2 && hier->tabs[1] == "Console" && hier->active == 1);

    // ---- reorder inside the tab bar -----------------------------------------------
    CHECK(m.MovePanels({"Console"}, hier, DropZone::TabBar, 0));
    CHECK(hier->tabs[0] == "Console" && hier->tabs[1] == "Hierarchy");
    CHECK(Valid(m));

    // ---- split: dock Inspector to the left of the viewport -----------------------------
    DockNode* view = m.FindLeafWithPanel("Viewport");
    CHECK(m.MovePanels({"Inspector"}, view, DropZone::Left));
    CHECK(Valid(m));
    CHECK(m.Leaves().size() == 4);
    view = m.FindLeafWithPanel("Viewport");
    CHECK(view->parent && view->parent->isSplit && view->parent->horizontal && view->parent->b.get() == view);
    CHECK(view->parent->a->tabs.size() == 1 && view->parent->a->tabs[0] == "Inspector");

    // ---- split vertically at the top of the assets group ---------------------------------
    DockNode* assets = m.FindLeafWithPanel("Assets");
    CHECK(m.MovePanels({"Hierarchy"}, assets, DropZone::Top));
    CHECK(Valid(m));
    assets = m.FindLeafWithPanel("Assets");
    CHECK(assets->parent->isSplit && !assets->parent->horizontal && assets->parent->b.get() == assets);

    // ---- invalid / no-op moves change nothing -----------------------------------------------
    const std::string before = m.Serialize();
    DockNode* viewLeaf = m.FindLeafWithPanel("Viewport");
    CHECK(!m.MovePanels({"Viewport"}, viewLeaf, DropZone::Left));          // onto itself
    CHECK(!m.MovePanels({"Viewport"}, viewLeaf, DropZone::Center));
    CHECK(!m.MovePanels({"Ghost"}, viewLeaf, DropZone::Center));           // unknown panel
    CHECK(!m.MovePanels({}, viewLeaf, DropZone::Center));
    CHECK(!m.MovePanels({"Assets"}, nullptr, DropZone::Center));
    CHECK(m.Serialize() == before);

    // ---- whole-group move -----------------------------------------------------------------------
    DockNode* grp = m.FindLeafWithPanel("Console");
    std::vector<std::string> ids = grp->tabs;
    CHECK(m.MovePanels(ids, m.FindLeafWithPanel("Viewport"), DropZone::Bottom));
    CHECK(Valid(m));

    // ---- root edge docking -----------------------------------------------------------------------------
    CHECK(m.DockAtRootEdge({"Assets"}, DropZone::Bottom));
    CHECK(Valid(m));
    CHECK(m.Root()->isSplit && !m.Root()->horizontal && std::fabs(m.Root()->ratio - 0.75f) < 1e-4f);
    CHECK(m.Root()->b->tabs.size() == 1 && m.Root()->b->tabs[0] == "Assets");
    CHECK(!m.DockAtRootEdge({"Assets"}, DropZone::Center));
    {
        DockModel solo;
        solo.AddPanelId("A");
        solo.ResetToDefault();
        CHECK(!solo.DockAtRootEdge({"A"}, DropZone::Left));  // nothing else to dock beside
    }

    // ---- splitter ratio from mouse -----------------------------------------------------------------------
    m = MakeModel();
    m.ComputeLayout({0, 0, 1000, 600}, 5.0f, 100.0f);
    DockNode* root = m.Root();
    m.SetSplitRatioFromMouse(root, {400, 300});
    CHECK(std::fabs(root->ratio - (400 - 2.5f) / 995.0f) < 1e-3f);
    m.SetSplitRatioFromMouse(root, {-500, 300});
    CHECK(root->ratio >= 0.02f);
    m.ComputeLayout({0, 0, 1000, 600}, 5.0f, 100.0f);
    CHECK(root->a->rect.width >= 99.9f);  // min pane size enforced

    // ---- serialization round trip ----------------------------------------------------------------------------
    m = MakeModel();
    m.MovePanels({"Console"}, m.FindLeafWithPanel("Hierarchy"), DropZone::Center);
    m.MovePanels({"Inspector"}, m.FindLeafWithPanel("Viewport"), DropZone::Right);
    const std::string text = m.Serialize();
    DockModel m2;
    for (const auto& id : m.PanelIds()) m2.AddPanelId(id);
    std::string err;
    CHECK(m2.Deserialize(text, &err));
    CHECK(Valid(m2));
    CHECK(m2.Serialize() == text);

    // ---- bad input is rejected and leaves the layout untouched ---------------------------------------------------
    const std::string good = m2.Serialize();
    for (const char* bad : {"", "garbage", "FORGE_LAYOUT 99\nT 0 1 Viewport", "FORGE_LAYOUT 1\nS H 0.5\nT 0 1 Viewport",
                            "FORGE_LAYOUT 1\nQ 1 2", "FORGE_LAYOUT 1\nT 0 2 Viewport"}) {
        CHECK(!m2.Deserialize(bad, &err));
        CHECK(!err.empty());
        CHECK(m2.Serialize() == good);
    }
    // No known panels at all -> rejected (a layout with only unknown ids has nothing to show).
    // (All 5 registered panels are added back when unknown ids are dropped, so this is accepted.)
    CHECK(m2.Deserialize("FORGE_LAYOUT 1\nT 0 1 Ghost", &err));
    CHECK(Valid(m2) && m2.Leaves().size() == 1 && m2.Leaves()[0]->tabs.size() == 5);

    // Unknown ids dropped, duplicates removed, missing panels appended, bad ratio/active clamped.
    CHECK(m2.Deserialize("FORGE_LAYOUT 1\nS V 7.5\n T 9 3 Viewport Ghost Viewport\n T 0 1 Console", &err));
    CHECK(Valid(m2));
    CHECK(m2.Root()->ratio <= 0.95f);
    CHECK(m2.FindLeafWithPanel("Inspector") != nullptr && m2.FindLeafWithPanel("Assets") != nullptr);
    CHECK(m2.FindLeafWithPanel("Viewport")->active == 0);

    if (g_failures == 0) std::puts("test_dock: all checks passed");
    return g_failures == 0 ? 0 : 1;
}
