#pragma once

#include <string>

void py_initialize();
bool py_run_file(const std::string& path);
bool py_active();
