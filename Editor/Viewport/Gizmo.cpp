#include "Editor/Viewport/Gizmo.h"

#include <algorithm>
#include <cmath>

#include "Editor/Viewport/GizmoMath.h"
#include "raymath.h"

namespace forge {
namespace {

constexpr float kPickPixels = 9.0f;
constexpr int   kRingSegments = 48;

Color AxisColor(int axis, bool highlight) {
    static const Color base[3]  = {{225, 70, 70, 255}, {90, 205, 90, 255}, {80, 130, 240, 255}};
    static const Color bright[3] = {{255, 150, 150, 255}, {170, 255, 150, 255}, {160, 200, 255, 255}};
    return highlight ? bright[axis] : base[axis];
}

Vector3 Perp(Vector3 axis, int which) {
    const Vector3 ref = std::fabs(axis.y) < 0.9f ? Vector3{0, 1, 0} : Vector3{1, 0, 0};
    const Vector3 u = Vector3Normalize(Vector3CrossProduct(axis, ref));
    return which == 0 ? u : Vector3CrossProduct(axis, u);
}

}  // namespace

bool Gizmo::Project(Vector3 p, const Camera3D& cam, int w, int h, Vector2& out) const {
    const Vector3 fwd = Vector3Normalize(Vector3Subtract(cam.target, cam.position));
    if (Vector3DotProduct(fwd, Vector3Subtract(p, cam.position)) <= 0.05f) return false;  // behind the camera
    out = GetWorldToScreenEx(p, cam, w, h);
    return true;
}

bool Gizmo::MakeFrame(const Scene& scene, ObjectId id, Tool tool, const Camera3D& cam, Frame& f) const {
    if (tool == Tool::Select || !scene.Find(id) || !scene.IsEffectivelyVisible(id)) return false;
    const Matrix w = scene.WorldMatrix(id);
    f.origin = {w.m12, w.m13, w.m14};
    if (tool == Tool::Scale) {
        f.axis[0] = Vector3Normalize({w.m0, w.m1, w.m2});
        f.axis[1] = Vector3Normalize({w.m4, w.m5, w.m6});
        f.axis[2] = Vector3Normalize({w.m8, w.m9, w.m10});
    } else {
        f.axis[0] = {1, 0, 0}; f.axis[1] = {0, 1, 0}; f.axis[2] = {0, 0, 1};
    }
    f.size = std::max(0.05f, Vector3Distance(cam.position, f.origin) * 0.17f);
    return true;
}

int Gizmo::HitTest(const Frame& f, Tool tool, const Camera3D& cam, const Input& in) const {
    int best = -1;
    float bestDist = kPickPixels;
    Vector2 o;
    if (!Project(f.origin, cam, in.width, in.height, o)) return -1;
    for (int a = 0; a < 3; ++a) {
        float d = 1e9f;
        if (tool == Tool::Rotate) {
            const Vector3 u = Perp(f.axis[a], 0), v = Perp(f.axis[a], 1);
            const float r = f.size * 0.85f;
            Vector2 prev{};
            bool havePrev = false;
            for (int i = 0; i <= kRingSegments; ++i) {
                const float th = 2.0f * PI * static_cast<float>(i) / kRingSegments;
                const Vector3 p = Vector3Add(f.origin, Vector3Add(Vector3Scale(u, std::cos(th) * r), Vector3Scale(v, std::sin(th) * r)));
                Vector2 s;
                const bool ok = Project(p, cam, in.width, in.height, s);
                if (ok && havePrev) d = std::min(d, gizmo::DistancePointSegment(in.mouse, prev, s));
                prev = s;
                havePrev = ok;
            }
        } else {
            Vector2 e;
            if (!Project(Vector3Add(f.origin, Vector3Scale(f.axis[a], f.size)), cam, in.width, in.height, e)) continue;
            d = gizmo::DistancePointSegment(in.mouse, o, e);
        }
        if (d < bestDist) { bestDist = d; best = a; }
    }
    return best;
}

bool Gizmo::Update(Scene& scene, ObjectId selected, Tool tool, const Camera3D& cam, const Input& in) {
    Frame f;
    const bool have = MakeFrame(scene, selected, tool, cam, f);
    if (!have) { m_hoverAxis = -1; m_activeAxis = -1; return false; }

    // ---- dragging -------------------------------------------------------------
    if (m_activeAxis >= 0) {
        if (!in.down || tool != m_dragTool || !scene.Find(selected)) {
            m_activeAxis = -1;
            return in.released;  // swallow the release so it is not read as a pick
        }
        const Ray ray = GetScreenToWorldRayEx(in.mouse, cam, in.width, in.height);
        const Frame& d = m_dragFrame;
        const int a = m_activeAxis;
        if (m_dragTool == Tool::Translate) {
            float t;
            if (gizmo::ClosestParamOnLine(ray, d.origin, d.axis[a], &t)) {
                Matrix w = m_startWorld;
                const Vector3 np = Vector3Add(d.origin, Vector3Scale(d.axis[a], t - m_startT));
                w.m12 = np.x; w.m13 = np.y; w.m14 = np.z;
                gizmo::ApplyWorldMatrix(scene, selected, w);
            }
        } else if (m_dragTool == Tool::Rotate) {
            Vector3 hit;
            if (gizmo::RayPlane(ray, d.origin, d.axis[a], &hit)) {
                const float angle = gizmo::SignedAngle(d.axis[a], m_startVec, Vector3Subtract(hit, d.origin));
                gizmo::ApplyWorldMatrix(scene, selected,
                                        MatrixMultiply(m_startWorld, gizmo::RotationAbout(d.origin, d.axis[a], angle)));
            }
        } else if (m_dragTool == Tool::Scale) {
            float t;
            if (gizmo::ClosestParamOnLine(ray, d.origin, d.axis[a], &t) && std::fabs(m_startT) > 1e-3f) {
                const float factor = std::min(100.0f, std::max(0.01f, t / m_startT));
                SceneObject* o = scene.Find(selected);
                Vector3 s = m_startScale;
                (a == 0 ? s.x : a == 1 ? s.y : s.z) *= factor;
                o->scale = s;
            }
        }
        return true;
    }

    // ---- hover / start drag ----------------------------------------------------------
    m_hoverAxis = in.mouseInside ? HitTest(f, tool, cam, in) : -1;
    if (m_hoverAxis >= 0 && in.pressed) {
        const Ray ray = GetScreenToWorldRayEx(in.mouse, cam, in.width, in.height);
        const int a = m_hoverAxis;
        bool ok = false;
        if (tool == Tool::Rotate) {
            Vector3 hit;
            if (gizmo::RayPlane(ray, f.origin, f.axis[a], &hit)) { m_startVec = Vector3Subtract(hit, f.origin); ok = Vector3Length(m_startVec) > 1e-4f; }
        } else {
            ok = gizmo::ClosestParamOnLine(ray, f.origin, f.axis[a], &m_startT);
            if (tool == Tool::Scale) ok = ok && std::fabs(m_startT) > 1e-3f;
        }
        if (ok) {
            m_activeAxis = a;
            m_dragTool   = tool;
            m_dragFrame  = f;
            m_startWorld = scene.WorldMatrix(selected);
            m_startScale = scene.Find(selected)->scale;
            return true;
        }
    }
    return m_hoverAxis >= 0;
}

void Gizmo::Draw(const Scene& scene, ObjectId selected, Tool tool, const Camera3D& cam, int w, int h) const {
    Frame f;
    if (!MakeFrame(scene, selected, tool, cam, f)) return;
    Vector2 o;
    if (!Project(f.origin, cam, w, h, o)) return;

    for (int a = 0; a < 3; ++a) {
        if (m_activeAxis >= 0 && a != m_activeAxis) continue;
        const bool hot = a == m_hoverAxis || a == m_activeAxis;
        const Color col = AxisColor(a, hot);
        const float thick = hot ? 4.0f : 3.0f;
        if (tool == Tool::Rotate) {
            const Vector3 u = Perp(f.axis[a], 0), v = Perp(f.axis[a], 1);
            const float r = f.size * 0.85f;
            Vector2 prev{};
            bool havePrev = false;
            for (int i = 0; i <= kRingSegments; ++i) {
                const float th = 2.0f * PI * static_cast<float>(i) / kRingSegments;
                const Vector3 p = Vector3Add(f.origin, Vector3Add(Vector3Scale(u, std::cos(th) * r), Vector3Scale(v, std::sin(th) * r)));
                Vector2 s;
                const bool ok = Project(p, cam, w, h, s);
                if (ok && havePrev) DrawLineEx(prev, s, thick - 1.0f, col);
                prev = s;
                havePrev = ok;
            }
            continue;
        }
        Vector2 e;
        if (!Project(Vector3Add(f.origin, Vector3Scale(f.axis[a], f.size)), cam, w, h, e)) continue;
        DrawLineEx(o, e, thick, col);
        const Vector2 dir = Vector2Normalize(Vector2Subtract(e, o));
        const Vector2 nrm = {-dir.y, dir.x};
        if (tool == Tool::Translate) {  // arrow head
            const Vector2 tip = Vector2Add(e, Vector2Scale(dir, 14.0f));
            const Vector2 b1 = Vector2Add(e, Vector2Scale(nrm, 6.0f)), b2 = Vector2Subtract(e, Vector2Scale(nrm, 6.0f));
            DrawTriangle(tip, b2, b1, col);
            DrawTriangle(tip, b1, b2, col);
        } else {  // scale: square end
            DrawRectangleV({e.x - 6, e.y - 6}, {12, 12}, col);
        }
    }
    DrawCircleV(o, 4.0f, Color{240, 240, 245, 255});
}

}  // namespace forge
