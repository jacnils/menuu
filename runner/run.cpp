


#include "app.hpp"
#include "listing.hpp"
#include "platform.hpp"
#include "util.hpp"

#include <fstream>
#include <iostream>
#include <set>

namespace {

enum class Exec { Shell, Web, Torrent, Term, Man, Mark };

struct Bookmark {
    std::string label;
    std::string command;
};

std::vector<Bookmark> read_bookmarks(const App& app) {
    std::vector<Bookmark> out;
    std::ifstream in(util::from_utf8(app.cfg.get("BOOKMARK_FILE")));
    std::string line;
    while (std::getline(in, line)) {
        while (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        size_t c = line.find(':');
        if (c == std::string::npos) out.push_back({line, line});
        else out.push_back({line.substr(0, c), line.substr(c + 1)});
    }
    return out;
}

const Bookmark* find_bookmark(const std::vector<Bookmark>& bms, const std::string& label) {
    const Bookmark* found = nullptr;
    for (auto& b : bms) {
        if (b.label == label) found = &b;
    }
    return found;
}

void ensure_bookmark_file(const App& app) {
    fs::path p = util::from_utf8(app.cfg.get("BOOKMARK_FILE"));
    std::error_code ec;
    if (fs::exists(p, ec)) return;
    if (p.has_parent_path()) fs::create_directories(p.parent_path(), ec);
    std::ofstream(p).flush();
}

std::vector<std::string> list_path(const App& app) {
    const Config& cfg = app.cfg;
    listing::Filter hidden(cfg.get("HIDDEN_KEYWORDS"), "HIDDEN_KEYWORDS");
    listing::Filter keywords(cfg.get("KEYWORDS"), "KEYWORDS");

    std::vector<std::string> names;
    std::set<std::string> seen_dirs;
    for (auto& d : platform::path_dirs()) {
        fs::path dir = util::from_utf8(d);
        std::error_code ec;
        if (!seen_dirs.insert(util::to_utf8(dir)).second) continue;
        fs::directory_iterator it(dir, fs::directory_options::skip_permission_denied, ec);
        if (ec) continue;
        for (; it != fs::directory_iterator(); it.increment(ec)) {
            if (ec) break;
            std::string name = platform::executable_display_name(*it);
            if (name.empty()) continue;
            if (hidden.matches(name)) continue;
            if (keywords.active() && !keywords.matches(name)) continue;
            names.push_back(name);
        }
    }

    if (cfg.flag("DISPLAY_BOOKMARKS")) {
        for (auto& b : read_bookmarks(app)) names.push_back(b.label);
    }

    auto opts = listing::options(cfg);
    listing::sort_unique(names, opts, !cfg.flag("DISPLAY_DUPLICATES"));
    return names;
}

void print_help(const App& app) {
    const Config& cfg = app.cfg;
    std::vector<std::string> extra;
    std::string col;
    if (!app.dmenu) {
        col = "\033[0;31m";
        extra = {"--lines", "30", "--columns", "1", "--normal", "--sgr1", cfg.get("HELP_COLOR"), "--hide-cursor",
                 "--no-allow-typing", "--no-color-items", "--hide-prompt", "--hide-powerline", "--hide-input",
                 "--hide-right-arrow", "--hide-left-arrow", "--hide-mode", "--hide-match-count", "--hide-caps"};
    }
    std::string text =
        "Start typing in keywords to list out entries. Press Enter to select an entry. The selected entry will be run through a shell.\n"
        "To set menuu options, you pass arguments to 'menuu_run' directly. See 'menuu --help' for a list of valid arguments.\n"
        "To configure menuu, copy the default menuu.conf to " + cfg.config_dir + "/../menuu.conf and edit that.\n"
        "\n"
        "- Type in '?' to show this help screen at any time.\n"
        "- If the entry selected starts with 'www', it will instead be treated as a link and spawned in a web browser ($BROWSER)\n"
        "- If the entry selected starts with 'magnet', it will instead be treated as a magnet link and spawned in a torrent client ($TORRENT)\n"
        "- If the entry selected starts with '?' followed by a valid command, it will be opened as a man page in menuu.\n"
        "- If the entry starts with '#' followed by a valid command, it will be opened in the defined terminal emulator.\n"
        "\n"
        "Enter '@' to show the bookmark list. Enter '@<text>:<command>' to add a bookmark. If the bookmark is selected, the\n"
        "<command> will be executed. Enter @c to clear the bookmark list. '@<text>' is also valid, and then <text> will be\n"
        "executed instead.\n"
        "\n" + col + "Note: This may also be displayed if you deleted your menuu configuration directory.\n";
    app.choose(Kind::Help, text, extra);
}

void clean_history(const App& app) {
    if (app.hist_file.empty()) return;
    fs::path p = util::from_utf8(app.hist_file);
    std::ifstream in(p);
    if (!in) return;
    std::string line, kept;
    bool changed = false;
    while (std::getline(in, line)) {
        if (!line.empty() && line[0] == '@') { changed = true; continue; }
        kept += line + "\n";
    }
    in.close();
    if (changed) std::ofstream(p, std::ios::trunc) << kept;
}

void run_bookmark(const Bookmark& b) {
    platform::spawn_shell(b.command);
}


void show_bookmarks(const App& app) {
    auto bms = read_bookmarks(app);
    std::vector<std::string> labels;
    for (auto& b : bms) labels.push_back(b.label);
    listing::sort_unique(labels, listing::options(app.cfg), !app.cfg.flag("DISPLAY_DUPLICATES"));

    std::string input;
    for (auto& l : labels) input += l + "\n";
    for (auto& sel : app.choose(Kind::Bookmarks, input)) {
        app.log("Bookmark selected: '" + sel + "'");
        if (const Bookmark* b = find_bookmark(bms, sel)) run_bookmark(*b);
        if (!app.cfg.flag("MULTISELECT")) break;
    }
}

enum class Result { Done, Restart };

Result handle(App& app, std::string sout) {
    const Config& cfg = app.cfg;
    app.log("Run launcher output: '" + sout + "'");

    if (app.show_bookmarks) sout = "@";


    if (sout == "?") {
        print_help(app);
        return Result::Restart;
    }
    if (sout == "@") {
        show_bookmarks(app);
        return Result::Done;
    }
    if (sout == "@c") {
        std::ofstream(util::from_utf8(cfg.get("BOOKMARK_FILE")), std::ios::trunc);
        return Result::Restart;
    }


    Exec type = Exec::Shell;
    listing::Filter web(cfg.get("WEB_GREP"), "WEB_GREP");
    listing::Filter magnet(cfg.get("MAGNET_GREP"), "MAGNET_GREP");
    if (web.matches(sout)) type = Exec::Web;
    if (magnet.matches(sout)) type = Exec::Torrent;

    auto words = util::split_ws(sout);
    if (!words.empty()) {
        if (words[0] == "magnet") type = Exec::Torrent;
        else if (words[0] == "www") type = Exec::Web;
    }
    switch (sout[0]) {
        case '#': type = Exec::Term; break;
        case '?': type = Exec::Man; break;
        case '@': type = Exec::Mark; break;
        default: break;
    }

    app.log(std::string("Type: ") + std::to_string(static_cast<int>(type)));

    if (cfg.flag("STDOUT")) {
        std::cout << sout << std::endl;
        return Result::Done;
    }

    if (type == Exec::Mark) {
        std::ofstream(util::from_utf8(cfg.get("BOOKMARK_FILE")), std::ios::app) << sout.substr(1) << "\n";
        return Result::Restart;
    }

    if (type == Exec::Shell || type == Exec::Man) {
        auto bms = read_bookmarks(app);
        if (type == Exec::Shell) {
            if (const Bookmark* b = find_bookmark(bms, sout)) {
                run_bookmark(*b);
                return Result::Done;
            }
        }
    }

    std::error_code ec;
    if (type == Exec::Shell && fs::is_directory(util::from_utf8(sout), ec) && platform::find_in_path(sout).empty()) {
        fm_navigate(app, sout);
        return Result::Done;
    }

    switch (type) {
        case Exec::Shell:
            platform::spawn_shell(sout);
            break;
        case Exec::Term:
            platform::spawn_commandline(cfg.get("TERMINAL") + " " + util::trim(sout.substr(1)));
            break;
        case Exec::Web: {
            std::string url = sout;
            if (words.size() > 1 && words[0] == "www") url = util::trim(sout.substr(sout.find("www") + 3));
            else if (util::starts_with(url, "www.")) url = "https://" + url;
            app.open_with(cfg.get("BROWSER"), url);
            break;
        }
        case Exec::Torrent: {
            std::string link = sout;
            if (words.size() > 1 && words[0] == "magnet") link = util::trim(sout.substr(sout.find("magnet") + 6));
            app.open_with(cfg.get("TORRENT"), link);
            break;
        }
        case Exec::Man: {
            std::string name = util::trim(sout.substr(1));
            if (platform::find_in_path(name).empty()) break;
            std::string cmd = cfg.get("MAN_CMD");
            size_t pos;
            while ((pos = cmd.find("%s")) != std::string::npos) cmd.replace(pos, 2, name);
            std::string text;
            platform::shell_capture(cmd, text);
            app.show_text(text, "man " + name);
            break;
        }
        case Exec::Mark:
            break;
    }
    return Result::Done;
}

}

int run_mode(App& app) {
    ensure_bookmark_file(app);

    for (;;) {
        std::vector<std::string> selected;
        if (app.show_bookmarks) selected = {"@"};
        else selected = app.choose(Kind::Run, [&] {
            std::string in;
            for (auto& l : list_path(app)) in += l + "\n";
            return in;
        }());

        clean_history(app);

        bool restart = false;
        for (auto& sout : selected) {
            if (handle(app, sout) == Result::Restart) {
                restart = true;
                break;
            }
            if (!app.cfg.flag("MULTISELECT")) break;
        }
        if (!restart) return 0;
    }
}
