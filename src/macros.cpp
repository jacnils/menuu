

#include <iostream>
#include <errno.h>
#include <macros.hpp>
#include <cstring>
#include <cstdarg>
#include <cstdlib>
#include <chrono>
#include <filesystem>
#include <thread>
#ifdef MENUU_WINDOWS
#include <io.h>
#else
#include <unistd.h>
#endif

size_t sp_strncpy(char* dst, const char* src, size_t size) {
    int offset;

    offset = 0;

    if (size > 0) {
        while (*(src+offset) != '\0' ) {
            if (offset == size) {
                offset--;
                break;
            }

            *(dst+offset) = *(src+offset);
            offset++;
        }
    }

    *(dst+offset) = '\0';

    while (*(src+offset) != '\0')
        offset++;

    return offset;
}

void die(const char *fmt, ...) {
    va_list ap;

    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);

    if (fmt[0] && fmt[strlen(fmt)-1] == ':') {
        fputc(' ', stderr);
        perror(NULL);
    } else {
        fputc('\n', stderr);
    }

    exit(1);
}

void *ecalloc(size_t nmemb, size_t size) {
    void *p;

    if (!(p = calloc(nmemb, size)))
        die("calloc:");
    return p;
}

int msleep(long sec) {
    if (sec < 0) {
        errno = EINVAL;
        return -1;
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(sec));

    return 0;
}

ssize_t menuu_getline(char** lineptr, size_t* n, FILE* stream) {
    if (!lineptr || !n || !stream) {
        errno = EINVAL;
        return -1;
    }

    if (!*lineptr || *n == 0) {
        *n = 128;
        *lineptr = static_cast<char*>(malloc(*n));
        if (!*lineptr) {
            return -1;
        }
    }

    size_t len = 0;
    int c;

    while ((c = fgetc(stream)) != EOF) {

        if (len + 2 > *n) {
            size_t nsize = *n * 2;
            char* tmp = static_cast<char*>(realloc(*lineptr, nsize));
            if (!tmp) {
                return -1;
            }

            *lineptr = tmp;
            *n = nsize;
        }

        (*lineptr)[len++] = static_cast<char>(c);

        if (c == '\n') {
            break;
        }
    }

    if (len == 0) {

        return -1;
    }

    (*lineptr)[len] = '\0';

    return static_cast<ssize_t>(len);
}

bool menuu_isatty(int fd) {
#ifdef MENUU_WINDOWS
    return _isatty(fd) != 0;
#else
    return isatty(fd) != 0;
#endif
}

std::string menuu_home_dir() {
    if (const char* home = std::getenv("HOME"); home && *home) {
        return home;
    }
#ifdef MENUU_WINDOWS
    if (const char* profile = std::getenv("USERPROFILE"); profile && *profile) {
        return profile;
    }
    const char* drive = std::getenv("HOMEDRIVE");
    const char* path = std::getenv("HOMEPATH");
    if (drive && path) {
        return std::string(drive) + path;
    }
#endif
    return {};
}

std::string menuu_config_dir() {
#ifdef MENUU_WINDOWS
    if (const char* appdata = std::getenv("APPDATA"); appdata && *appdata) {
        return appdata;
    }
    return {};
#else
    if (const char* xdg = std::getenv("XDG_CONFIG_HOME"); xdg && *xdg) {
        return xdg;
    }

    const std::string home = menuu_home_dir();
    if (home.empty()) {
        return {};
    }

    return home + "/.config";
#endif
}

std::string menuu_temp_dir() {
#ifdef MENUU_WINDOWS
    std::error_code ec;
    const auto path = std::filesystem::temp_directory_path(ec);
    if (!ec) {
        return path.string();
    }
    return ".";
#else
    return "/tmp";
#endif
}

std::string menuu_shell_quote(const std::string& arg) {
    std::string ret;

#ifdef MENUU_WINDOWS

    ret = "\"";
    for (const char c : arg) {
        if (c != '"') {
            ret += c;
        }
    }
    ret += '"';
#else
    ret = "'";
    for (const char c : arg) {
        if (c == '\'') {
            ret += "'\\''";
        } else {
            ret += c;
        }
    }
    ret += '\'';
#endif

    return ret;
}

const char* menuu_null_device() {
#ifdef MENUU_WINDOWS
    return "NUL";
#else
    return "/dev/null";
#endif
}
