#pragma once

#include <string>
#include <nlohmann/json.hpp>

void load_config(nlohmann::json& json);
void apply_config_json(const std::string& text);
