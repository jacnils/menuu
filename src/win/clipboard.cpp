

#include <win/win.hpp>

#ifdef MENUU_WINDOWS

#include <menuu.hpp>
#include <draw.hpp>

void paste_win() {
    std::string text;


    for (int attempt = 0; attempt < 5; attempt++) {
        if (OpenClipboard(w32.hwnd)) {
            if (HANDLE data = GetClipboardData(CF_UNICODETEXT)) {
                if (const auto* p = static_cast<const wchar_t*>(GlobalLock(data))) {
                    text = wide_to_utf8(p);
                    GlobalUnlock(data);
                }
            }

            CloseClipboard();
            break;
        }

        Sleep(10);
    }


    const auto nl = text.find_first_of("\r\n");
    if (nl != std::string::npos) {
        text.resize(nl);
    }

    if (!text.empty()) {
        insert(text.c_str(), static_cast<ssize_t>(text.size()));
    }

    draw_menu();
}

#endif
