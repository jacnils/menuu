#pragma once

#include <nlohmann/json.hpp>

#ifdef MENUU_WINDOWS

void handle_keys_win(nlohmann::json& json);
void handle_mouse_win(nlohmann::json& json);

#endif
