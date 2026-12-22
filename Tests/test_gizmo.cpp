// Standalone tests for the gizmo math (no window needed).
#include <cmath>
#include <cstdio>

#include "Editor/Viewport/GizmoMath.h"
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

static bool Near(float a, float b, float eps = 1e-3f) { return std::fabs(a - b) < eps; }
static bool NearV(Vector3 a, Vector3 b, float eps = 1e-3f) { return Near(a.x, b.x, eps) && Near(a.y, b.y, eps) && Near(a.z, b.z, eps); }

int main() {
    // ---- closest point between a ray and an axis line --------------------------------
    {
        Ray ray{{3, 5, 0}, {0, -1, 0}};  // passes over x=3
        float t = 0;
        CHECK(gizmo::ClosestParamOnLine(ray, {0, 0, 0}, {1, 0, 0}, &t));
        CHECK(Near(t, 3.0f));
        Ray ray2{{-2, 4, 7}, Vector3Normalize({0, -1, -1})};  // crosses the line x=-2 somewhere
        CHECK(gizmo::ClosestParamOnLine(ray2, {1, 0, 0}, {1, 0, 0}, &t));
        CHECK(Near(t, -3.0f));  // x = -2 -> t = -3 from origin x=1
        Ray parallel{{0, 1, 0}, {1, 0, 0}};
        CHECK(!gizmo::ClosestParamOnLine(parallel, {0, 0, 0}, {1, 0, 0}, &t));
    }
    // ---- ray / plane --------------------------------------------------------------------------
    {
        Vector3 hit;
        CHECK(gizmo::RayPlane({{0, 5, 0}, {0, -1, 0}}, {0, 0, 0}, {0, 1, 0}, &hit) && NearV(hit, {0, 0, 0}));
        CHECK(!gizmo::RayPlane({{0, 5, 0}, {1, 0, 0}}, {0, 0, 0}, {0, 1, 0}, &hit));   // parallel
        CHECK(!gizmo::RayPlane({{0, 5, 0}, {0, 1, 0}}, {0, 0, 0}, {0, 1, 0}, &hit));   // plane behind the ray
    }
    // ---- signed angle matches the rotation matrix direction ------------------------------------------
    {
        const Vector3 axes[] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}, Vector3Normalize({1, 2, 3})};
        for (Vector3 axis : axes) {
            Vector3 from = Vector3Normalize(Vector3CrossProduct(axis, {0.3f, 0.9f, 0.1f}));
            const float angle = 0.9f;
            Vector3 to = Vector3Transform(from, MatrixRotate(axis, angle));
            CHECK(Near(gizmo::SignedAngle(axis, from, to), angle));
            CHECK(Near(gizmo::SignedAngle(axis, to, from), -angle));
        }
        // Rotation about a pivot keeps the pivot fixed and moves other points on a circle.
        const Matrix r = gizmo::RotationAbout({2, 0, 0}, {0, 1, 0}, PI);
        CHECK(NearV(Vector3Transform({2, 0, 0}, r), {2, 0, 0}));
        CHECK(NearV(Vector3Transform({3, 0, 0}, r), {1, 0, 0}));
    }
    // ---- 2D distance ---------------------------------------------------------------------------------------
    {
        CHECK(Near(gizmo::DistancePointSegment({5, 3}, {0, 0}, {10, 0}), 3.0f));
        CHECK(Near(gizmo::DistancePointSegment({-4, 3}, {0, 0}, {10, 0}), 5.0f));   // beyond the end: distance to endpoint
        CHECK(Near(gizmo::DistancePointSegment({1, 1}, {2, 2}, {2, 2}), std::sqrt(2.0f)));  // degenerate segment
    }
    // ---- applying a world matrix through a transformed parent ----------------------------------------------
    {
        Scene s;
        ObjectId parent = s.Create("P");
        s.Find(parent)->position = {10, 0, 0};
        s.Find(parent)->rotation = {0, 90, 0};
        s.Find(parent)->scale = {2, 2, 2};
        ObjectId child = s.Create("C", MeshType::Cube, parent);
        s.Find(child)->position = {1, 0, 0};

        // Translate by +3 on world X.
        Matrix w = s.WorldMatrix(child);
        const Vector3 before = {w.m12, w.m13, w.m14};
        w.m12 += 3.0f;
        gizmo::ApplyWorldMatrix(s, child, w);
        const Matrix after = s.WorldMatrix(child);
        CHECK(NearV({after.m12, after.m13, after.m14}, {before.x + 3, before.y, before.z}));

        // Rotate 90 degrees about world Y through the object's own position: position unchanged.
        const Matrix w2 = s.WorldMatrix(child);
        const Vector3 pivot = {w2.m12, w2.m13, w2.m14};
        gizmo::ApplyWorldMatrix(s, child, MatrixMultiply(w2, gizmo::RotationAbout(pivot, {0, 1, 0}, PI * 0.5f)));
        const Matrix w3 = s.WorldMatrix(child);
        CHECK(NearV({w3.m12, w3.m13, w3.m14}, pivot));
        // Its local X axis (world image of (1,0,0)) must have turned by 90 degrees about Y.
        const Vector3 ax2 = Vector3Normalize({w2.m0, w2.m1, w2.m2});
        const Vector3 ax3 = Vector3Normalize({w3.m0, w3.m1, w3.m2});
        CHECK(NearV(ax3, Vector3Transform(ax2, MatrixRotate({0, 1, 0}, PI * 0.5f)), 2e-3f));
        // The parent is untouched and the child's world scale is unchanged.
        CHECK(Near(Vector3Length({w3.m0, w3.m1, w3.m2}), Vector3Length({w2.m0, w2.m1, w2.m2}), 2e-3f));
        CHECK(s.Find(parent)->position.x == 10.0f);
    }
    // ---- light direction helper is the world -Y axis ----------------------------------------------------------
    {
        Scene s;
        ObjectId l = s.Create("L");
        const Matrix m = s.WorldMatrix(l);
        CHECK(NearV(Vector3Transform({0, -1, 0}, m), {0, -1, 0}));
        s.Find(l)->rotation = {0, 0, 90};
        const Matrix m2 = s.WorldMatrix(l);
        const Vector3 d = Vector3Subtract(Vector3Transform({0, -1, 0}, m2), Vector3Transform({0, 0, 0}, m2));
        CHECK(Near(Vector3Length(d), 1.0f));
        CHECK(!NearV(d, {0, -1, 0}));
    }

    if (g_failures == 0) std::puts("test_gizmo: all checks passed");
    return g_failures == 0 ? 0 : 1;
}
