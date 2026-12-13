

#include <win/win.hpp>

#ifdef MENUU_WINDOWS

#include <win/mouse.hpp>
#include <menuu.hpp>
#include <options.hpp>
#include <draw.hpp>
#include <algorithm>
#include <cstdlib>

static const UINT_PTR regrab_timer = 1;

static void press(WinButtonType button, int x, int y) {
    const int b = std::max(0, borderwidth);

    buttonpress_win(button, x - b, y - b);
}

LRESULT CALLBACK win_wndproc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
    switch (msg) {
        case WM_ERASEBKGND:
            return 1;

        case WM_PAINT: {

            PAINTSTRUCT ps;
            BeginPaint(hwnd, &ps);
            EndPaint(hwnd, &ps);

            if (!w32.layered) {
                present_win();
            }

            return 0;
        }

        case WM_MENUU_RESIZE:
            win_handle_resize_message();
            return 0;

        case WM_MOUSEACTIVATE:
            return MA_ACTIVATE;

        case WM_LBUTTONDOWN:
            press(WinButtonType::LeftClick, static_cast<short>(LOWORD(lparam)), static_cast<short>(HIWORD(lparam)));
            return 0;
        case WM_MBUTTONDOWN:
            press(WinButtonType::MiddleClick, static_cast<short>(LOWORD(lparam)), static_cast<short>(HIWORD(lparam)));
            return 0;
        case WM_RBUTTONDOWN:
            press(WinButtonType::RightClick, static_cast<short>(LOWORD(lparam)), static_cast<short>(HIWORD(lparam)));
            return 0;

        case WM_MOUSEWHEEL: {

            POINT pt{static_cast<short>(LOWORD(lparam)), static_cast<short>(HIWORD(lparam))};
            ScreenToClient(hwnd, &pt);


            w32.wheel_accum += GET_WHEEL_DELTA_WPARAM(wparam);

            while (w32.wheel_accum >= WHEEL_DELTA) {
                w32.wheel_accum -= WHEEL_DELTA;
                press(WinButtonType::ScrollUp, pt.x, pt.y);
            }
            while (w32.wheel_accum <= -WHEEL_DELTA) {
                w32.wheel_accum += WHEEL_DELTA;
                press(WinButtonType::ScrollDown, pt.x, pt.y);
            }

            return 0;
        }

        case WM_CHAR:
            win_char(static_cast<wchar_t>(wparam));
            return 0;

        case WM_ACTIVATE:
            if (LOWORD(wparam) == WA_INACTIVE) {


                if (grabkeyboard && !managed && !w32.closing && w32.regrab_attempts < 3) {
                    SetTimer(hwnd, regrab_timer, 30, nullptr);
                }
            } else {
                w32.regrab_attempts = 0;
                getcapsstate_win();
            }
            return 0;

        case WM_TIMER:
            if (wparam == regrab_timer) {
                KillTimer(hwnd, regrab_timer);

                if (!w32.closing && GetForegroundWindow() != hwnd) {
                    w32.regrab_attempts++;
                    win_force_foreground(hwnd);
                }
            }
            return 0;

        case WM_CLOSE:

            cleanup();
            exit(1);

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProcW(hwnd, msg, wparam, lparam);
}

void eventloop_win() {
    MSG msg;

    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (msg.hwnd == w32.hwnd) {
            switch (msg.message) {
                case WM_KEYDOWN:
                case WM_SYSKEYDOWN:

                    if (win_keydown(msg.wParam, msg.lParam)) {
                        continue;
                    }
                    break;
                case WM_KEYUP:
                case WM_SYSKEYUP:
                    win_keyup(msg.wParam, msg.lParam);
                    break;
            }
        }

        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    cleanup();
    exit(1);
}

#endif
