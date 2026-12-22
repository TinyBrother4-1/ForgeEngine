// Standalone tests for forge::Scene and forge::ClassifyAsset (no window needed).
#include <cmath>
#include <cstdio>

#include "Engine/Assets/AssetType.h"
#include "Engine/Scene/Scene.h"
#include "raymath.h"

using namespace forge;

static int g_failures = 0;
#define CHECK(cond)                                                                      \
    do {                                                                                 \
        if (!(cond)) {                                                                   \
            std::fprintf(stderr, "CHECK FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++g_failures;                                                                \
        }                                                                                \
    } while (0)

static bool NearMat(const Matrix& a, const Matrix& b, float eps = 1e-4f) {
    const float* pa = &a.m0; const float* pb = &b.m0;
    for (int i = 0; i < 16; ++i) if (std::fabs(pa[i] - pb[i]) > eps) return false;
    return true;
}

int main() {
    Scene s;
    ObjectId a = s.Create("A", MeshType::Cube);
    ObjectId b = s.Create("B", MeshType::Sphere);
    ObjectId c = s.Create("C", MeshType::None, a);
    CHECK(s.Count() == 3);
    CHECK(s.Roots().size() == 2);
    CHECK(s.Find(a)->children.size() == 1 && s.Find(c)->parent == a);
    CHECK(s.Create("bad", MeshType::None, 9999) != kInvalidObject);  // invalid parent -> root
    CHECK(s.Roots().size() == 3);

    // Cycle prevention
    CHECK(!s.SetParent(a, a));
    CHECK(!s.SetParent(a, c));
    CHECK(s.IsDescendantOf(c, a) && !s.IsDescendantOf(a, c));
    CHECK(!s.SetParent(a, 424242));

    // Rename
    CHECK(s.Rename(b, "  Ball "));
    CHECK(s.Find(b)->name == "Ball");
    CHECK(!s.Rename(b, "   "));
    CHECK(s.Find(b)->name == "Ball");
    CHECK(s.UniqueName("Ball") == "Ball (2)");
    CHECK(s.UniqueName("Fresh") == "Fresh");

    // Euler <-> matrix round trip
    SceneObject o;
    o.position = {1, 2, 3}; o.rotation = {30, 40, 50}; o.scale = {1, 2, 3};
    Scene t;
    ObjectId id = t.Create("T");
    *t.Find(id) = o; t.Find(id)->id = id; t.Find(id)->name = "T";
    Matrix m = t.LocalMatrix(id);
    SceneObject back; SetLocalFromMatrix(back, m);
    CHECK(std::fabs(back.rotation.x - 30) < 0.01f && std::fabs(back.rotation.y - 40) < 0.01f &&
          std::fabs(back.rotation.z - 50) < 0.01f);
    CHECK(std::fabs(back.scale.y - 2) < 1e-4f && std::fabs(back.position.z - 3) < 1e-4f);

    // Reparent keeps world transform
    Scene w;
    ObjectId p = w.Create("P");
    w.Find(p)->position = {5, 0, 0}; w.Find(p)->rotation = {0, 90, 0}; w.Find(p)->scale = {2, 2, 2};
    ObjectId ch = w.Create("Ch");
    w.Find(ch)->position = {1, 2, 3}; w.Find(ch)->rotation = {10, 20, 30};
    Matrix before = w.WorldMatrix(ch);
    CHECK(w.SetParent(ch, p));
    CHECK(NearMat(before, w.WorldMatrix(ch)));
    CHECK(w.SetParent(ch, kInvalidObject));
    CHECK(NearMat(before, w.WorldMatrix(ch)));
    CHECK(w.Roots().size() == 2);

    // Reparent without keepWorld keeps local values
    w.Find(ch)->position = {1, 1, 1};
    CHECK(w.SetParent(ch, p, false));
    CHECK(w.Find(ch)->position.x == 1.0f);

    // Visibility inheritance
    w.Find(p)->visible = false;
    CHECK(!w.IsEffectivelyVisible(ch) && !w.IsEffectivelyVisible(p));
    w.Find(p)->visible = true;
    CHECK(w.IsEffectivelyVisible(ch));

    // Destroy removes the whole subtree
    CHECK(w.Destroy(p));
    CHECK(w.Count() == 0 && w.Roots().empty() && w.Find(ch) == nullptr);
    CHECK(!w.Destroy(p));

    // Asset classification
    CHECK(ClassifyAsset("tree.GLB") == AssetType::Model);
    CHECK(ClassifyAsset(".png") == AssetType::Texture);
    CHECK(ClassifyAsset("a.b.wav") == AssetType::Audio);
    CHECK(ClassifyAsset("x.forge") == AssetType::ForgeScript);
    CHECK(ClassifyAsset("x.forgescene") == AssetType::Scene);
    CHECK(ClassifyAsset("README") == AssetType::Unknown);

    if (g_failures == 0) std::puts("test_scene: all checks passed");
    return g_failures == 0 ? 0 : 1;
}
