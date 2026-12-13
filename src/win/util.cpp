

#include <win/win.hpp>

#ifdef MENUU_WINDOWS

#include <shellapi.h>
#include <vector>
#include <menuu.hpp>
#include <options.hpp>

std::wstring utf8_to_wide(const std::string& str) {
    if (str.empty()) {
        return {};
    }

    const int len = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), static_cast<int>(str.size()), nullptr, 0);
    if (len <= 0) {
        return {};
    }

    std::wstring ret(static_cast<size_t>(len), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), static_cast<int>(str.size()), ret.data(), len);

    return ret;
}

std::string wide_to_utf8(const std::wstring& str) {
    if (str.empty()) {
        return {};
    }

    const int len = WideCharToMultiByte(CP_UTF8, 0, str.c_str(), static_cast<int>(str.size()), nullptr, 0, nullptr, nullptr);
    if (len <= 0) {
        return {};
    }

    std::string ret(static_cast<size_t>(len), '\0');
    WideCharToMultiByte(CP_UTF8, 0, str.c_str(), static_cast<int>(str.size()), ret.data(), len, nullptr, nullptr);

    return ret;
}

void win_get_utf8_args(int& argc, char**& argv) {
    static std::vector<std::string> storage;
    static std::vector<char*> pointers;

    int wargc = 0;
    LPWSTR* wargv = CommandLineToArgvW(GetCommandLineW(), &wargc);

    if (!wargv) {
        return;
    }

    storage.clear();
    pointers.clear();

    for (int i = 0; i < wargc; i++) {
        storage.push_back(wide_to_utf8(wargv[i]));
    }

    LocalFree(wargv);

    for (auto& it : storage) {
        pointers.push_back(it.data());
    }
    pointers.push_back(nullptr);

    argc = static_cast<int>(storage.size());
    argv = pointers.data();
}




void win_init_dpi_awareness() {
    HMODULE user32 = GetModuleHandleW(L"user32.dll");

    if (user32) {
        using set_context_fn = BOOL(WINAPI*)(HANDLE);


        auto set_context = reinterpret_cast<set_context_fn>(reinterpret_cast<void*>(GetProcAddress(user32, "SetProcessDpiAwarenessContext")));

        if (set_context && set_context(reinterpret_cast<HANDLE>(static_cast<INT_PTR>(-4)))) {
            return;
        }
    }


    if (HMODULE shcore = LoadLibraryW(L"shcore.dll")) {
        using set_awareness_fn = HRESULT(WINAPI*)(int);

        auto set_awareness = reinterpret_cast<set_awareness_fn>(reinterpret_cast<void*>(GetProcAddress(shcore, "SetProcessDpiAwareness")));
        const bool ok = set_awareness && SUCCEEDED(set_awareness(2));

        FreeLibrary(shcore);

        if (ok) {
            return;
        }
    }

    if (user32) {
        using set_aware_fn = BOOL(WINAPI*)();

        if (auto set_aware = reinterpret_cast<set_aware_fn>(reinterpret_cast<void*>(GetProcAddress(user32, "SetProcessDPIAware")))) {
            set_aware();
        }
    }
}

static unsigned int monitor_dpi(HMONITOR hmon) {
    unsigned int dpi = 96;

    if (HMODULE shcore = LoadLibraryW(L"shcore.dll")) {
        using get_dpi_fn = HRESULT(WINAPI*)(HMONITOR, int, UINT*, UINT*);

        if (auto get_dpi = reinterpret_cast<get_dpi_fn>(reinterpret_cast<void*>(GetProcAddress(shcore, "GetDpiForMonitor")))) {
            UINT x = 0, y = 0;


            if (SUCCEEDED(get_dpi(hmon, 0, &x, &y)) && x > 0) {
                dpi = x;
            }
        }

        FreeLibrary(shcore);
    }

    return dpi;
}

static BOOL CALLBACK enum_monitors_proc(HMONITOR hmon, HDC, LPRECT, LPARAM param) {
    reinterpret_cast<std::vector<HMONITOR>*>(param)->push_back(hmon);
    return TRUE;
}





void win_select_monitor() {
    HMONITOR hmon = nullptr;

    if (mon >= 0) {
        std::vector<HMONITOR> monitors;
        EnumDisplayMonitors(nullptr, nullptr, enum_monitors_proc, reinterpret_cast<LPARAM>(&monitors));

        if (static_cast<size_t>(mon) < monitors.size()) {
            hmon = monitors[static_cast<size_t>(mon)];
        }
    }

    if (!hmon) {
        if (HWND fg = GetForegroundWindow()) {
            hmon = MonitorFromWindow(fg, MONITOR_DEFAULTTONEAREST);
        } else {
            POINT pt{};
            GetCursorPos(&pt);
            hmon = MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST);
        }
    }

    MONITORINFO mi{};
    mi.cbSize = sizeof(mi);

    if (!hmon || !GetMonitorInfoW(hmon, &mi)) {

        POINT origin{0, 0};
        hmon = MonitorFromPoint(origin, MONITOR_DEFAULTTOPRIMARY);

        if (!hmon || !GetMonitorInfoW(hmon, &mi)) {
            die("menuu: could not determine monitor size");
        }
    }

    w32.monitor = hmon;
    w32.dpi = monitor_dpi(hmon);

    monitor.output_xpos = mi.rcMonitor.left;
    monitor.output_ypos = mi.rcMonitor.top;
    monitor.output_width = mi.rcMonitor.right - mi.rcMonitor.left;
    monitor.output_height = mi.rcMonitor.bottom - mi.rcMonitor.top;
}

#endif
