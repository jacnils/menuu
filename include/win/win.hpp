#pragma once

#ifdef MENUU_WINDOWS

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <mutex>
#include <string>

#include <win/init.hpp>

#define WM_MENUU_RESIZE (WM_APP + 1)

struct win32_state {
    HINSTANCE instance{};
    HWND hwnd{};
    HWND previous{};
    DWORD ui_thread{};
    bool layered{};
    bool closing{};

    int x{};
    int y{};
    int w{};
    int h{};

    unsigned int dpi{96};
    HMONITOR monitor{};

    HDC canvas_dc{};
    HBITMAP canvas_bmp{};
    void* canvas_bits{};

    HDC frame_dc{};
    HBITMAP frame_bmp{};
    void* frame_bits{};
    int frame_w{};
    int frame_h{};

    int wheel_accum{};
    wchar_t pending_high_surrogate{};
    int regrab_attempts{};

    std::recursive_mutex mtx{};
};

inline win32_state w32{};

std::wstring utf8_to_wide(const std::string& str);
std::string wide_to_utf8(const std::wstring& str);
void win_init_dpi_awareness();
void win_select_monitor();

bool win_force_foreground(HWND hwnd);
void win_create_window();
void win_set_canvas_size(int w, int h);
void win_handle_resize_message();

bool win_keydown(WPARAM vk, LPARAM lparam);
void win_keyup(WPARAM vk, LPARAM lparam);
void win_char(wchar_t ch);

#endif
