#pragma once

#include <x11/x11_libs.hpp>
#include <arg.hpp>
#include <functional>

struct Key {
    int mode{};
    unsigned int mod{};
    KeySym keysym{};
    std::function <void(Arg&)> func{};
    Arg arg{};
};


#define Ctrl ControlMask
#define Shift ShiftMask
#define Alt Mod1Mask
#define AltGr Mod3Mask
#define Super Mod4Mask
#define ShiftGr Mod5Mask

void updatenumlockmask();
void keypress_x11(XEvent& e);
void grabkeyboard_x11();
void getcapsstate();