


#include "app.hpp"
#include "platform.hpp"
#include "util.hpp"

#include <fstream>
#include <iostream>

void App::log(const std::string& line) const {
    std::ofstream out(util::from_utf8(cfg.get("LOGFILE")), std::ios::app);
    if (out) out << line << '\n';
}

std::vector<std::string> App::launcher_args(Kind kind) const {
    std::vector<std::string> a;
    auto add = [&](const std::vector<std::string>& v) { a.insert(a.end(), v.begin(), v.end()); };
    auto hist = [&]() {
        if (!hist_file.empty()) add({"--hist-file", hist_file});
    };

    if (dmenu) {
        switch (kind) {
            case Kind::Run: break;
            case Kind::Bookmarks: break;
            default: add({"-l", "20"}); break;
        }
        add(margs);
        if (kind == Kind::Bookmarks) add({"-p", cfg.get("BOOKMARK_PROMPT")});
        return a;
    }

    switch (kind) {
        case Kind::Fm:
            add({"--insert", "--lines", "20", "--columns", "1"});
            hist();
            add(cfg.list("RUNLAUNCHER_FM_ARGS"));
            add(margs);
            add({"--pretext", cfg.get("RUNLAUNCHER_FM_PRETEXT")});
            break;
        case Kind::Run:
            add({"--insert"});
            hist();
            add(cfg.list("RUNLAUNCHER_RUN_ARGS"));
            add(margs);
            add({"--pretext", cfg.get("RUNLAUNCHER_RUN_PRETEXT")});
            break;
        case Kind::Bookmarks:
            add({"--insert"});
            hist();
            add({"--prompt", cfg.get("BOOKMARK_PROMPT")});
            add(cfg.list("RUNLAUNCHER_BM_ARGS"));
            add(margs);
            add({"--pretext", cfg.get("RUNLAUNCHER_BM_PRETEXT")});
            break;
        case Kind::Desktop:
            add({"--insert", "--sgr1", cfg.get("DESCRIPTION_COLOR"), "--sgr2", cfg.get("COMMENT_COLOR"),
                 "--lines", "20", "--columns", "1"});
            if (cfg.flag("IMAGE")) add({"--image-size", "100", "--image-gaps", "20", "--display-icons", "--no-display-image"});
            add(cfg.list("RUNLAUNCHER_DESKTOP_ARGS"));
            add(margs);
            add({"--pretext", cfg.get("RUNLAUNCHER_DESKTOP_PRETEXT")});
            break;
        case Kind::Help:
            add({"--insert"});
            hist();
            add(cfg.list("RUNLAUNCHER_HELP_ARGS"));
            add(margs);
            add({"--pretext", cfg.get("RUNLAUNCHER_HELP_PRETEXT")});
            break;
    }
    return a;
}

std::vector<std::string> App::choose(Kind kind, const std::string& input, const std::vector<std::string>& extra) const {
    std::vector<std::string> argv{launcher};
    auto args = launcher_args(kind);
    argv.insert(argv.end(), args.begin(), args.end());
    argv.insert(argv.end(), extra.begin(), extra.end());

    std::string out;
    if (!platform::run_capture(argv, input, out)) {
        std::cerr << "menuu_run: failed to start '" << launcher << "'";
        if (dmenu && !platform::is_windows) std::cerr << " (is dmenu installed?)";
        std::cerr << '\n';
        return {};
    }
    return util::split_lines(out);
}

void App::show_text(const std::string& text, const std::string& prompt) const {
    std::vector<std::string> argv{launcher};
    if (dmenu) argv.insert(argv.end(), {"-l", "40", "-p", prompt});
    else argv.insert(argv.end(), {"--lines", "40", "--columns", "1", "-p", prompt});
    std::string out;
    platform::run_capture(argv, text, out);
}

void App::open_with(const std::string& program, const std::string& target, bool wait) const {
    std::string t = target;
    std::string prog = util::trim(program);
    bool ok;
    if (prog.empty()) {
        ok = platform::open_with_system(t);
    } else {
        auto argv = util::split_command(prog);
        argv.push_back(t);
        ok = wait ? platform::run_inherit(argv) >= 0 : platform::spawn_detached(argv);
    }
    if (!ok) std::cerr << "menuu_run: failed to open '" << target << "'\n";
}
