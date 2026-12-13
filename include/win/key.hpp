#pragma once

#include <arg.hpp>
#include <functional>
#include <string>
#include <vector>

#ifdef MENUU_WINDOWS


enum : unsigned long {
    WinK_None       = 0,
    WinK_Space      = 0x0020,
    WinK_BackSpace  = 0xff08,
    WinK_Tab        = 0xff09,
    WinK_Return     = 0xff0d,
    WinK_Pause      = 0xff13,
    WinK_ScrollLock = 0xff14,
    WinK_Escape     = 0xff1b,
    WinK_Home       = 0xff50,
    WinK_Left       = 0xff51,
    WinK_Up         = 0xff52,
    WinK_Right      = 0xff53,
    WinK_Down       = 0xff54,
    WinK_PageUp     = 0xff55,
    WinK_PageDown   = 0xff56,
    WinK_End        = 0xff57,
    WinK_Print      = 0xff61,
    WinK_Insert     = 0xff63,
    WinK_F1         = 0xffbe,
    WinK_F2         = 0xffbf,
    WinK_F3         = 0xffc0,
    WinK_F4         = 0xffc1,
    WinK_F5         = 0xffc2,
    WinK_F6         = 0xffc3,
    WinK_F7         = 0xffc4,
    WinK_F8         = 0xffc5,
    WinK_F9         = 0xffc6,
    WinK_F10        = 0xffc7,
    WinK_F11        = 0xffc8,
    WinK_F12        = 0xffc9,
    WinK_Delete     = 0xffff,

};


enum : unsigned int {
    WIN_None  = 0,
    WIN_Shift = 1 << 0,
    WIN_Ctrl  = 1 << 1,
    WIN_Alt   = 1 << 2,
    WIN_Super = 1 << 3,
    WIN_AltGr = 1 << 4,
};

struct WinKey {
    int mode{};
    unsigned int mod{};
    unsigned long keysym{};
    std::function<void(Arg&)> func{};
    Arg arg{};
};

struct WinKeyList {
    std::string key{};
    unsigned long keysym{};
};

struct WinModList {
    std::string mod{};
    unsigned int modifier{};
};

const std::vector<WinKeyList>& win_key_list();
const std::vector<WinModList>& win_mod_list();

unsigned long win_codepoint_to_keysym(unsigned long codepoint);

void getcapsstate_win();

#endif
