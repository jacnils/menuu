#pragma once

#include <arg.hpp>
#include <mouse.hpp>
#include <functional>

#ifdef MENUU_WINDOWS

enum class WinButtonType {
    LeftClick = 1,
    MiddleClick = 2,
    RightClick = 3,
    ScrollUp = 4,
    ScrollDown = 5,
};

struct WinMouse {
    ClickType click{};
    WinButtonType button{};
    std::function<void(Arg&)> func{};
    Arg arg{};
};

void buttonpress_win(WinButtonType button, int x, int y);

#endif
