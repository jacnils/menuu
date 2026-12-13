

#include <win/win.hpp>

#ifdef MENUU_WINDOWS

#include <menuu.hpp>
#include <draw.hpp>
#include <options.hpp>
#include <cstring>

unsigned long win_codepoint_to_keysym(unsigned long cp) {
    if (cp < 0x20 || cp == 0x7f || (cp >= 0x80 && cp < 0xa0)) {
        return 0;
    }

    if (cp <= 0xff) {
        return cp;
    }

    return 0x01000000UL + cp;
}

const std::vector<WinKeyList>& win_key_list() {
    static const std::vector<WinKeyList> list = [] {
        std::vector<WinKeyList> l{
            { "None",       0 },
            { "Space",      WinK_Space },
            { "Enter",      WinK_Return },
            { "Tab",        WinK_Tab },
            { "grave",      '`' },
            { "bar",        '|' },
            { "F1",         WinK_F1 },
            { "F2",         WinK_F2 },
            { "F3",         WinK_F3 },
            { "F4",         WinK_F4 },
            { "F5",         WinK_F5 },
            { "F6",         WinK_F6 },
            { "F7",         WinK_F7 },
            { "F8",         WinK_F8 },
            { "F9",         WinK_F9 },
            { "F10",        WinK_F10 },
            { "F11",        WinK_F11 },
            { "F12",        WinK_F12 },
            { "PageUp",     WinK_PageUp },
            { "PageDown",   WinK_PageDown },
            { "Home",       WinK_Home },
            { "End",        WinK_End },
            { "Delete",     WinK_Delete },
            { "PrintScr",   WinK_Print },
            { "Esc",        WinK_Escape },
            { "Pause",      WinK_Pause },
            { "ScrollLock", WinK_ScrollLock },
            { "Backspace",  WinK_BackSpace },
            { "Up",         WinK_Up },
            { "Down",       WinK_Down },
            { "Left",       WinK_Left },
            { "Right",      WinK_Right },
            { "Next",       WinK_PageDown },
            { "Prior",      WinK_PageUp },
        };


        for (char c = 'a'; c <= 'z'; c++) {
            l.push_back({ std::string(1, c), static_cast<unsigned long>(c) });
        }
        for (char c = '0'; c <= '9'; c++) {
            l.push_back({ std::string(1, c), static_cast<unsigned long>(c) });
        }
        for (const char c : std::string("!\"#$%&'()*+,-./:;<=>?@[\\]_{}~")) {
            l.push_back({ std::string(1, c), static_cast<unsigned long>(c) });
        }

        return l;
    }();

    return list;
}

const std::vector<WinModList>& win_mod_list() {
    static const std::vector<WinModList> list{
        { "Ctrl+Shift",            WIN_Shift | WIN_Ctrl },
        { "Ctrl+Shift+Super",      WIN_Shift | WIN_Ctrl | WIN_Super },
        { "Ctrl+Super",            WIN_Super | WIN_Ctrl },
        { "Ctrl+Alt",              WIN_Ctrl | WIN_Alt },
        { "Ctrl+Alt+Shift",        WIN_Shift | WIN_Alt | WIN_Ctrl },
        { "Ctrl+Alt+Shift+Super",  WIN_Ctrl | WIN_Alt | WIN_Shift | WIN_Super },
        { "Ctrl+Alt+Super",        WIN_Ctrl | WIN_Alt | WIN_Super },
        { "Alt+Shift",             WIN_Alt | WIN_Shift },
        { "Shift",                 WIN_Shift },
        { "Ctrl",                  WIN_Ctrl },
        { "Alt",                   WIN_Alt },
        { "AltGr",                 WIN_AltGr },
        { "Super",                 WIN_Super },
        { "None",                  WIN_None },
        { "0",                     WIN_None },
    };

    return list;
}

static bool is_down(int vk) {
    return (GetKeyState(vk) & 0x8000) != 0;
}

static unsigned int current_modifiers() {
    unsigned int mod = 0;


    const bool altgr = is_down(VK_RMENU) && is_down(VK_LCONTROL) && !is_down(VK_RCONTROL);

    if (is_down(VK_SHIFT)) mod |= WIN_Shift;
    if (altgr) {
        mod |= WIN_AltGr;
    } else {
        if (is_down(VK_CONTROL)) mod |= WIN_Ctrl;
        if (is_down(VK_MENU)) mod |= WIN_Alt;
    }
    if (is_down(VK_LWIN) || is_down(VK_RWIN)) mod |= WIN_Super;

    return mod;
}

static unsigned long special_keysym(WPARAM vk) {
    switch (vk) {
        case VK_BACK:    return WinK_BackSpace;
        case VK_TAB:     return WinK_Tab;
        case VK_RETURN:  return WinK_Return;
        case VK_PAUSE:   return WinK_Pause;
        case VK_SCROLL:  return WinK_ScrollLock;
        case VK_ESCAPE:  return WinK_Escape;
        case VK_HOME:    return WinK_Home;
        case VK_LEFT:    return WinK_Left;
        case VK_UP:      return WinK_Up;
        case VK_RIGHT:   return WinK_Right;
        case VK_DOWN:    return WinK_Down;
        case VK_PRIOR:   return WinK_PageUp;
        case VK_NEXT:    return WinK_PageDown;
        case VK_END:     return WinK_End;
        case VK_SNAPSHOT:return WinK_Print;
        case VK_INSERT:  return WinK_Insert;
        case VK_DELETE:  return WinK_Delete;
        case VK_F1:      return WinK_F1;
        case VK_F2:      return WinK_F2;
        case VK_F3:      return WinK_F3;
        case VK_F4:      return WinK_F4;
        case VK_F5:      return WinK_F5;
        case VK_F6:      return WinK_F6;
        case VK_F7:      return WinK_F7;
        case VK_F8:      return WinK_F8;
        case VK_F9:      return WinK_F9;
        case VK_F10:     return WinK_F10;
        case VK_F11:     return WinK_F11;
        case VK_F12:     return WinK_F12;
        default:         return 0;
    }
}





static unsigned long keysym_for_key(WPARAM vk, LPARAM lparam) {
    if (const unsigned long special = special_keysym(vk)) {
        return special;
    }

    BYTE state[256];
    if (!GetKeyboardState(state)) {
        return 0;
    }

    state[VK_CONTROL] = state[VK_LCONTROL] = state[VK_RCONTROL] = 0;
    state[VK_MENU] = state[VK_LMENU] = state[VK_RMENU] = 0;

    wchar_t buf[8]{};
    const UINT scan = static_cast<UINT>((lparam >> 16) & 0xff);


    const int n = ToUnicodeEx(static_cast<UINT>(vk), scan, state, buf, 8, 0x4, GetKeyboardLayout(0));

    if (n <= 0) {
        return 0;
    }

    unsigned long cp = buf[0];

    if (cp >= 0xD800 && cp <= 0xDBFF && n >= 2 && buf[1] >= 0xDC00 && buf[1] <= 0xDFFF) {
        cp = 0x10000UL + ((cp - 0xD800UL) << 10) + (static_cast<unsigned long>(buf[1]) - 0xDC00UL);
    } else if (cp <= 0xFFFF) {
        cp = static_cast<unsigned long>(reinterpret_cast<UINT_PTR>(CharLowerW(reinterpret_cast<LPWSTR>(static_cast<UINT_PTR>(cp)))));
    }

    return win_codepoint_to_keysym(cp);
}


bool win_keydown(WPARAM vk, LPARAM lparam) {
    const unsigned long keysym = keysym_for_key(vk, lparam);
    const unsigned int mod = current_modifiers();
    bool handled = false;

    if (!keysym) {
        return false;
    }

    for (auto& it : win_keys) {
        if (!it.func || keysym != it.keysym || mod != it.mod) {
            continue;
        }

        if ((it.mode && ctx.mode) || it.mode == -1) {
            it.func(it.arg);
            return true;
        } else if (!it.mode && !ctx.mode) {
            it.func(it.arg);
            handled = true;
        }
    }

    return handled;
}

void getcapsstate_win() {
    ctx.caps_state = (GetKeyState(VK_CAPITAL) & 1) != 0;

    sp_strncpy(strings.caps_text, ctx.caps_state ? capslockontext.c_str() : capslockofftext.c_str(), sizeof(strings.caps_text));
}

void win_keyup(WPARAM vk, LPARAM lparam) {

    if (vk == VK_SNAPSHOT) {
        win_keydown(vk, lparam);
    }

    getcapsstate_win();
    draw_menu();
}


void win_char(wchar_t ch) {
    std::wstring text;

    if (ch >= 0xD800 && ch <= 0xDBFF) {
        w32.pending_high_surrogate = ch;
        return;
    }

    if (ch >= 0xDC00 && ch <= 0xDFFF) {
        if (!w32.pending_high_surrogate) {
            return;
        }

        text += w32.pending_high_surrogate;
        w32.pending_high_surrogate = 0;
    }

    text += ch;

    if (ch < 0x20 || ch == 0x7f) {
        return;
    }

    if (!type || !ctx.mode) {
        return;
    }

    const std::string utf8 = wide_to_utf8(text);

    if (ctx.allow_input) {
        insert(utf8.c_str(), static_cast<ssize_t>(utf8.size()));
    } else {
        ctx.allow_input = !ctx.allow_input;
    }

    draw_menu();
}

#endif
