


#include "platform.hpp"
#include "png.hpp"
#include "util.hpp"
#include <fstream>

#include <algorithm>
#include <system_error>
#include <thread>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <objbase.h>
#include <shellapi.h>
#include <shobjidl.h>
#else
#include <csignal>
#include <fcntl.h>
#include <pwd.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace platform {





static std::vector<std::string> path_exts() {
    std::vector<std::string> exts;
    if (!is_windows) return exts;
    std::string pe = env("PATHEXT");
    if (pe.empty()) pe = ".COM;.EXE;.BAT;.CMD";
    for (auto& e : util::split(pe, ';')) {
        e = util::lower(util::trim(e));
        if (!e.empty()) exts.push_back(e);
    }
    return exts;
}

std::vector<std::string> path_dirs() {
    std::vector<std::string> out;
    const char sep = is_windows ? ';' : ':';
    for (auto& d : util::split(env("PATH"), sep)) {
        if (!d.empty()) out.push_back(d);
    }
    return out;
}

bool is_executable_file(const std::filesystem::path& p) {
    std::error_code ec;
    if (!fs::is_regular_file(p, ec)) return false;
#ifdef _WIN32
    std::string ext = util::lower(util::to_utf8(p.extension()));
    for (auto& e : path_exts()) {
        if (e == ext) return true;
    }
    return false;
#else
    return access(p.c_str(), X_OK) == 0;
#endif
}

std::string executable_display_name(const std::filesystem::directory_entry& e) {
    if (!is_executable_file(e.path())) return "";
    if (is_windows) return util::to_utf8(e.path().stem());
    return util::to_utf8(e.path().filename());
}

std::string find_in_path(const std::string& name) {
    if (name.empty()) return "";
    auto exts = path_exts();
    auto check = [&](const fs::path& base) -> std::string {
        if (is_windows) {
            std::string ext = util::lower(util::to_utf8(base.extension()));
            for (auto& e : exts) {
                if (e == ext && is_executable_file(base)) return util::to_utf8(base);
            }
            for (auto& e : exts) {
                fs::path cand = base;
                cand += util::from_utf8(e);
                if (is_executable_file(cand)) return util::to_utf8(cand);
            }
            return "";
        }
        return is_executable_file(base) ? util::to_utf8(base) : "";
    };

    if (name.find('/') != std::string::npos || (is_windows && name.find('\\') != std::string::npos)) {
        return check(util::from_utf8(name));
    }
    for (auto& d : path_dirs()) {
        std::string r = check(util::from_utf8(d) / util::from_utf8(name));
        if (!r.empty()) return r;
    }
    return "";
}

std::string temp_dir() {
    std::error_code ec;
    auto p = fs::temp_directory_path(ec);
    if (ec) return is_windows ? "." : "/tmp";
    return util::to_utf8(p);
}




#ifdef _WIN32

static std::wstring widen(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
    return w;
}

static std::string narrow(const std::wstring& w) {
    if (w.empty()) return "";
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string s(static_cast<size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), s.data(), n, nullptr, nullptr);
    return s;
}

void init() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
}

std::vector<std::string> get_args(int, char**) {
    int argc = 0;
    LPWSTR* argvw = CommandLineToArgvW(GetCommandLineW(), &argc);
    std::vector<std::string> out;
    if (!argvw) return out;
    for (int i = 1; i < argc; ++i) out.push_back(narrow(argvw[i]));
    LocalFree(argvw);
    return out;
}

std::string env(const std::string& name) {
    std::wstring wn = widen(name);
    DWORD n = GetEnvironmentVariableW(wn.c_str(), nullptr, 0);
    if (n == 0) return "";
    std::wstring v(n, L'\0');
    DWORD got = GetEnvironmentVariableW(wn.c_str(), v.data(), n);
    v.resize(got);
    return narrow(v);
}

std::string home_dir() {
    std::string h = env("USERPROFILE");
    if (h.empty()) h = env("HOME");
    return h;
}

std::string conf_dir() {
    std::string d = env("XDG_CONFIG_HOME");
    if (d.empty()) d = env("APPDATA");
    if (d.empty()) d = home_dir() + "\\AppData\\Roaming";
    return d;
}

std::string cache_dir() {
    std::string d = env("XDG_CACHE_HOME");
    if (d.empty()) d = env("LOCALAPPDATA");
    if (d.empty()) d = home_dir() + "\\AppData\\Local";
    return d;
}


static std::wstring quote_arg(const std::wstring& a) {
    if (!a.empty() && a.find_first_of(L" \t\n\v\"") == std::wstring::npos) return a;
    std::wstring out = L"\"";
    for (size_t i = 0; i < a.size(); ++i) {
        size_t backslashes = 0;
        while (i < a.size() && a[i] == L'\\') ++backslashes, ++i;
        if (i == a.size()) {
            out.append(backslashes * 2, L'\\');
            break;
        } else if (a[i] == L'"') {
            out.append(backslashes * 2 + 1, L'\\');
            out += L'"';
        } else {
            out.append(backslashes, L'\\');
            out += a[i];
        }
    }
    out += L'"';
    return out;
}

static std::wstring build_cmdline(const std::vector<std::string>& argv) {
    std::wstring cl;
    for (size_t i = 0; i < argv.size(); ++i) {
        if (i) cl += L' ';
        cl += quote_arg(widen(argv[i]));
    }
    return cl;
}


static std::vector<std::string> resolve_program(std::vector<std::string> argv) {
    if (!argv.empty()) {
        std::string full = find_in_path(argv[0]);
        if (!full.empty()) argv[0] = full;
    }
    return argv;
}

static bool is_script(const std::string& p) {
    std::string e = util::lower(util::to_utf8(util::from_utf8(p).extension()));
    return e == ".bat" || e == ".cmd";
}


static bool start_process(std::wstring cmdline, DWORD flags, const std::string* input, std::string* output,
                          bool wait, int* exit_code) {
    HANDLE in_r = nullptr, in_w = nullptr, out_r = nullptr, out_w = nullptr;
    SECURITY_ATTRIBUTES sa{sizeof(sa), nullptr, TRUE};

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    bool redirect = input || output;

    if (redirect) {
        if (!CreatePipe(&in_r, &in_w, &sa, 0)) return false;
        if (!CreatePipe(&out_r, &out_w, &sa, 0)) {
            CloseHandle(in_r);
            CloseHandle(in_w);
            return false;
        }
        SetHandleInformation(in_w, HANDLE_FLAG_INHERIT, 0);
        SetHandleInformation(out_r, HANDLE_FLAG_INHERIT, 0);
        si.dwFlags |= STARTF_USESTDHANDLES;
        si.hStdInput = in_r;
        si.hStdOutput = out_w;
        si.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    }

    PROCESS_INFORMATION pi{};
    BOOL ok = CreateProcessW(nullptr, cmdline.data(), nullptr, nullptr, redirect ? TRUE : FALSE, flags | CREATE_UNICODE_ENVIRONMENT,
                             nullptr, nullptr, &si, &pi);
    if (redirect) {
        CloseHandle(in_r);
        CloseHandle(out_w);
    }
    if (!ok) {
        if (redirect) {
            CloseHandle(in_w);
            CloseHandle(out_r);
        }
        return false;
    }

    std::thread writer;
    if (redirect) {
        writer = std::thread([&]() {
            if (input) {
                size_t off = 0;
                while (off < input->size()) {
                    DWORD wrote = 0;
                    DWORD chunk = static_cast<DWORD>(std::min<size_t>(input->size() - off, 1 << 16));
                    if (!WriteFile(in_w, input->data() + off, chunk, &wrote, nullptr) || wrote == 0) break;
                    off += wrote;
                }
            }
            CloseHandle(in_w);
        });
        char buf[4096];
        DWORD got = 0;
        while (ReadFile(out_r, buf, sizeof(buf), &got, nullptr) && got > 0) {
            if (output) output->append(buf, got);
        }
        CloseHandle(out_r);
        writer.join();
    }

    if (wait || redirect) {
        WaitForSingleObject(pi.hProcess, INFINITE);
        DWORD code = 0;
        GetExitCodeProcess(pi.hProcess, &code);
        if (exit_code) *exit_code = static_cast<int>(code);
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return true;
}

bool run_capture(const std::vector<std::string>& argv, const std::string& input, std::string& output) {
    if (argv.empty()) return false;
    auto resolved = resolve_program(argv);

    std::wstring cl = build_cmdline(resolved);
    if (is_script(resolved[0])) cl = L"cmd.exe /d /c \"" + cl + L"\"";
    return start_process(cl, CREATE_NO_WINDOW, &input, &output, true, nullptr);
}

bool shell_capture(const std::string& cmdline, std::string& output) {
    std::wstring cl = L"cmd.exe /d /s /c \"" + widen(cmdline) + L"\"";
    return start_process(cl, CREATE_NO_WINDOW, nullptr, &output, true, nullptr);
}

int run_inherit(const std::vector<std::string>& argv) {
    if (argv.empty()) return -1;
    auto resolved = resolve_program(argv);
    std::wstring cl = build_cmdline(resolved);
    if (is_script(resolved[0])) cl = L"cmd.exe /d /c \"" + cl + L"\"";
    int code = -1;
    if (!start_process(cl, 0, nullptr, nullptr, true, &code)) return -1;
    return code;
}

bool spawn_detached(const std::vector<std::string>& argv) {
    if (argv.empty()) return false;
    auto resolved = resolve_program(argv);
    std::wstring cl = build_cmdline(resolved);
    if (is_script(resolved[0])) cl = L"cmd.exe /d /c \"" + cl + L"\"";
    return start_process(cl, CREATE_NEW_PROCESS_GROUP, nullptr, nullptr, false, nullptr);
}

bool spawn_shell(const std::string& cmdline) {

    std::wstring cl = L"cmd.exe /d /s /c \"start \"\" " + widen(cmdline) + L"\"";
    return start_process(cl, CREATE_NO_WINDOW, nullptr, nullptr, false, nullptr);
}

bool spawn_commandline(const std::string& cmdline) {
    std::wstring cl = L"cmd.exe /d /s /c \"" + widen(cmdline) + L"\"";
    return start_process(cl, CREATE_NO_WINDOW, nullptr, nullptr, false, nullptr);
}

bool open_with_system(const std::string& target) {
    HINSTANCE r = ShellExecuteW(nullptr, L"open", widen(target).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    return reinterpret_cast<INT_PTR>(r) > 32;
}

bool extract_icon_png(const std::string& path, const std::string& out_png, int size) {
    static bool com_ready = false;
    if (!com_ready) {
        HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        if (FAILED(hr) && hr != RPC_E_CHANGED_MODE) return false;
        com_ready = true;
    }

    IShellItemImageFactory* factory = nullptr;
    if (FAILED(SHCreateItemFromParsingName(widen(path).c_str(), nullptr, IID_PPV_ARGS(&factory))) || !factory)
        return false;

    SIZE sz{size, size};
    HBITMAP bmp = nullptr;
    HRESULT hr = factory->GetImage(sz, SIIGBF_ICONONLY | SIIGBF_BIGGERSIZEOK, &bmp);
    factory->Release();
    if (FAILED(hr) || !bmp) return false;

    BITMAP info{};
    if (!GetObjectW(bmp, sizeof(info), &info) || info.bmWidth <= 0 || info.bmHeight <= 0) {
        DeleteObject(bmp);
        return false;
    }
    const int w = info.bmWidth, h = info.bmHeight;

    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;

    std::vector<uint8_t> px(static_cast<size_t>(w) * h * 4);
    HDC dc = GetDC(nullptr);
    int lines = GetDIBits(dc, bmp, 0, static_cast<UINT>(h), px.data(), &bi, DIB_RGB_COLORS);
    ReleaseDC(nullptr, dc);
    DeleteObject(bmp);
    if (lines != h) return false;



    bool any_alpha = false, premultiplied = true, partial = false;
    for (size_t i = 0; i < px.size(); i += 4) {
        uint8_t a = px[i + 3];
        if (a) any_alpha = true;
        if (a > 0 && a < 255) {
            partial = true;
            if (px[i] > a || px[i + 1] > a || px[i + 2] > a) premultiplied = false;
        }
    }
    for (size_t i = 0; i < px.size(); i += 4) {
        uint8_t b = px[i], g = px[i + 1], r = px[i + 2], a = px[i + 3];
        if (!any_alpha) a = 255;
        else if (partial && premultiplied && a > 0 && a < 255) {
            r = static_cast<uint8_t>(std::min(255, r * 255 / a));
            g = static_cast<uint8_t>(std::min(255, g * 255 / a));
            b = static_cast<uint8_t>(std::min(255, b * 255 / a));
        }
        px[i] = r;
        px[i + 1] = g;
        px[i + 2] = b;
        px[i + 3] = a;
    }

    auto data = png::encode_rgba(px.data(), w, h);
    std::ofstream out(util::from_utf8(out_png), std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
    return out.good();
}




#else

extern "C" char** environ;

void init() {
    signal(SIGPIPE, SIG_IGN);
}

std::vector<std::string> get_args(int argc, char** argv) {
    return std::vector<std::string>(argv + 1, argv + argc);
}

std::string env(const std::string& name) {
    const char* v = std::getenv(name.c_str());
    return v ? v : "";
}

std::string home_dir() {
    std::string h = env("HOME");
    if (!h.empty()) return h;
    if (struct passwd* pw = getpwuid(getuid())) return pw->pw_dir;
    return "";
}

std::string conf_dir() {
    std::string d = env("XDG_CONFIG_HOME");
    return d.empty() ? home_dir() + "/.config" : d;
}

std::string cache_dir() {
    std::string d = env("XDG_CACHE_HOME");
    return d.empty() ? home_dir() + "/.cache" : d;
}

static std::vector<char*> to_cargv(const std::vector<std::string>& argv) {
    std::vector<char*> out;
    for (auto& a : argv) out.push_back(const_cast<char*>(a.c_str()));
    out.push_back(nullptr);
    return out;
}

static void redirect_to_null(int fd, int flags) {
    int n = open("/dev/null", flags);
    if (n >= 0) {
        dup2(n, fd);
        if (n > 2) close(n);
    }
}

bool run_capture(const std::vector<std::string>& argv, const std::string& input, std::string& output) {
    if (argv.empty()) return false;
    int in_pipe[2], out_pipe[2], err_pipe[2];
    if (pipe(in_pipe) != 0) return false;
    if (pipe(out_pipe) != 0) {
        close(in_pipe[0]); close(in_pipe[1]);
        return false;
    }
    if (pipe(err_pipe) != 0) {
        close(in_pipe[0]); close(in_pipe[1]); close(out_pipe[0]); close(out_pipe[1]);
        return false;
    }
    fcntl(err_pipe[1], F_SETFD, FD_CLOEXEC);

    pid_t pid = fork();
    if (pid < 0) {
        for (int fd : {in_pipe[0], in_pipe[1], out_pipe[0], out_pipe[1], err_pipe[0], err_pipe[1]}) close(fd);
        return false;
    }
    if (pid == 0) {
        dup2(in_pipe[0], 0);
        dup2(out_pipe[1], 1);
        for (int fd : {in_pipe[0], in_pipe[1], out_pipe[0], out_pipe[1], err_pipe[0]}) close(fd);
        auto cargv = to_cargv(argv);
        execvp(cargv[0], cargv.data());
        char c = 1;
        if (write(err_pipe[1], &c, 1) < 0) {}
        _exit(127);
    }

    close(in_pipe[0]);
    close(out_pipe[1]);
    close(err_pipe[1]);

    std::thread writer([&]() {
        size_t off = 0;
        while (off < input.size()) {
            ssize_t n = write(in_pipe[1], input.data() + off, input.size() - off);
            if (n <= 0) break;
            off += static_cast<size_t>(n);
        }
        close(in_pipe[1]);
    });

    char buf[4096];
    ssize_t n;
    while ((n = read(out_pipe[0], buf, sizeof(buf))) > 0) output.append(buf, static_cast<size_t>(n));
    close(out_pipe[0]);
    writer.join();

    char flag = 0;
    bool exec_failed = read(err_pipe[0], &flag, 1) == 1;
    close(err_pipe[0]);

    int status = 0;
    waitpid(pid, &status, 0);
    return !exec_failed;
}

bool shell_capture(const std::string& cmdline, std::string& output) {
    std::string sh = env("SHELL");
    if (sh.empty()) sh = "/bin/sh";
    return run_capture({sh, "-c", cmdline}, "", output);
}

int run_inherit(const std::vector<std::string>& argv) {
    if (argv.empty()) return -1;
    pid_t pid = fork();
    if (pid < 0) return -1;
    if (pid == 0) {
        auto cargv = to_cargv(argv);
        execvp(cargv[0], cargv.data());
        _exit(127);
    }
    int status = 0;
    waitpid(pid, &status, 0);
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

bool spawn_detached(const std::vector<std::string>& argv) {
    if (argv.empty()) return false;
    pid_t pid = fork();
    if (pid < 0) return false;
    if (pid == 0) {

        pid_t pid2 = fork();
        if (pid2 != 0) _exit(pid2 < 0 ? 1 : 0);
        setsid();
        redirect_to_null(0, O_RDONLY);
        redirect_to_null(1, O_WRONLY);
        redirect_to_null(2, O_WRONLY);
        auto cargv = to_cargv(argv);
        execvp(cargv[0], cargv.data());
        _exit(127);
    }
    int status = 0;
    waitpid(pid, &status, 0);
    return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

bool spawn_shell(const std::string& cmdline) {
    std::string sh = env("SHELL");
    if (sh.empty()) sh = "/bin/sh";
    return spawn_detached({sh, "-c", cmdline});
}

bool spawn_commandline(const std::string& cmdline) {
    return spawn_shell(cmdline);
}

bool open_with_system(const std::string& target) {
#ifdef __APPLE__
    return spawn_detached({"open", target});
#else
    return spawn_detached({"xdg-open", target});
#endif
}

bool extract_icon_png(const std::string&, const std::string&, int) {
    return false;
}

#endif

}
