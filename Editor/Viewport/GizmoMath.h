#pragma once
#include "Engine/Scene/Scene.h"
#include "raylib.h"

namespace forge::gizmo {

/// Parameter t such that origin + t*dir is the point on the line closest to the ray.
/// Returns false if the ray is (nearly) parallel to the line.
bool ClosestParamOnLine(const Ray& ray, Vector3 origin, Vector3 dir, float* t);

/// Intersects a ray with the plane through `point` with normal `normal`. False if parallel or behind the ray.
bool RayPlane(const Ray& ray, Vector3 point, Vector3 normal, Vector3* hit);

/// Signed angle (radians) that rotates vector `from` onto vector `to` around `axis` (right-handed,
/// consistent with raymath's MatrixRotate).
float SignedAngle(Vector3 axis, Vector3 from, Vector3 to);

/// Rotation by `angle` radians about `axis` passing through `center`, as a world-space matrix.
Matrix RotationAbout(Vector3 center, Vector3 axis, float angle);

/// Shortest distance in pixels from a point to a 2D segment.
float DistancePointSegment(Vector2 p, Vector2 a, Vector2 b);

/// Sets an object's local transform so that its world matrix becomes `newWorld`.
void ApplyWorldMatrix(Scene& scene, ObjectId id, const Matrix& newWorld);

}  // namespace forge::gizmo
