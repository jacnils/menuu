
#include <config/config.hpp>
#include <options.hpp>
#include <py/python.hpp>
#include <filesystem>
#include <iostream>
#include <stdexcept>




void conf_init() {
    std::string file{};


    if (configfile.empty()) {

        const std::string dir = menuu_config_dir();
        if (dir.empty()) {
#ifdef MENUU_WINDOWS
            die("menuu: APPDATA environment variable is not set");
#else
            die("menuu: HOME environment variable is not set");
#endif
        }

        file = (std::filesystem::path(dir) / "menuu" / "menuu.py").string();
    } else {
        file = configfile;
    }


    if (!std::filesystem::is_regular_file(file)) {
        return;
    }

    if (!py_run_file(file)) {
        throw std::runtime_error{"Failed to execute the Python configuration file. Halting."};
    }
}
