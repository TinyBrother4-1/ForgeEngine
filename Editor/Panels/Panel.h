#pragma once
#include "raylib.h"

namespace forge {

/// Base class for editor panels. The dock space draws the frame and tab; the panel draws its content.
class Panel {
public:
    virtual ~Panel() = default;
    /// Tab title. Also the panel's unique id in the dock layout (no whitespace).
    virtual const char* Title() const = 0;

    /// Draws the panel into `content` (clipped to it).
    void Draw(Rectangle content);

protected:
    virtual void OnGui(Rectangle content) = 0;
};

}  // namespace forge
