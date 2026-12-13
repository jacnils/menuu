

#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace platform {

#ifdef _WIN32
constexpr bool is_windows = true;
#else
constexpr bool is_windows = false;
#endif


void init();


std::vector<std::string> get_args(int argc, char** argv);


std::string env(const std::string& name);
std::string home_dir();
std::string conf_dir();
std::string cache_dir();
std::string temp_dir();


std::vector<std::string> path_dirs();
std::string find_in_path(const std::string& name);
bool is_executable_file(const std::filesystem::path& p);

std::string executable_display_name(const std::filesystem::directory_entry& e);



bool run_capture(const std::vector<std::string>& argv, const std::string& input, std::string& output);

bool shell_capture(const std::string& cmdline, std::string& output);

int run_inherit(const std::vector<std::string>& argv);

bool spawn_detached(const std::vector<std::string>& argv);


bool spawn_shell(const std::string& cmdline);

bool spawn_commandline(const std::string& cmdline);

bool open_with_system(const std::string& target);



bool extract_icon_png(const std::string& path, const std::string& out_png, int size);

}
