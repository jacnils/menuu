



#include "app.hpp"
#include "platform.hpp"
#include "util.hpp"

#include <fstream>
#include <iostream>

namespace {

void print_cli_help() {
    std::cout <<
        "menuu_run - Run launcher for menuu\n"
        "\n"
        "menuu_run -x,   --run               List entries in $PATH.\n"
        "menuu_run -fm,  --fm <dir>          List files and directories in <dir>\n"
        "menuu_run -d,   --desktop           List desktop entries (.desktop files, Start Menu shortcuts on Windows).\n"
        "menuu_run -p,   --full-path         Print the full path to the file selected (-fm)\n"
        "menuu_run -np,  --no-full-path      Don't print the full path to the file selected (-fm)\n"
        "menuu_run -cc,  --clear-cache       Clear cache, useful if you just installed/uninstalled a program (-d)\n"
        "menuu_run -sb,  --show-bookmarks    Show bookmarks immediately\n"
        "menuu_run -nsb, --no-show-bookmarks Don't show bookmarks immediately\n"
        "menuu_run -dm,  --dmenu             Run menuu_run using dmenu instead of menuu\n"
        "menuu_run -ndm, --no-dmenu          Run menuu_run using menuu instead of dmenu\n"
        "menuu_run -h,   --help              Print this help\n"
        "menuu_run -o,   --stdout            Print to standard output and do not execute the selected item\n"
        "menuu_run -no,  --no-stdout         Don't print to standard output, execute the selected item\n"
        "menuu_run -a,   --args <args>       Pass <args> to menuu\n"
        "\n"
        "See menuu(1) and menuu_run(1) for more information.\n";
}

enum class Function { Run, Fm, Desktop, Help };

}

int main(int argc, char** argv) {
    platform::init();

    App app;
    app.cfg.load();
    Config& cfg = app.cfg;

    {
        std::error_code ec;
        fs::remove(util::from_utf8(cfg.get("LOGFILE")), ec);
        app.log("menuu_run log");
    }


    Function function = Function::Run;
    std::string feature = cfg.get("DEFAULT_FEATURE");
    if (feature == "fm") function = Function::Fm;
    else if (feature == "desktop") function = Function::Desktop;
    else if (feature == "help") function = Function::Help;

    std::string dir = cfg.get("DEFAULT_DIRECTORY");
    if (dir.empty()) {
        std::error_code ec;
        dir = util::to_utf8(fs::current_path(ec));
    }

    auto args = platform::get_args(argc, argv);
    std::string margs;
    for (size_t i = 0; i < args.size(); ++i) {
        const std::string& a = args[i];
        const std::string* next = i + 1 < args.size() ? &args[i + 1] : nullptr;

        if (a == "-x" || a == "--run") function = Function::Run;
        else if (a == "-o" || a == "--stdout") cfg.set("STDOUT", "true");
        else if (a == "-no" || a == "--no-stdout") cfg.set("STDOUT", "false");
        else if (a == "-sb" || a == "--show-bookmarks") app.show_bookmarks = true;
        else if (a == "-nsb" || a == "--no-show-bookmarks") app.show_bookmarks = false;
        else if (a == "-fm" || a == "--fm") {
            std::error_code ec;
            if (next && fs::is_directory(util::from_utf8(*next), ec)) {
                dir = *next;
                ++i;
            }
            function = Function::Fm;
        }
        else if (a == "-cc" || a == "--clear-cache") app.clear_cache = true;
        else if (a == "-d" || a == "--desktop") function = Function::Desktop;
        else if (a == "-p" || a == "--full-path") cfg.set("USE_FULL_PATH", "true");
        else if (a == "-np" || a == "--no-full-path") cfg.set("USE_FULL_PATH", "false");
        else if (a == "-dm" || a == "--dmenu") cfg.set("DMENU_COMPAT", "true");
        else if (a == "-ndm" || a == "--no-dmenu") cfg.set("DMENU_COMPAT", "false");
        else if (a == "-a" || a == "--args") {
            if (!next || next->empty()) {
                std::cout << "You must specify a list of arguments to pass to " << cfg.get("RUNLAUNCHER") << "." << std::endl;
                return 1;
            }
            margs = *next;
            ++i;
        }
        else if (a == "-h" || a == "--help") function = Function::Help;
        else {
            std::cout << "menuu_run: Invalid argument: '" << a << "'. If you meant to pass this to menuu, use the '-a' option."
                      << std::endl;
        }
    }
    app.margs = util::split_command(margs);


    {
        fs::path hist = util::from_utf8(cfg.get("HISTORY"));
        std::error_code ec;
        if (hist.has_parent_path()) fs::create_directories(hist.parent_path(), ec);
        if (fs::exists(hist, ec)) {
            app.hist_file = cfg.get("HISTORY");
        } else if (std::ofstream(hist).good()) {
            app.hist_file = cfg.get("HISTORY");
        } else {
            std::cerr << "menuu_run: Failed to write history file" << std::endl;
        }
        fs::create_directories(util::from_utf8(cfg.cache_dir), ec);
    }


    app.launcher = cfg.get("RUNLAUNCHER");
    app.dmenu = cfg.flag("DMENU_COMPAT");
    if (!app.dmenu && platform::find_in_path(app.launcher).empty()) app.dmenu = true;
    if (app.dmenu) {
        app.launcher = "dmenu";
        cfg.set("IMAGE", "false");
    }

    switch (function) {
        case Function::Run: return run_mode(app);
        case Function::Fm: return fm_mode(app, dir);
        case Function::Desktop: return desktop_mode(app);
        case Function::Help: print_cli_help(); return 0;
    }
    return 0;
}
