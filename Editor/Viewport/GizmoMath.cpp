#include "Editor/Viewport/GizmoMath.h"

#include <algorithm>
#include <cmath>

#include "raymath.h"

namespace forge::gizmo {

bool ClosestParamOnLine(const Ray& ray, Vector3 origin, Vector3 dir, float* t) {
    const Vector3 d1 = Vector3Normalize(ray.direction), d2 = Vector3Normalize(dir);
    const Vector3 r = Vector3Subtract(ray.position, origin);
    const float a = Vector3DotProduct(d1, d1), b = Vector3DotProduct(d1, d2), c = Vector3DotProduct(d2, d2);
    const float d = Vector3DotProduct(d1, r), e = Vector3DotProduct(d2, r);
    const float denom = a * c - b * b;
    if (std::fabs(denom) < 1e-5f) return false;
    // t is measured along the normalized axis direction.
    *t = (a * e - b * d) / denom;
    return true;
}

bool RayPlane(const Ray& ray, Vector3 point, Vector3 normal, Vector3* hit) {
    const float denom = Vector3DotProduct(normal, ray.direction);
    if (std::fabs(denom) < 1e-5f) return false;
    const float t = Vector3DotProduct(Vector3Subtract(point, ray.position), normal) / denom;
    if (t < 0.0f) return false;
    *hit = Vector3Add(ray.position, Vector3Scale(ray.direction, t));
    return true;
}

float SignedAngle(Vector3 axis, Vector3 from, Vector3 to) {
    const Vector3 n = Vector3Normalize(axis);
    const float y = Vector3DotProduct(n, Vector3CrossProduct(from, to));
    const float x = Vector3DotProduct(from, to);
    return std::atan2(y, x);
}

Matrix RotationAbout(Vector3 center, Vector3 axis, float angle) {
    Matrix m = MatrixMultiply(MatrixTranslate(-center.x, -center.y, -center.z), MatrixRotate(Vector3Normalize(axis), angle));
    return MatrixMultiply(m, MatrixTranslate(center.x, center.y, center.z));
}

float DistancePointSegment(Vector2 p, Vector2 a, Vector2 b) {
    const Vector2 ab = {b.x - a.x, b.y - a.y};
    const float len2 = ab.x * ab.x + ab.y * ab.y;
    float t = len2 > 1e-8f ? ((p.x - a.x) * ab.x + (p.y - a.y) * ab.y) / len2 : 0.0f;
    t = std::min(1.0f, std::max(0.0f, t));
    const Vector2 c = {a.x + ab.x * t, a.y + ab.y * t};
    return std::hypot(p.x - c.x, p.y - c.y);
}

void ApplyWorldMatrix(Scene& scene, ObjectId id, const Matrix& newWorld) {
    SceneObject* o = scene.Find(id);
    if (!o) return;
    const Matrix parentWorld = o->parent == kInvalidObject ? MatrixIdentity() : scene.WorldMatrix(o->parent);
    SetLocalFromMatrix(*o, MatrixMultiply(newWorld, MatrixInvert(parentWorld)));
}

}  // namespace forge::gizmo
