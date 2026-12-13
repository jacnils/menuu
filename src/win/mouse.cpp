

#include <win/win.hpp>

#ifdef MENUU_WINDOWS

#include <win/mouse.hpp>
#include <layout.hpp>
#include <menuu.hpp>

void buttonpress_win(WinButtonType button, int ex, int ey) {

    const ClickType click = layout::hit_test(ex, ey);


    for (auto& it : win_buttons) {
        if ((click == it.click || it.click == ClickType::ClickNone) && it.func && it.button == button) {
            it.func(it.arg);
        }
    }

    layout::deliver_click(static_cast<int>(button), ex, ey);
}

#endif
