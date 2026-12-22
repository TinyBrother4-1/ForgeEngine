#include "Editor/Docking/DockModel.h"

#include <algorithm>
#include <cstdio>
#include <sstream>

#include "raymath.h"

namespace forge {
namespace {

std::unique_ptr<DockNode> MakeLeaf(std::vector<std::string> tabs) {
    auto n = std::make_unique<DockNode>();
    n->tabs = std::move(tabs);
    return n;
}

std::unique_ptr<DockNode> MakeSplit(bool horizontal, float ratio, std::unique_ptr<DockNode> a, std::unique_ptr<DockNode> b) {
    auto n = std::make_unique<DockNode>();
    n->isSplit = true;
    n->horizontal = horizontal;
    n->ratio = ratio;
    a->parent = n.get();
    b->parent = n.get();
    n->a = std::move(a);
    n->b = std::move(b);
    return n;
}

bool Contains(const std::vector<std::string>& v, const std::string& s) {
    return std::find(v.begin(), v.end(), s) != v.end();
}

void Collect(DockNode* n, std::vector<DockNode*>* leaves, std::vector<DockNode*>* splits) {
    if (!n) return;
    if (n->isSplit) {
        if (splits) splits->push_back(n);
        Collect(n->a.get(), leaves, splits);
        Collect(n->b.get(), leaves, splits);
    } else if (leaves) {
        leaves->push_back(n);
    }
}

void SetParents(DockNode* n, DockNode* parent) {
    if (!n) return;
    n->parent = parent;
    SetParents(n->a.get(), n);
    SetParents(n->b.get(), n);
}

void WriteNode(const DockNode* n, int depth, std::ostringstream& out) {
    const std::string pad(static_cast<std::size_t>(depth) * 2, ' ');
    if (n->isSplit) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "%.4f", static_cast<double>(n->ratio));
        out << pad << "S " << (n->horizontal ? 'H' : 'V') << ' ' << buf << '\n';
        WriteNode(n->a.get(), depth + 1, out);
        WriteNode(n->b.get(), depth + 1, out);
    } else {
        out << pad << "T " << n->active << ' ' << n->tabs.size();
        for (const auto& t : n->tabs) out << ' ' << t;
        out << '\n';
    }
}

struct Parser {
    std::istringstream in;
    std::string        error;
    int                depth = 0;

    explicit Parser(const std::string& text) : in(text) {}

    std::unique_ptr<DockNode> ParseNode() {
        if (++depth > 24) { error = "layout nesting is too deep"; return nullptr; }
        std::string tok;
        if (!(in >> tok)) { error = "unexpected end of layout"; return nullptr; }
        std::unique_ptr<DockNode> result;
        if (tok == "S") {
            std::string orient;
            float ratio = 0.5f;
            if (!(in >> orient >> ratio) || (orient != "H" && orient != "V")) {
                error = "malformed split";
                return nullptr;
            }
            auto a = ParseNode();
            if (!a) return nullptr;
            auto b = ParseNode();
            if (!b) return nullptr;
            result = MakeSplit(orient == "H", std::min(0.95f, std::max(0.05f, ratio)), std::move(a), std::move(b));
        } else if (tok == "T") {
            int active = 0, count = 0;
            if (!(in >> active >> count) || count < 0 || count > 64) { error = "malformed tab group"; return nullptr; }
            std::vector<std::string> names;
            for (int i = 0; i < count; ++i) {
                std::string name;
                if (!(in >> name)) { error = "tab group is truncated"; return nullptr; }
                names.push_back(name);
            }
            result = MakeLeaf(std::move(names));
            result->active = active;
        } else {
            error = "unknown token '" + tok + "'";
            return nullptr;
        }
        --depth;
        return result;
    }
};

}  // namespace

void DockModel::AddPanelId(const std::string& id) {
    if (!id.empty() && !Contains(m_ids, id)) m_ids.push_back(id);
}

std::unique_ptr<DockNode>& DockModel::SlotOf(DockNode* n) {
    if (!n->parent) return m_root;
    return n->parent->a.get() == n ? n->parent->a : n->parent->b;
}

void DockModel::ResetToDefault() {
    auto bottom = MakeSplit(true, 0.55f, MakeLeaf({"Console"}), MakeLeaf({"Assets"}));
    auto center = MakeSplit(false, 0.70f, MakeLeaf({"Viewport"}), std::move(bottom));
    auto right  = MakeSplit(true, 0.78f, std::move(center), MakeLeaf({"Inspector"}));
    m_root      = MakeSplit(true, 0.19f, MakeLeaf({"Hierarchy"}), std::move(right));
    SetParents(m_root.get(), nullptr);
    Sanitize();
}

bool DockModel::Sanitize() {
    // Drop unknown / duplicate ids and clamp active indices.
    std::vector<std::string> seen;
    for (DockNode* leaf : Leaves()) {
        std::vector<std::string> kept;
        for (const auto& t : leaf->tabs) {
            if (Contains(m_ids, t) && !Contains(seen, t)) { kept.push_back(t); seen.push_back(t); }
        }
        leaf->tabs = std::move(kept);
        leaf->active = std::min(std::max(leaf->active, 0), std::max(0, static_cast<int>(leaf->tabs.size()) - 1));
    }
    // Remove empty leaves (collapsing their parent splits).
    for (;;) {
        DockNode* empty = nullptr;
        for (DockNode* leaf : Leaves())
            if (leaf->tabs.empty()) { empty = leaf; break; }
        if (!empty) break;
        RemoveLeaf(empty);
    }
    // Add panels that are registered but missing.
    for (const auto& id : m_ids) {
        if (Contains(seen, id)) continue;
        if (!m_root) m_root = MakeLeaf({});
        std::vector<DockNode*> leaves = Leaves();
        leaves.front()->tabs.push_back(id);
    }
    return m_root != nullptr;
}

std::vector<DockNode*> DockModel::Leaves() const {
    std::vector<DockNode*> v;
    Collect(m_root.get(), &v, nullptr);
    return v;
}
std::vector<DockNode*> DockModel::Splits() const {
    std::vector<DockNode*> v;
    Collect(m_root.get(), nullptr, &v);
    return v;
}

DockNode* DockModel::FindLeafWithPanel(const std::string& id) const {
    for (DockNode* leaf : Leaves())
        if (Contains(leaf->tabs, id)) return leaf;
    return nullptr;
}

DockNode* DockModel::LeafAt(Vector2 p) const {
    for (DockNode* leaf : Leaves())
        if (CheckCollisionPointRec(p, leaf->rect)) return leaf;
    return nullptr;
}

void DockModel::ComputeLayout(Rectangle area, float splitterWidth, float minPaneSize) {
    m_splitterW = splitterWidth;
    m_minPane   = minPaneSize;
    if (m_root) Layout(m_root.get(), area);
}

void DockModel::Layout(DockNode* n, Rectangle r) {
    n->rect = r;
    if (!n->isSplit) return;
    const float sw = m_splitterW;
    const float total = std::max(0.0f, (n->horizontal ? r.width : r.height) - sw);
    float first = total * n->ratio;
    if (total >= 2.0f * m_minPane) first = std::min(std::max(first, m_minPane), total - m_minPane);
    first = std::min(std::max(first, 0.0f), total);
    n->axisStart = n->horizontal ? r.x : r.y;
    n->axisTotal = std::max(1.0f, total);
    if (n->horizontal) {
        n->splitter = {r.x + first, r.y, sw, r.height};
        Layout(n->a.get(), {r.x, r.y, first, r.height});
        Layout(n->b.get(), {r.x + first + sw, r.y, total - first, r.height});
    } else {
        n->splitter = {r.x, r.y + first, r.width, sw};
        Layout(n->a.get(), {r.x, r.y, r.width, first});
        Layout(n->b.get(), {r.x, r.y + first + sw, r.width, total - first});
    }
}

void DockModel::SetSplitRatioFromMouse(DockNode* split, Vector2 mouse) {
    if (!split || !split->isSplit) return;
    const float pos = split->horizontal ? mouse.x : mouse.y;
    split->ratio = std::min(0.98f, std::max(0.02f, (pos - split->axisStart - m_splitterW * 0.5f) / split->axisTotal));
}

void DockModel::RemoveLeaf(DockNode* leaf) {
    DockNode* parent = leaf->parent;
    if (!parent) { m_root.reset(); return; }
    std::unique_ptr<DockNode>& parentSlot = SlotOf(parent);
    std::unique_ptr<DockNode> sibling = std::move(parent->a.get() == leaf ? parent->b : parent->a);
    sibling->parent = parent->parent;
    parentSlot = std::move(sibling);  // destroys the old parent split and the removed leaf
}

void DockModel::RemovePanel(const std::string& id) {
    DockNode* leaf = FindLeafWithPanel(id);
    if (!leaf) return;
    auto it = std::find(leaf->tabs.begin(), leaf->tabs.end(), id);
    const int index = static_cast<int>(it - leaf->tabs.begin());
    leaf->tabs.erase(it);
    if (leaf->tabs.empty()) { RemoveLeaf(leaf); return; }
    if (leaf->active > index || leaf->active >= static_cast<int>(leaf->tabs.size())) --leaf->active;
    leaf->active = std::max(0, leaf->active);
}

bool DockModel::MovePanels(const std::vector<std::string>& ids, DockNode* target, DropZone zone, int insertIndex) {
    if (ids.empty() || !target || target->isSplit || zone == DropZone::None) return false;
    for (const auto& id : ids)
        if (!FindLeafWithPanel(id)) return false;

    bool allIn = true;
    for (const auto& t : target->tabs)
        if (!Contains(ids, t)) { allIn = false; break; }
    if (allIn) return false;  // would dock a group onto itself

    int index = std::max(0, insertIndex);
    if (zone == DropZone::TabBar) {
        int before = 0;
        for (int i = 0; i < index && i < static_cast<int>(target->tabs.size()); ++i)
            if (Contains(ids, target->tabs[static_cast<std::size_t>(i)])) ++before;
        index -= before;
    }

    for (const auto& id : ids) RemovePanel(id);  // `target` stays valid: it keeps at least one tab

    if (zone == DropZone::Center || zone == DropZone::TabBar) {
        const int at = zone == DropZone::Center ? static_cast<int>(target->tabs.size())
                                                : std::min(index, static_cast<int>(target->tabs.size()));
        target->tabs.insert(target->tabs.begin() + at, ids.begin(), ids.end());
        target->active = at;
        return true;
    }

    const bool horizontal = zone == DropZone::Left || zone == DropZone::Right;
    const bool newFirst   = zone == DropZone::Left || zone == DropZone::Top;
    DockNode* parent = target->parent;
    std::unique_ptr<DockNode> old = std::move(SlotOf(target));
    auto fresh = MakeLeaf(ids);
    auto split = newFirst ? MakeSplit(horizontal, 0.5f, std::move(fresh), std::move(old))
                          : MakeSplit(horizontal, 0.5f, std::move(old), std::move(fresh));
    split->parent = parent;
    if (!parent) m_root = std::move(split);
    else (parent->a ? parent->b : parent->a) = std::move(split);
    return true;
}

bool DockModel::DockAtRootEdge(const std::vector<std::string>& ids, DropZone edge) {
    if (ids.empty() || !m_root) return false;
    if (edge != DropZone::Left && edge != DropZone::Right && edge != DropZone::Top && edge != DropZone::Bottom) return false;
    for (const auto& id : ids)
        if (!FindLeafWithPanel(id)) return false;
    bool everything = true;
    for (const auto& id : m_ids)
        if (!Contains(ids, id)) { everything = false; break; }
    if (everything) return false;

    for (const auto& id : ids) RemovePanel(id);
    const bool horizontal = edge == DropZone::Left || edge == DropZone::Right;
    const bool newFirst   = edge == DropZone::Left || edge == DropZone::Top;
    auto fresh = MakeLeaf(ids);
    auto old   = std::move(m_root);
    m_root = newFirst ? MakeSplit(horizontal, 0.25f, std::move(fresh), std::move(old))
                      : MakeSplit(horizontal, 0.75f, std::move(old), std::move(fresh));
    m_root->parent = nullptr;
    return true;
}

bool DockModel::Validate(std::string* error) const {
    auto fail = [&](const std::string& m) { if (error) *error = m; return false; };
    if (!m_root) return fail("no root");
    std::vector<std::string> seen;
    std::vector<const DockNode*> stack{m_root.get()};
    if (m_root->parent) return fail("root has a parent");
    while (!stack.empty()) {
        const DockNode* n = stack.back();
        stack.pop_back();
        if (n->isSplit) {
            if (!n->a || !n->b) return fail("split without two children");
            if (n->a->parent != n || n->b->parent != n) return fail("bad parent pointer");
            stack.push_back(n->a.get());
            stack.push_back(n->b.get());
        } else {
            if (n->tabs.empty()) return fail("empty tab group");
            if (n->active < 0 || n->active >= static_cast<int>(n->tabs.size())) return fail("active tab out of range");
            for (const auto& t : n->tabs) {
                if (Contains(seen, t)) return fail("panel '" + t + "' appears twice");
                seen.push_back(t);
            }
        }
    }
    for (const auto& id : m_ids)
        if (!Contains(seen, id)) return fail("panel '" + id + "' is missing");
    if (seen.size() != m_ids.size()) return fail("unregistered panel in layout");
    return true;
}

std::string DockModel::Serialize() const {
    std::ostringstream out;
    out << "FORGE_LAYOUT " << kFormatVersion << '\n';
    if (m_root) WriteNode(m_root.get(), 0, out);
    return out.str();
}

bool DockModel::Deserialize(const std::string& text, std::string* error) {
    auto fail = [&](const std::string& m) { if (error) *error = m; return false; };
    Parser p(text);
    std::string magic;
    int version = 0;
    if (!(p.in >> magic >> version) || magic != "FORGE_LAYOUT") return fail("not a Forge layout file");
    if (version != kFormatVersion) return fail("unsupported layout version " + std::to_string(version));
    auto root = p.ParseNode();
    if (!root) return fail(p.error);

    std::unique_ptr<DockNode> backup = std::move(m_root);
    m_root = std::move(root);
    SetParents(m_root.get(), nullptr);
    if (!Sanitize() || !Validate(error)) {
        m_root = std::move(backup);
        return fail(error && !error->empty() ? *error : "layout contains no known panels");
    }
    return true;
}

}  // namespace forge
