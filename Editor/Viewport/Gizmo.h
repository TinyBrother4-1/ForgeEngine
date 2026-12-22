#pragma once
#include "Engine/Scene/Scene.h"
#include "raylib.h"

namespace forge {

enum class Tool { Select = 0, Translate, Rotate, Scale };

/// Transform gizmo for the selected object. Translate and rotate use the world axes; scale uses the
/// object's own axes. Handles are drawn and hit-tested in screen space with a constant on-screen size.
class Gizmo {
public:
    struct Input {
        Vector2 mouse{0, 0};   ///< Relative to the viewport's top-left corner.
        int     width = 1, height = 1;
        bool    mouseInside = false;
        bool    pressed = false, down = false, released = false;
    };

    /// Updates hover / drag state and applies edits to the scene. Returns true while the gizmo is
    /// hovered or dragged, so the caller must not treat the click as an object pick.
    bool Update(Scene& scene, ObjectId selected, Tool tool, const Camera3D& camera, const Input& in);

    /// Draws handles with 2D lines (call after EndMode3D, inside the viewport render texture).
    void Draw(const Scene& scene, ObjectId selected, Tool tool, const Camera3D& camera, int width, int height) const;

    bool Dragging() const { return m_activeAxis >= 0; }
    void CancelDrag() { m_activeAxis = -1; }

private:
    struct Frame {
        Vector3 origin{0, 0, 0};
        Vector3 axis[3];
        float   size = 1.0f;  ///< World length of a handle.
    };
    bool  MakeFrame(const Scene& scene, ObjectId id, Tool tool, const Camera3D& cam, Frame& out) const;
    int   HitTest(const Frame& f, Tool tool, const Camera3D& cam, const Input& in) const;
    bool  Project(Vector3 p, const Camera3D& cam, int w, int h, Vector2& out) const;

    int      m_hoverAxis  = -1;
    int      m_activeAxis = -1;
    Tool     m_dragTool   = Tool::Select;
    Matrix   m_startWorld{};
    Vector3  m_startScale{1, 1, 1};
    Vector3  m_startVec{0, 0, 0};   ///< Rotate: start offset from the pivot in the rotation plane.
    float    m_startT = 0.0f;       ///< Translate / scale: start parameter along the axis.
    Frame    m_dragFrame;
};

}  // namespace forge
