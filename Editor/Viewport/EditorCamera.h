#pragma once
#include "raylib.h"

namespace forge {

/// Orbit camera for the editor viewport: rotates around a target point.
class EditorCamera {
public:
    EditorCamera();

    void Orbit(float deltaYawDeg, float deltaPitchDeg);
    /// Moves the target in the camera plane; dx/dy in pixels.
    void Pan(float dxPixels, float dyPixels);
    /// Moves the target (and so the camera) along the camera's forward / right / world-up axes.
    void Fly(float forward, float right, float up, float dt);
    /// wheel > 0 zooms in.
    void Zoom(float wheel);
    /// Centers on a point at a distance that suits `radius`.
    void Focus(Vector3 point, float radius);

    Camera3D ToCamera() const;

private:
    Vector3 m_target{0.0f, 0.5f, 0.0f};
    float   m_yaw = 45.0f;      ///< Degrees around the Y axis.
    float   m_pitch = 28.0f;    ///< Degrees above the horizon.
    float   m_distance = 11.0f;
};

}  // namespace forge
