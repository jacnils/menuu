

#include <win/binds.hpp>

#ifdef MENUU_WINDOWS

#include <menuu.hpp>
#include <config/config.hpp>
#include <functions.hpp>
#include <win/key.hpp>
#include <win/mouse.hpp>
#include <stdexcept>

using json = nlohmann::json;

static void parse_argument(const json& it, Arg& arg) {
    if (!it.contains("argument")) {
        return;
    }

    const auto& a = it.at("argument");

    if (a.is_string()) {
        arg.c = a.get<std::string>();
    } else if (a.is_number_unsigned()) {
        arg.i = static_cast<int>(arg.ui = a.get<unsigned int>());
    } else if (a.is_number_integer()) {
        arg.i = a.get<int>();
    } else if (a.is_number_float()) {
        arg.f = a.get<float>();
    }
}

static const menuu_function* lookup_function(const json& it) {
    if (!it.contains("function") || !it.at("function").is_string()) {
        return nullptr;
    }

    const auto name = it.at("function").get<std::string>();

    return find_function(name);
}


static bool get_int(const json& it, const char* key, int& out) {
    if (!it.contains(key)) {
        return false;
    }

    const auto& v = it.at(key);

    if (v.is_number_integer()) {
        out = v.get<int>();
        return true;
    }

    if (v.is_array() && v.size() == 1 && v.at(0).is_number_integer()) {
        out = v.at(0).get<int>();
        return true;
    }

    return false;
}

void handle_keys_win(json& j) {
    if (!j.contains("keys") || !j.at("keys").is_array() || j.at("keys").empty()) {
        return;
    }

    win_keys.clear();

    for (const auto& it : j.at("keys")) {
        WinKey key;

        parse_argument(it, key.arg);

        if (const auto* f = lookup_function(it)) {
            key.func = *f;
        }

        if (it.contains("key") && it.at("key").is_string()) {
            const auto name = it.at("key").get<std::string>();

            for (const auto& k : win_key_list()) {
                if (k.key == name) {
                    key.keysym = k.keysym;
                }
            }
        }

        int mode = 0;
        if (get_int(it, "mode", mode)) {
            key.mode = mode;
        }

        if (it.contains("modifier") && it.at("modifier").is_string()) {
            const auto name = it.at("modifier").get<std::string>();

            for (const auto& m : win_mod_list()) {
                if (m.mod == name) {
                    key.mod = m.modifier;
                }
            }
        }

        win_keys.push_back(key);
    }
}

void handle_mouse_win(json& j) {
    if (!j.contains("mouse") || !j.at("mouse").is_array() || j.at("mouse").empty()) {
        return;
    }


    static const WinButtonType button_list[] = {
        WinButtonType::LeftClick,
        WinButtonType::RightClick,
        WinButtonType::MiddleClick,
        WinButtonType::ScrollUp,
        WinButtonType::ScrollDown,
    };

    win_buttons.clear();

    for (const auto& it : j.at("mouse")) {
        WinMouse mouse{};

        parse_argument(it, mouse.arg);

        const auto* f = lookup_function(it);
        if (!f) {
            throw std::runtime_error{"Invalid defined mouse binding in config file"};
        }
        mouse.func = *f;

        int button = 0;
        if (!get_int(it, "button", button) || button < 0 || static_cast<size_t>(button) >= std::size(button_list)) {
            throw std::runtime_error{"Invalid defined mouse binding in config file"};
        }
        mouse.button = button_list[button];

        int click = 0;
        if (!get_int(it, "click", click)) {
            throw std::runtime_error{"Invalid defined mouse binding in config file"};
        }
        mouse.click = static_cast<ClickType>(click);

        win_buttons.push_back(mouse);
    }
}

#endif
