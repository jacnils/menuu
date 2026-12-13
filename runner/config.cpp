


#include "config.hpp"
#include "platform.hpp"
#include "util.hpp"

#include <fstream>
#include <sstream>

namespace {

const char* const kKnownKeys[] = {
    "TERMINAL", "BROWSER", "TORRENT", "PDF_READER", "EDITOR", "PLAYER", "GENERIC", "WEB_GREP",
    "MAGNET_GREP", "HISTORY", "RUNLAUNCHER", "STDOUT", "SORT_BY_NUMBER", "SORT_IN_REVERSE", "SORT_ARGS",
    "UNIQ_ARGS", "HIDDEN_KEYWORDS", "KEYWORDS", "DISPLAY_BOOKMARKS", "DISPLAY_DUPLICATES",
    "DISPLAY_DESCRIPTION", "DISPLAY_COMMENT", "USE_FULL_PATH", "HELP_COLOR", "DESCRIPTION_COLOR",
    "DESCRIPTION_SEPARATOR", "COMMENT_COLOR", "COMMENT_SEPARATOR", "DMENU_COMPAT", "MULTISELECT",
    "BOOKMARK_FILE", "BOOKMARK_PROMPT", "PRINT_LOGS_STDERR", "RESPECT_NODISPLAY", "RESPECT_ONLYSHOWIN",
    "PREFERRED_LANGUAGE", "DESKTOP_DIR", "ICON_DIR", "IMAGE", "LOGFILE", "DEFAULT_FEATURE",
    "DEFAULT_DIRECTORY", "SHOW_HIDDEN", "MAN_CMD", "RUNLAUNCHER_RUN_ARGS", "RUNLAUNCHER_BM_ARGS",
    "RUNLAUNCHER_DESKTOP_ARGS", "RUNLAUNCHER_FM_ARGS", "RUNLAUNCHER_HELP_ARGS", "RUNLAUNCHER_RUN_PRETEXT",
    "RUNLAUNCHER_BM_PRETEXT", "RUNLAUNCHER_DESKTOP_PRETEXT", "RUNLAUNCHER_FM_PRETEXT",
    "RUNLAUNCHER_HELP_PRETEXT", "HIDDEN_ENTRY_KEYWORDS", "ENTRY_KEYWORDS",
};

std::string join(const std::string& a, const std::string& b) {
    if (a.empty()) return b;
    char last = a.back();
    return (last == '/' || last == '\\') ? a + b : a + (platform::is_windows ? "\\" : "/") + b;
}

}

std::string Config::get(const std::string& key) const {
    auto it = values_.find(key);
    return it == values_.end() ? "" : it->second;
}

bool Config::flag(const std::string& key) const { return util::truthy(get(key)); }

std::vector<std::string> Config::list(const std::string& key) const { return util::split_ws(get(key)); }

std::string Config::lookup(const std::string& name) const {
    auto it = values_.find(name);
    if (it != values_.end() && !it->second.empty()) return it->second;
    std::string e = platform::env(name);
    if (e.empty() && name == "HOME") return platform::home_dir();
    return e;
}


std::string Config::expand(const std::string& s, int depth) const {
    if (depth > 8) return s;
    std::string out;
    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        if (c == '\\' && i + 1 < s.size() && s[i + 1] == '$') {
            out += '$';
            ++i;
        } else if (c == '$' && i + 1 < s.size() && s[i + 1] == '{') {
            int level = 1;
            size_t j = i + 2;
            while (j < s.size() && level > 0) {
                if (s[j] == '{') ++level;
                else if (s[j] == '}') --level;
                if (level > 0) ++j;
            }
            if (j >= s.size()) { out += s.substr(i); break; }
            std::string inner = s.substr(i + 2, j - (i + 2));
            size_t sep = inner.find(":-");
            std::string name = sep == std::string::npos ? inner : inner.substr(0, sep);
            std::string val = lookup(name);
            if (val.empty() && sep != std::string::npos) val = expand(inner.substr(sep + 2), depth + 1);
            out += val;
            i = j;
        } else if (c == '$' && i + 1 < s.size() && (std::isalpha(static_cast<unsigned char>(s[i + 1])) || s[i + 1] == '_')) {
            size_t j = i + 1;
            while (j < s.size() && (std::isalnum(static_cast<unsigned char>(s[j])) || s[j] == '_')) ++j;
            out += lookup(s.substr(i + 1, j - i - 1));
            i = j - 1;
        } else {
            out += c;
        }
    }
    return out;
}

void Config::parse_file(const std::string& path) {
    std::ifstream in(util::from_utf8(path));
    if (!in) return;

    std::string line;
    int depth = 0;
    while (std::getline(in, line)) {
        while (!line.empty() && line.back() == '\r') line.pop_back();
        std::string t = util::trim(line);
        if (t.empty() || t[0] == '#') continue;

        if (depth > 0 || t.find("() {") != std::string::npos || t.find("(){") != std::string::npos) {
            for (char ch : t) {
                if (ch == '{') ++depth;
                else if (ch == '}') --depth;
            }
            if (depth < 0) depth = 0;
            continue;
        }

        if (util::starts_with(t, "export ")) t = util::trim(t.substr(7));
        size_t eq = t.find('=');
        if (eq == std::string::npos || eq == 0) continue;
        std::string key = t.substr(0, eq);
        bool ok = true;
        for (char ch : key) {
            if (!std::isalnum(static_cast<unsigned char>(ch)) && ch != '_') ok = false;
        }
        if (!ok) continue;

        std::string rest = t.substr(eq + 1);
        std::string value;
        bool literal = false;
        if (!rest.empty() && (rest[0] == '"' || rest[0] == '\'')) {
            char q = rest[0];
            literal = q == '\'';
            size_t i = 1;
            for (; i < rest.size(); ++i) {
                if (q == '"' && rest[i] == '\\' && i + 1 < rest.size() &&
                    (rest[i + 1] == '"' || rest[i + 1] == '\\' || rest[i + 1] == '$')) {
                    if (rest[i + 1] == '$') value += '\\';
                    value += rest[i + 1];
                    ++i;
                } else if (rest[i] == q) {
                    break;
                } else {
                    value += rest[i];
                }
            }
        } else {
            size_t i = 0;
            for (; i < rest.size(); ++i) {
                if (std::isspace(static_cast<unsigned char>(rest[i]))) break;
                value += rest[i];
            }
        }

        if (value.find("$(") != std::string::npos) continue;
        set(key, literal ? value : expand(value));
    }
}

void Config::load() {
    const bool win = platform::is_windows;

    config_dir = join(join(platform::env("CONFDIR").empty() ? platform::conf_dir() : platform::env("CONFDIR"), "menuu"), "run");
    cache_dir = join(platform::cache_dir(), "menuu");


    values_ = {
        {"TERMINAL", win ? "cmd.exe /d /c start \"\" cmd.exe /k" : "st -e"},
        {"BROWSER", win ? "" : "xdg-open"},
        {"TORRENT", win ? "" : "qbittorrent"},
        {"PDF_READER", win ? "" : "zathura"},
        {"EDITOR", win ? "notepad" : "nvim"},
        {"PLAYER", win ? "" : "mpv"},
        {"WEB_GREP", "http:|https:|www[.]"},
        {"MAGNET_GREP", "^magnet:"},
        {"HISTORY", join(cache_dir, "menuu_run.hist")},
        {"RUNLAUNCHER", "menuu"},
        {"STDOUT", "false"},
        {"SORT_BY_NUMBER", "false"},
        {"SORT_IN_REVERSE", "false"},
        {"SORT_ARGS", ""},
        {"UNIQ_ARGS", ""},
        {"HIDDEN_KEYWORDS", "menuu"},
        {"KEYWORDS", ""},
        {"DISPLAY_BOOKMARKS", "true"},
        {"DISPLAY_DUPLICATES", "false"},
        {"DISPLAY_DESCRIPTION", "false"},
        {"DISPLAY_COMMENT", "true"},
        {"USE_FULL_PATH", "true"},
        {"HELP_COLOR", "#FFFF00"},
        {"DESCRIPTION_COLOR", "#999888"},
        {"DESCRIPTION_SEPARATOR", " - "},
        {"COMMENT_COLOR", "#999888"},
        {"COMMENT_SEPARATOR", " - "},
        {"DMENU_COMPAT", "false"},
        {"MULTISELECT", "true"},
        {"BOOKMARK_FILE", join(cache_dir, "menuu_run.bookmarks")},
        {"BOOKMARK_PROMPT", "Bookmarks"},
        {"PRINT_LOGS_STDERR", "true"},
        {"RESPECT_NODISPLAY", "true"},
        {"RESPECT_ONLYSHOWIN", "true"},
        {"PREFERRED_LANGUAGE", "generic"},
        {"DESKTOP_DIR", ""},
        {"ICON_DIR", ""},
        {"IMAGE", "true"},
        {"LOGFILE", join(platform::temp_dir(), "menuu_run.log")},
        {"DEFAULT_FEATURE", "run"},
        {"DEFAULT_DIRECTORY", ""},
        {"SHOW_HIDDEN", "false"},
        {"MAN_CMD", win ? "%s /?" : "man %s | col -b"},
        {"RUNLAUNCHER_RUN_ARGS", ""},
        {"RUNLAUNCHER_BM_ARGS", ""},
        {"RUNLAUNCHER_DESKTOP_ARGS", ""},
        {"RUNLAUNCHER_FM_ARGS", ""},
        {"RUNLAUNCHER_HELP_ARGS", ""},
        {"RUNLAUNCHER_RUN_PRETEXT", "Type in keywords to search for a program.."},
        {"RUNLAUNCHER_BM_PRETEXT", "Type in keywords to search for a bookmark.."},
        {"RUNLAUNCHER_DESKTOP_PRETEXT", "Type in keywords to search for a program.."},
        {"RUNLAUNCHER_FM_PRETEXT", "Type in keywords to search for a file or directory.."},
        {"RUNLAUNCHER_HELP_PRETEXT", ""},
    };


    for (const char* k : kKnownKeys) {
        std::string e = platform::env(k);
        if (!e.empty()) values_[k] = e;
    }


    std::string cfg = join(config_dir, "config");
    std::error_code ec;
    if (!fs::exists(util::from_utf8(cfg), ec)) {
        fs::create_directories(util::from_utf8(config_dir), ec);
        write_default(cfg);
    }
    parse_file(cfg);
}

void Config::write_default(const std::string& path) const {
    std::ofstream out(util::from_utf8(path));
    if (!out) return;
    out << "# menuu_run configuration\n"
           "#\n"
           "# This configures the run launcher menuu comes with, not menuu itself.\n"
           "# Lines are KEY=VALUE or KEY=\"VALUE\". '$NAME' and '${NAME:-default}' are expanded.\n"
           "# Precedence: built in defaults < environment < this file < command line.\n"
           "# Uncomment a line to change it.\n"
           "#\n"
           "# Shell hook functions (run_pre_func etc.) from the old shell version are not supported\n"
           "# and are ignored if present.\n\n"
           "# Programs. TERMINAL must accept the command to run as its remaining arguments.\n"
           "# On Windows an empty BROWSER/TORRENT/PDF_READER/PLAYER means 'use the system default'.\n";
    for (const char* k : {"TERMINAL", "BROWSER", "TORRENT", "PDF_READER", "EDITOR", "PLAYER"}) {
        out << "#" << k << "=\"" << get(k) << "\"\n";
    }
    out << "#GENERIC=\"\"           # opens unknown files, default: \"$TERMINAL $EDITOR\" (system default on Windows)\n"
           "\n# Matching, grep -E style regular expressions\n";
    for (const char* k : {"WEB_GREP", "MAGNET_GREP", "HIDDEN_KEYWORDS", "KEYWORDS"}) {
        out << "#" << k << "=\"" << get(k) << "\"\n";
    }
    out << "\n# Launcher\n";
    for (const char* k : {"RUNLAUNCHER", "DMENU_COMPAT", "RUNLAUNCHER_RUN_ARGS", "RUNLAUNCHER_BM_ARGS",
                          "RUNLAUNCHER_DESKTOP_ARGS", "RUNLAUNCHER_FM_ARGS", "RUNLAUNCHER_HELP_ARGS"}) {
        out << "#" << k << "=\"" << get(k) << "\"\n";
    }
    out << "\n# Behaviour\n";
    for (const char* k : {"HISTORY", "BOOKMARK_FILE", "DISPLAY_BOOKMARKS", "DISPLAY_DUPLICATES", "MULTISELECT",
                          "USE_FULL_PATH", "SHOW_HIDDEN", "SORT_BY_NUMBER", "SORT_IN_REVERSE", "DEFAULT_FEATURE",
                          "MAN_CMD", "LOGFILE"}) {
        out << "#" << k << "=\"" << get(k) << "\"\n";
    }
    out << "\n# Desktop entries (.desktop on Linux, Start Menu shortcuts on Windows)\n";
    for (const char* k : {"DESKTOP_DIR", "ICON_DIR", "IMAGE", "DISPLAY_DESCRIPTION", "DISPLAY_COMMENT",
                          "DESCRIPTION_COLOR", "DESCRIPTION_SEPARATOR", "COMMENT_COLOR", "COMMENT_SEPARATOR",
                          "RESPECT_NODISPLAY", "RESPECT_ONLYSHOWIN", "PREFERRED_LANGUAGE"}) {
        out << "#" << k << "=\"" << get(k) << "\"\n";
    }
}
