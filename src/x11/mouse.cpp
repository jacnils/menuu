

#include <x11/mouse.hpp>
#include <x11/x11_libs.hpp>
#include <x11/init.hpp>
#include <options.hpp>
#include <menuu.hpp>
#include <macros.hpp>
#include <layout.hpp>
#include <iostream>

void buttonpress_x11(XEvent& e) {
    XButtonPressedEvent *ev = &e.xbutton;

    if (ev->window != win) return;


    const ClickType click = layout::hit_test(ev->x, ev->y);


    for (auto& it : buttons) {
        if ((click == it.click || it.click == ClickType::ClickNone) && it.func && it.button == static_cast<XButtonType>(ev->button)) {
            it.func(it.arg);
        }
    }

    layout::deliver_click(static_cast<int>(ev->button), ev->x, ev->y);
}
