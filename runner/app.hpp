

#pragma once

#include "config.hpp"

#include <string>
#include <vector>

enum class Kind { Run, Fm, Bookmarks, Desktop, Help };

struct App {
    Config cfg;
    bool dmenu = false;
    std::string launcher;
    std::vector<std::string> margs;
    std::string hist_file;
    bool show_bookmarks = false;
    bool clear_cache = false;

    void log(const std::string& line) const;


    std::vector<std::string> launcher_args(Kind kind) const;

    std::vector<std::string> choose(Kind kind, const std::string& input, const std::vector<std::string>& extra = {}) const;

    void show_text(const std::string& text, const std::string& prompt) const;


    void open_with(const std::string& program, const std::string& target, bool wait = false) const;
};

int run_mode(App& app);
int fm_mode(App& app, const std::string& dir);
int desktop_mode(App& app);


bool fm_navigate(App& app, const std::string& dir);
