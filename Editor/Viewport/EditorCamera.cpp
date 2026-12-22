#include "Editor/Viewport/EditorCamera.h"

#include <algorithm>
#include <cmath>

#include "raymath.h"

namespace forge {

EditorCamera::EditorCamera() = default;

void EditorCamera::Orbit(float dyaw, float dpitch) {
    m_yaw -= dyaw;
    m_pitch = std::min(89.0f, std::max(-89.0f, m_pitch + dpitch));
}

Camera3D EditorCamera::ToCamera() const {
    const float yaw = m_yaw * DEG2RAD, pitch = m_pitch * DEG2RAD;
    const Vector3 offset = {m_distance * std::cos(pitch) * std::sin(yaw), m_distance * std::sin(pitch),
                            m_distance * std::cos(pitch) * std::cos(yaw)};
    Camera3D cam{};
    cam.position   = Vector3Add(m_target, offset);
    cam.target     = m_target;
    cam.up         = {0.0f, 1.0f, 0.0f};
    cam.fovy       = 60.0f;
    cam.projection = CAMERA_PERSPECTIVE;
    return cam;
}

void EditorCamera::Pan(float dx, float dy) {
    const Camera3D cam = ToCamera();
    const Vector3 forward = Vector3Normalize(Vector3Subtract(cam.target, cam.position));
    const Vector3 right   = Vector3Normalize(Vector3CrossProduct(forward, cam.up));
    const Vector3 up      = Vector3CrossProduct(right, forward);
    const float scale = m_distance * 0.0016f;
    m_target = Vector3Add(m_target, Vector3Add(Vector3Scale(right, -dx * scale), Vector3Scale(up, dy * scale)));
}

void EditorCamera::Fly(float forward, float right, float up, float dt) {
    const Camera3D cam = ToCamera();
    const Vector3 f = Vector3Normalize(Vector3Subtract(cam.target, cam.position));
    const Vector3 r = Vector3Normalize(Vector3CrossProduct(f, cam.up));
    const float speed = std::max(2.0f, m_distance) * 1.2f * dt;
    Vector3 move = Vector3Add(Vector3Scale(f, forward), Vector3Add(Vector3Scale(r, right), Vector3Scale(cam.up, up)));
    m_target = Vector3Add(m_target, Vector3Scale(move, speed));
}

void EditorCamera::Zoom(float wheel) {
    m_distance = std::min(500.0f, std::max(0.5f, m_distance * (1.0f - wheel * 0.1f)));
}

void EditorCamera::Focus(Vector3 point, float radius) {
    m_target   = point;
    m_distance = std::min(500.0f, std::max(2.0f, radius * 3.0f));
}

}  // namespace forge
