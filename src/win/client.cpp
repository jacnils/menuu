

#include <win/win.hpp>

#ifdef MENUU_WINDOWS

#include <menuu.hpp>
#include <options.hpp>
#include <macros.hpp>
#include <draw.hpp>
#include <cstring>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <memory>
#include <thread>
#include <match.hpp>

extern LRESULT CALLBACK win_wndproc(HWND, UINT, WPARAM, LPARAM);

static const wchar_t* title_fallback = L"menuu";

struct win_geometry {
    int x{};
    int y{};
    int w{};
};




static win_geometry compute_geometry() {
    int x, y;

    if (menuposition == 2) {
        ctx.win_width = MIN(MAX(max_textw() + ctx.prompt_width, centerwidth), monitor.output_width);
        x = monitor.output_xpos + ((monitor.output_width - ctx.win_width) / 2 + xpos);
        y = monitor.output_ypos + ((monitor.output_height - ctx.win_height) / 2 - ypos);
    } else {
        x = monitor.output_xpos + xpos;
        y = monitor.output_ypos + (menuposition ? (-ypos) : (monitor.output_height - ctx.win_height - ypos));
        ctx.win_width = (menuwidth > 0 ? menuwidth : monitor.output_width);
    }

    win_geometry g;
    g.x = x + ctx.hpadding;
    g.y = y + ctx.vpadding - (menuposition == 1 ? 0 : menuposition == 2 ? borderwidth : borderwidth * 2);
    g.w = ctx.win_width - 2 * ctx.hpadding - borderwidth * 2;

    return g;
}

static void parse_hex(const std::string& col, int& r, int& g, int& b) {
    unsigned int v = 0;

    if (col.size() == 7 && col[0] == '#') {
        v = static_cast<unsigned int>(strtoul(col.c_str() + 1, nullptr, 16));
    }

    r = (v >> 16) & 0xFF;
    g = (v >> 8) & 0xFF;
    b = v & 0xFF;
}




bool win_force_foreground(HWND hwnd) {
    HWND fg = GetForegroundWindow();
    const DWORD me = GetCurrentThreadId();
    const DWORD fg_thread = fg ? GetWindowThreadProcessId(fg, nullptr) : 0;
    const bool attach = fg_thread && fg_thread != me;

    if (attach) {
        AttachThreadInput(me, fg_thread, TRUE);
    }

    BringWindowToTop(hwnd);
    SetForegroundWindow(hwnd);
    SetFocus(hwnd);

    if (attach) {
        AttachThreadInput(me, fg_thread, FALSE);
    }

    return GetForegroundWindow() == hwnd;
}

void grabfocus_win() {
    for (int i = 0; i < 100; i++) {
        if (win_force_foreground(w32.hwnd)) {
            return;
        }

        Sleep(10);
    }

    fprintf(stderr, "menuu: warning: could not take keyboard focus, click the window to focus it\n");
}

void win_create_window() {

    w32.previous = GetForegroundWindow();

    w32.instance = GetModuleHandleW(nullptr);
    w32.ui_thread = GetCurrentThreadId();
    w32.layered = alpha && !managed;

    const std::wstring cls = utf8_to_wide(window_class.empty() ? "menuu" : window_class);

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = win_wndproc;
    wc.hInstance = w32.instance;
    wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    wc.lpszClassName = cls.c_str();

    if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        die("menuu: failed to register window class");
    }

    const int b = std::max(0, borderwidth);
    DWORD style, exstyle;
    RECT rc{0, 0, w32.w + 2 * b, w32.h + 2 * b};

    if (managed) {
        style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU;
        exstyle = WS_EX_APPWINDOW;


        AdjustWindowRectEx(&rc, style, FALSE, exstyle);
    } else {
        style = WS_POPUP;
        exstyle = WS_EX_TOPMOST | WS_EX_TOOLWINDOW | (w32.layered ? WS_EX_LAYERED : 0);
    }

    const std::wstring title = prompt.empty() ? std::wstring(title_fallback) : utf8_to_wide(prompt);

    w32.hwnd = CreateWindowExW(exstyle, cls.c_str(), title.c_str(), style,
            w32.x, w32.y, rc.right - rc.left, rc.bottom - rc.top,
            nullptr, nullptr, w32.instance, nullptr);

    if (!w32.hwnd) {
        die("menuu: failed to create window");
    }
}


void win_set_canvas_size(int w, int h) {
    std::lock_guard<std::recursive_mutex> lock(w32.mtx);

    w = std::max(w, 1);
    h = std::max(h, 1);

    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;

    void* bits = nullptr;
    HBITMAP bmp = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);

    if (!bmp || !bits) {
        die("menuu: failed to create drawing buffer");
    }

    if (!w32.canvas_dc) {
        HDC screen = GetDC(nullptr);
        w32.canvas_dc = CreateCompatibleDC(screen);
        ReleaseDC(nullptr, screen);
    }

    HBITMAP old = w32.canvas_bmp;

    SelectObject(w32.canvas_dc, bmp);
    w32.canvas_bmp = bmp;
    w32.canvas_bits = bits;
    w32.w = w;
    w32.h = h;



    draw.initialize(bits, w, h);

    if (old) {
        DeleteObject(old);
    }
}

static void ensure_frame(int fw, int fh) {
    if (w32.frame_bmp && w32.frame_w == fw && w32.frame_h == fh) {
        return;
    }

    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = fw;
    bi.bmiHeader.biHeight = -fh;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;

    void* bits = nullptr;
    HBITMAP bmp = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);

    if (!bmp || !bits) {
        return;
    }

    if (!w32.frame_dc) {
        HDC screen = GetDC(nullptr);
        w32.frame_dc = CreateCompatibleDC(screen);
        ReleaseDC(nullptr, screen);
    }

    HBITMAP old = w32.frame_bmp;

    SelectObject(w32.frame_dc, bmp);
    w32.frame_bmp = bmp;
    w32.frame_bits = bits;
    w32.frame_w = fw;
    w32.frame_h = fh;

    if (old) {
        DeleteObject(old);
    }
}




static void paint_opaque(HDC hdc) {
    const int b = std::max(0, borderwidth);

    if (b > 0) {
        int r, g, bl;
        parse_hex(col_border, r, g, bl);

        HBRUSH brush = CreateSolidBrush(RGB(r, g, bl));
        const int fw = w32.w + 2 * b;
        const int fh = w32.h + 2 * b;

        RECT top{0, 0, fw, b};
        RECT bottom{0, fh - b, fw, fh};
        RECT left{0, b, b, fh - b};
        RECT right{fw - b, b, fw, fh - b};

        FillRect(hdc, &top, brush);
        FillRect(hdc, &bottom, brush);
        FillRect(hdc, &left, brush);
        FillRect(hdc, &right, brush);

        DeleteObject(brush);
    }

    GdiFlush();
    BitBlt(hdc, b, b, w32.w, w32.h, w32.canvas_dc, 0, 0, SRCCOPY);
}

void present_win() {
    std::lock_guard<std::recursive_mutex> lock(w32.mtx);

    if (!w32.hwnd || !w32.canvas_dc) {
        return;
    }

    if (!w32.layered) {
        HDC hdc = GetDC(w32.hwnd);
        if (hdc) {
            paint_opaque(hdc);
            ReleaseDC(w32.hwnd, hdc);
        }

        return;
    }

    const int b = std::max(0, borderwidth);
    const int fw = w32.w + 2 * b;
    const int fh = w32.h + 2 * b;
    HDC src = w32.canvas_dc;

    if (b > 0) {
        ensure_frame(fw, fh);

        if (w32.frame_bits) {
            int r, g, bl;
            parse_hex(col_border, r, g, bl);


            const unsigned int a = static_cast<unsigned int>(std::clamp(alpha_border, 0, 255));
            const unsigned int px = (a << 24) | ((r * a / 255) << 16) | ((g * a / 255) << 8) | (bl * a / 255);

            auto* dst = static_cast<unsigned int*>(w32.frame_bits);
            std::fill(dst, dst + static_cast<size_t>(fw) * fh, px);

            GdiFlush();

            for (int row = 0; row < w32.h; row++) {
                std::memcpy(
                        dst + static_cast<size_t>(row + b) * fw + b,
                        static_cast<unsigned int*>(w32.canvas_bits) + static_cast<size_t>(row) * w32.w,
                        static_cast<size_t>(w32.w) * 4);
            }

            src = w32.frame_dc;
        }
    }

    POINT dst_pos{w32.x, w32.y};
    SIZE size{fw, fh};
    POINT src_pos{0, 0};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};

    GdiFlush();
    UpdateLayeredWindow(w32.hwnd, nullptr, &dst_pos, &size, src, &src_pos, 0, &blend, ULW_ALPHA);
}

void prepare_window_size_win() {
    ctx.hpadding = menupaddingh;
    ctx.vpadding = (menuposition == 1) ? menupaddingv : -menupaddingv;

    ctx.item_height = std::max(ctx.item_height, static_cast<int>(draw.get_font_manager().get_height() + 2 + lineheight));
    lines = MAX(lines, 0);

    ctx.lrpad = draw.get_font_manager().get_height() + textpadding;
    get_mh();
}

void setupdisplay_win() {
    prepare_window_size_win();


    ctx.prompt_width = !prompt.empty() ? pango_prompt ? TEXTWM(prompt) : TEXTW(prompt) - ctx.lrpad / 4 : 0;

    get_mh();

    const win_geometry g = compute_geometry();

    w32.x = g.x;
    w32.y = g.y;
    w32.w = g.w;
    w32.h = ctx.win_height;

    win_create_window();
    win_set_canvas_size(g.w, ctx.win_height);

    getcapsstate_win();
    match();

    ShowWindow(w32.hwnd, SW_SHOW);
    grabfocus_win();

    if (!listfile.empty()) {
        auto running = std::make_shared<std::atomic<bool>>(true);
        std::thread t([running]() {
            while (running->load()) {
                draw_menu();
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
            }
        });

        t.detach();
    } else {
        draw_menu();
    }
}

static void do_resize() {
    int ic = 0;

    for (item* it = items; it && it->raw_text; it++) {
        ic++;
    }

    lines = MAX(MIN(ic, MAX(lines, 0)), minlines);

    get_mh();

    if (hideprompt && hideinput && hidemode && hidematchcount && hidecaps) {
        ctx.win_height -= ctx.item_height;
    }

    const win_geometry g = compute_geometry();

    {
        std::lock_guard<std::recursive_mutex> lock(w32.mtx);

        w32.x = g.x;
        w32.y = g.y;

        win_set_canvas_size(g.w, ctx.win_height);

        const int b = std::max(0, borderwidth);

        if (!w32.layered) {
            RECT rc{0, 0, w32.w + 2 * b, w32.h + 2 * b};
            if (managed) {
                AdjustWindowRectEx(&rc, static_cast<DWORD>(GetWindowLongPtrW(w32.hwnd, GWL_STYLE)), FALSE,
                        static_cast<DWORD>(GetWindowLongPtrW(w32.hwnd, GWL_EXSTYLE)));
            }

            SetWindowPos(w32.hwnd, nullptr, w32.x, w32.y, rc.right - rc.left, rc.bottom - rc.top,
                    SWP_NOZORDER | SWP_NOACTIVATE);
        }

    }
}


void resizeclient_win() {
    if (!w32.hwnd) {
        return;
    }

    if (GetCurrentThreadId() == w32.ui_thread) {
        do_resize();
    } else {
        SendMessageW(w32.hwnd, WM_MENUU_RESIZE, 0, 0);
    }
}

void win_handle_resize_message() {
    do_resize();
}

void cleanup_win() {
    if (!w32.hwnd) {
        return;
    }

    w32.closing = true;





    if (w32.previous && w32.previous != w32.hwnd && IsWindow(w32.previous) && IsWindowVisible(w32.previous) && !IsIconic(w32.previous)) {
        win_force_foreground(w32.previous);
    }

    ShowWindow(w32.hwnd, SW_HIDE);

    if (GetCurrentThreadId() == w32.ui_thread) {
        DestroyWindow(w32.hwnd);
    }

    w32.hwnd = nullptr;
}

#endif
