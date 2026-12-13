#pragma once

#include <arg.hpp>
#include <functional>
#include <string>
#include <vector>

using menuu_function = std::function<void(Arg&)>;

const menuu_function* find_function(const std::string& name);
void register_function(const std::string& name, menuu_function fn);
std::vector<std::string> function_names();
