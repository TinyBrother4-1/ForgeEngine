#include "Editor/Panels/Panel.h"

#include "Editor/UI/Ui.h"

namespace forge {

void Panel::Draw(Rectangle content) {
    ui::PushClip(content);
    OnGui(content);
    ui::PopClip();
}

}  // namespace forge
