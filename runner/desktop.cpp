



#include "app.hpp"
#include "listing.hpp"
#include "platform.hpp"
#include "util.hpp"

#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <set>

namespace {

struct Entry {
    std::string title, desc, comment, icon, exec, file;
    bool term = false;
    bool display = true;
    bool only = false;
};

const char* const kCacheMagic = "menuu_run-desktop-v1";

std::string join_path(const std::string& a, const std::string& b) {
    return a + (platform::is_windows ? "\\" : "/") + b;
}

std::vector<std::string> split_dirs(const std::string& s) {
    std::vector<std::string> out;
    if (platform::is_windows) {
        for (auto& d : util::split(s, ';')) {
            std::string t = util::trim(d);
            if (!t.empty()) out.push_back(t);
        }
        return out;
    }
    return util::split_ws(s);
}

std::vector<std::string> desktop_dirs(const App& app) {
    std::string cfg = app.cfg.get("DESKTOP_DIR");
    if (!cfg.empty()) return split_dirs(cfg);
    std::string home = platform::home_dir();
    if (platform::is_windows) {
        std::vector<std::string> d;
        for (const char* v : {"ProgramData", "APPDATA"}) {
            std::string base = platform::env(v);
            if (!base.empty()) d.push_back(base + "\\Microsoft\\Windows\\Start Menu\\Programs");
        }
        return d;
    }
    return {"/usr/share/applications",
            "/usr/local/share/applications",
            home + "/.local/share/applications",
            "/var/lib/flatpak/exports/share/applications",
            home + "/.local/share/flatpak/exports/share/applications"};
}

std::vector<std::string> icon_dirs(const App& app) {
    std::string cfg = app.cfg.get("ICON_DIR");
    if (!cfg.empty()) return split_dirs(cfg);
    if (platform::is_windows) return {};
    std::string home = platform::home_dir();
    return {"/usr/share/icons", "/usr/local/share/icons", home + "/.local/share/icons", "/usr/share/pixmaps",
            "/usr/local/share/pixmaps", "/var/lib/flatpak/exports/share/icons"};
}


template <class F>
void walk(const fs::path& root, int max_depth, F f) {
    std::error_code ec;
    fs::recursive_directory_iterator it(
        root, fs::directory_options::follow_directory_symlink | fs::directory_options::skip_permission_denied, ec);
    fs::recursive_directory_iterator end;
    for (; !ec && it != end; it.increment(ec)) {
        if (it.depth() >= max_depth) it.disable_recursion_pending();
        std::error_code e2;
        if (it->is_regular_file(e2)) f(it->path());
    }
}

bool is_entry_file(const fs::path& p) {
    std::string ext = util::lower(util::to_utf8(p.extension()));
    return platform::is_windows ? (ext == ".lnk" || ext == ".url") : ext == ".desktop";
}

std::vector<fs::path> find_entry_files(const App& app) {
    std::vector<fs::path> files;
    for (auto& d : desktop_dirs(app)) {
        walk(util::from_utf8(d), 8, [&](const fs::path& p) {
            if (is_entry_file(p)) files.push_back(p);
        });
    }
    std::sort(files.begin(), files.end());
    return files;
}

std::string fingerprint(const App& app, const std::vector<fs::path>& files) {
    unsigned long long sum = 0;
    for (auto& f : files) {
        std::error_code ec;
        auto t = fs::last_write_time(f, ec);
        if (!ec) sum += static_cast<unsigned long long>(t.time_since_epoch().count());
    }
    return std::to_string(files.size()) + ":" + std::to_string(sum) + ":" + (app.cfg.flag("IMAGE") ? "i" : "n") + ":" +
           app.cfg.get("PREFERRED_LANGUAGE");
}

std::string field(std::string s) {
    for (auto& c : s) {
        if (c == '\t' || c == '\n' || c == '\r') c = ' ';
    }
    return s;
}

std::string cache_path(const App& app) { return join_path(app.cfg.cache_dir, "desktop.cache"); }

bool read_cache(const App& app, const std::string& fp, std::vector<Entry>& out) {
    std::ifstream in(util::from_utf8(cache_path(app)));
    std::string head;
    if (!in || !std::getline(in, head)) return false;
    if (head != std::string(kCacheMagic) + "\t" + fp) return false;
    std::string line;
    while (std::getline(in, line)) {
        auto f = util::split(line, '\t');
        if (f.size() != 9) return false;
        Entry e{f[0], f[1], f[2], f[3], f[4], f[5], f[6] == "1", f[7] == "1", f[8] == "1"};
        out.push_back(std::move(e));
    }
    return true;
}

void write_cache(const App& app, const std::string& fp, const std::vector<Entry>& entries) {
    std::error_code ec;
    fs::create_directories(util::from_utf8(app.cfg.cache_dir), ec);
    std::ofstream out(util::from_utf8(cache_path(app)), std::ios::trunc);
    if (!out) return;
    out << kCacheMagic << '\t' << fp << '\n';
    for (auto& e : entries) {
        out << field(e.title) << '\t' << field(e.desc) << '\t' << field(e.comment) << '\t' << field(e.icon) << '\t'
            << field(e.exec) << '\t' << field(e.file) << '\t' << (e.term ? 1 : 0) << '\t' << (e.display ? 1 : 0)
            << '\t' << (e.only ? 1 : 0) << '\n';
    }
}

std::string strip_field_codes(const std::string& exec) {
    std::string out;
    for (size_t i = 0; i < exec.size(); ++i) {
        if (exec[i] == '%' && i + 1 < exec.size()) {
            if (exec[i + 1] == '%') out += '%';
            ++i;
        } else {
            out += exec[i];
        }
    }
    return util::trim(out);
}

Entry parse_desktop_file(const App& app, const fs::path& path) {
    Entry e;
    e.file = util::to_utf8(path);
    const std::string lang = app.cfg.get("PREFERRED_LANGUAGE");
    const bool localized = !lang.empty() && lang != "generic";
    std::string l_name, l_desc, l_comment;

    std::ifstream in(path);
    std::string line;
    bool in_entry = false;
    while (std::getline(in, line)) {
        while (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        if (line[0] == '[') {
            if (in_entry) break;
            in_entry = line == "[Desktop Entry]";
            continue;
        }
        if (!in_entry) continue;
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = util::trim(line.substr(0, eq)), val = line.substr(eq + 1);

        if (key == "Name" && e.title.empty()) e.title = val;
        else if (key == "GenericName" && e.desc.empty()) e.desc = val;
        else if (key == "Comment" && e.comment.empty()) e.comment = val;
        else if (key == "Icon" && e.icon.empty()) e.icon = val;
        else if (key == "Exec" && e.exec.empty()) e.exec = strip_field_codes(val);
        else if (key == "Terminal") e.term = val == "true";
        else if ((key == "NoDisplay" || key == "Hidden") && val == "true") e.display = false;
        else if (key == "OnlyShowIn") e.only = true;
        else if (localized && key == "Name[" + lang + "]") l_name = val;
        else if (localized && key == "GenericName[" + lang + "]") l_desc = val;
        else if (localized && key == "Comment[" + lang + "]") l_comment = val;
    }
    if (!l_name.empty()) e.title = l_name;
    if (!l_desc.empty()) e.desc = l_desc;
    if (!l_comment.empty()) e.comment = l_comment;
    return e;
}

int ext_rank(const std::string& ext) {
    if (ext == ".png") return 0;
    if (ext == ".svg") return 1;
    if (ext == ".xpm") return 2;
    return 3;
}

int icon_size_hint(const std::string& path) {

    for (size_t i = 0; i + 2 < path.size(); ++i) {
        if (path[i] == '/' && std::isdigit(static_cast<unsigned char>(path[i + 1]))) {
            size_t j = i + 1;
            while (j < path.size() && std::isdigit(static_cast<unsigned char>(path[j]))) ++j;
            if (j < path.size() && path[j] == 'x') return std::atoi(path.c_str() + i + 1);
        }
    }
    return 0;
}

void resolve_icons(const App& app, std::vector<Entry>& entries) {
    std::set<std::string> wanted;
    for (auto& e : entries) {
        if (e.icon.empty()) continue;
        std::error_code ec;
        if (fs::path(util::from_utf8(e.icon)).is_absolute()) {
            if (!fs::is_regular_file(util::from_utf8(e.icon), ec)) e.icon.clear();
        } else {
            wanted.insert(e.icon);
        }
    }
    if (wanted.empty()) return;

    std::map<std::string, std::pair<long, std::string>> best;
    for (auto& d : icon_dirs(app)) {
        walk(util::from_utf8(d), 10, [&](const fs::path& p) {
            std::string stem = util::to_utf8(p.stem());
            if (!wanted.count(stem)) return;
            std::string full = util::to_utf8(p);
            long score = ext_rank(util::lower(util::to_utf8(p.extension()))) * 100000L - icon_size_hint(full);
            auto it = best.find(stem);
            if (it == best.end() || score < it->second.first) best[stem] = {score, full};
        });
    }
    for (auto& e : entries) {
        if (e.icon.empty() || fs::path(util::from_utf8(e.icon)).is_absolute()) continue;
        auto it = best.find(e.icon);
        e.icon = it == best.end() ? "" : it->second.second;
    }
}

std::string icon_dir(const App& app) { return join_path(app.cfg.cache_dir, "icons"); }


std::string hash_name(const std::string& s) {
    unsigned long long h = 1469598103934665603ULL;
    for (unsigned char c : s) {
        h ^= c;
        h *= 1099511628211ULL;
    }
    char buf[17];
    std::snprintf(buf, sizeof(buf), "%016llx", h);
    return buf;
}


void extract_windows_icons(const App& app, std::vector<Entry>& entries) {
    std::error_code ec;
    fs::create_directories(util::from_utf8(icon_dir(app)), ec);
    for (auto& e : entries) {
        std::string png = join_path(icon_dir(app), hash_name(e.file) + ".png");
        if (fs::is_regular_file(util::from_utf8(png), ec) || platform::extract_icon_png(e.file, png, 96)) e.icon = png;
        else app.log("No icon for " + e.file);
    }
}

std::vector<Entry> scan(const App& app, const std::vector<fs::path>& files) {
    std::vector<Entry> entries;
    for (auto& f : files) {
        if (platform::is_windows) {
            Entry e;
            e.title = util::to_utf8(f.stem());
            e.exec = util::to_utf8(f);
            e.file = e.exec;
            entries.push_back(std::move(e));
        } else {
            entries.push_back(parse_desktop_file(app, f));
        }
    }
    if (app.cfg.flag("IMAGE")) {
        if (platform::is_windows) extract_windows_icons(app, entries);
        else resolve_icons(app, entries);
    }
    return entries;
}

std::vector<Entry> load_entries(const App& app) {
    auto files = find_entry_files(app);
    std::string fp = fingerprint(app, files);
    std::vector<Entry> entries;
    if (read_cache(app, fp, entries)) {
        app.log("Using desktop cache with " + std::to_string(entries.size()) + " entries");
        return entries;
    }
    entries.clear();
    if (app.cfg.flag("PRINT_LOGS_STDERR")) std::cerr << "menuu_run: Updating desktop entries.\n";
    app.log("Writing desktop cache to " + cache_path(app));
    entries = scan(app, files);
    write_cache(app, fp, entries);
    return entries;
}

void print_help(const App& app) {
    std::vector<std::string> extra;
    std::string col;
    if (!app.dmenu) {
        col = "\033[0;31m";
        extra = {"--lines", "20", "--columns", "1", "--normal", "--sgr1", app.cfg.get("HELP_COLOR"), "--hide-cursor",
                 "--hide-caps", "--no-allow-typing", "--no-color-items", "--hide-prompt", "--hide-powerline",
                 "--hide-input", "--hide-right-arrow", "--hide-left-arrow", "--hide-mode", "--hide-match-count", "--display-icons", "--no-display-image"};
    }
    std::string text =
        "Start typing in keywords to list out entries. Press Enter to select an entry. The selected entry will be run through a shell.\n"
        "To set menuu options, set RUNLAUNCHER_DESKTOP_ARGS in the config. See 'menuu --help' for a list of valid arguments.\n"
        "To configure menuu itself, copy the default menuu.conf to " + app.cfg.config_dir + "/../menuu.conf.\n"
        "\n"
        "By default, menuu_run caches entries for speed reasons (" + cache_path(app) + ").\n"
        "The cache is refreshed automatically when entries are added, removed or modified. Use 'menuu_run -d -cc' to force it.\n"
        "\n"
        "- Type in '?' to show this help screen at any time.\n"
        "\n" + col + "Note: This may also be displayed if you deleted your menuu configuration directory.\n";
    app.choose(Kind::Help, text, extra);
}

void launch(const App& app, const Entry& e) {
    app.log("Executing: '" + e.exec + "' (terminal: " + (e.term ? "yes" : "no") + ")");
    if (e.exec.empty()) {
        app.log("No executable found. Try clearing the cache.");
        return;
    }
    if (platform::is_windows) {
        platform::open_with_system(e.exec);
    } else if (e.term) {
        platform::spawn_commandline(app.cfg.get("TERMINAL") + " " + e.exec);
    } else {
        platform::spawn_shell(e.exec);
    }
}

struct Line {
    std::string text;
    std::string plain;
    size_t index;
};

}

int desktop_mode(App& app) {
    const Config& cfg = app.cfg;
    app.log("Function: Desktop");

    if (app.clear_cache) {
        std::error_code ec;
        fs::remove(util::from_utf8(cache_path(app)), ec);
        fs::remove_all(util::from_utf8(icon_dir(app)), ec);
    }

    std::string hidden_pat = cfg.has("HIDDEN_ENTRY_KEYWORDS") ? cfg.get("HIDDEN_ENTRY_KEYWORDS") : cfg.get("HIDDEN_KEYWORDS");
    std::string keyword_pat = cfg.has("ENTRY_KEYWORDS") ? cfg.get("ENTRY_KEYWORDS") : cfg.get("KEYWORDS");
    listing::Filter hidden(hidden_pat, "HIDDEN_ENTRY_KEYWORDS");
    listing::Filter keywords(keyword_pat, "ENTRY_KEYWORDS");

    const bool respect_only = cfg.flag("RESPECT_ONLYSHOWIN");
    const bool respect_nodisplay = cfg.flag("RESPECT_NODISPLAY");
    const bool show_desc = cfg.flag("DISPLAY_DESCRIPTION");
    const bool show_comment = cfg.flag("DISPLAY_COMMENT");
    const bool images = cfg.flag("IMAGE") && !app.dmenu;

    for (;;) {
        auto entries = load_entries(app);

        std::vector<Line> lines;
        for (size_t i = 0; i < entries.size(); ++i) {
            const Entry& e = entries[i];
            if (respect_only && e.only) continue;
            if (respect_nodisplay && !e.display) continue;
            if (e.title.empty() || e.exec.empty()) continue;

            std::string plain = e.title;
            std::string colored = e.title;
            if (!e.desc.empty() && show_desc) {
                plain += cfg.get("DESCRIPTION_SEPARATOR") + e.desc;
                colored += cfg.get("DESCRIPTION_SEPARATOR") + (app.dmenu ? "" : "\033[0;31m") + e.desc;
            }
            if (!e.comment.empty() && show_comment) {
                plain += cfg.get("COMMENT_SEPARATOR") + e.comment;
                colored += cfg.get("COMMENT_SEPARATOR") + (app.dmenu ? "" : "\033[0;32m") + e.comment;
            }

            std::string haystack = plain + "\t" + e.exec;
            if (hidden.matches(haystack)) continue;
            if (keywords.active() && !keywords.matches(haystack)) continue;

            std::string text = colored;
            std::error_code ec;
            if (images && !e.icon.empty() && fs::is_regular_file(util::from_utf8(e.icon), ec)) {
                text = "img://" + e.icon + "\t" + colored;
            }
            lines.push_back({text, plain, i});
        }

        if (lines.empty()) {
            std::cout << "No desktop entries found." << std::endl;
            return 1;
        }

        auto opts = listing::options(cfg);
        std::stable_sort(lines.begin(), lines.end(), [&](const Line& a, const Line& b) {
            return opts.reverse ? listing::less(b.plain, a.plain, opts) : listing::less(a.plain, b.plain, opts);
        });
        if (!cfg.flag("DISPLAY_DUPLICATES")) {
            lines.erase(std::unique(lines.begin(), lines.end(), [](const Line& a, const Line& b) { return a.text == b.text; }),
                        lines.end());
        }

        std::string input;
        for (auto& l : lines) input += l.text + "\n";

        bool restart = false;
        for (auto& sel : app.choose(Kind::Desktop, input)) {
            if (sel == "?") {
                print_help(app);
                restart = true;
                break;
            }
            app.log("User input: " + sel);

            std::string clean = util::strip_sgr(sel);
            if (util::starts_with(clean, "img://")) {
                size_t tab = clean.find('\t');
                if (tab != std::string::npos) clean = clean.substr(tab + 1);
            }

            const Entry* chosen = nullptr;
            for (auto& l : lines) {
                if (l.plain == clean) { chosen = &entries[l.index]; break; }
            }
            if (!chosen) {
                size_t best = 0;
                for (auto& l : lines) {
                    const std::string& t = entries[l.index].title;
                    if (t.size() > best && util::starts_with(clean, t)) { best = t.size(); chosen = &entries[l.index]; }
                }
            }
            if (chosen) launch(app, *chosen);
            if (!cfg.flag("MULTISELECT")) break;
        }
        if (!restart) return 0;
    }
}
