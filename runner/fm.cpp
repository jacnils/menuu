


#include "app.hpp"
#include "platform.hpp"
#include "util.hpp"

#include <algorithm>
#include <iostream>

namespace {

void exec_file(const App& app, const fs::path& path) {
    const Config& cfg = app.cfg;
    std::string full = util::to_utf8(path);
    std::string name = util::to_utf8(path.filename());

    if (cfg.flag("STDOUT")) {
        std::cout << (cfg.flag("USE_FULL_PATH") ? full : name) << std::endl;
        return;
    }

    std::string ext = util::lower(util::to_utf8(path.extension()));
    if (ext == ".html" || ext == ".htm") {
        app.open_with(cfg.get("BROWSER"), full, true);
    } else if (ext == ".pdf") {
        app.open_with(cfg.get("PDF_READER"), full, true);
    } else if (ext == ".flac" || ext == ".mp3" || ext == ".wav" || ext == ".ogg" || ext == ".mp4" ||
               ext == ".mov" || ext == ".mkv") {
        app.open_with(cfg.get("PLAYER"), full, true);
    } else if (ext == ".theme") {
        app.open_with(cfg.get("EDITOR"), full, true);
    } else if (platform::is_executable_file(path)) {
        if (platform::is_windows) platform::open_with_system(full);
        else platform::run_inherit({full});
    } else {
        std::string generic = cfg.has("GENERIC") ? cfg.get("GENERIC")
                              : platform::is_windows ? "" : cfg.get("TERMINAL") + " " + cfg.get("EDITOR");
        app.open_with(generic, full, true);
    }
}

}

bool fm_navigate(App& app, const std::string& dirarg) {
    std::error_code ec;
    fs::path dir = util::from_utf8(dirarg);
    if (!fs::is_directory(dir, ec)) return false;
    fs::current_path(dir, ec);
    if (ec) {
        std::cerr << "menuu_run: cannot enter '" << dirarg << "'\n";
        return false;
    }
    fs::path cwd = fs::current_path(ec);

    struct Item {
        std::string name;
        bool dir;
        bool exec;
    };
    std::vector<Item> items;
    const bool hidden = app.cfg.flag("SHOW_HIDDEN");
    fs::directory_iterator it(cwd, fs::directory_options::skip_permission_denied, ec);
    for (; !ec && it != fs::directory_iterator(); it.increment(ec)) {
        std::string name = util::to_utf8(it->path().filename());
        if (!hidden && !name.empty() && name[0] == '.') continue;
        std::error_code e2;
        bool is_dir = it->is_directory(e2);
        items.push_back({name, is_dir, !is_dir && platform::is_executable_file(it->path())});
    }
    std::sort(items.begin(), items.end(), [](const Item& a, const Item& b) {
        std::string la = util::lower(a.name), lb = util::lower(b.name);
        return la != lb ? la < lb : a.name < b.name;
    });

    std::string text;
    for (auto& i : items) {
        if (!app.dmenu && i.dir) text += "\033[01;34m" + i.name + "\033[0m\n";
        else if (!app.dmenu && i.exec) text += "\033[01;32m" + i.name + "\033[0m\n";
        else text += i.name + "\n";
    }
    text += "..\n";


    std::vector<fs::path> targets;
    for (auto& line : app.choose(Kind::Fm, text)) {
        std::string clean = util::strip_sgr(line);
        targets.push_back((cwd / util::from_utf8(clean)).lexically_normal());
    }

    for (auto& t : targets) {
        app.log("Selected: " + util::to_utf8(t));
        if (fs::is_directory(t, ec)) {
            fm_navigate(app, util::to_utf8(t));
        } else if (fs::is_regular_file(t, ec)) {
            exec_file(app, t);
        } else {
            return false;
        }
        if (!app.cfg.flag("MULTISELECT")) break;
    }
    return true;
}

int fm_mode(App& app, const std::string& dir) {
    return fm_navigate(app, dir) ? 0 : 1;
}
