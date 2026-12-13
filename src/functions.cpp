

#include <functions.hpp>
#include <menuu.hpp>
#include <draw.hpp>
#include <match.hpp>
#include <stream.hpp>
#include <mutex>
#include <map>
#include <memory>

namespace {
    std::mutex mtx;


    std::map<std::string, menuu_function>& table() {
        static std::map<std::string, menuu_function> t = [] {
            std::map<std::string, menuu_function> m;

            const std::pair<const char*, void(*)(const Arg&)> builtin[] = {
                    { "move_up", move_up },
                    { "move_down", move_down },
                    { "move_left", move_left },
                    { "move_right", move_right },
                    { "move_end", move_end },
                    { "move_start", move_start },
                    { "move_next", move_next },
                    { "move_prev", move_prev },
                    { "move_item", move_item },
                    { "paste", paste },
                    { "restore_selection", restore_selection },
                    { "clear", clear },
                    { "clear_and_insert", clear_and_insert },
                    { "view_history", view_history },
                    { "move_word", move_word },
                    { "delete_word", delete_word },
                    { "move_cursor", move_cursor },
                    { "navigate_history", navigate_history },
                    { "backspace", backspace },
                    { "select_item", select_item },
                    { "mark_item", mark_item },
                    { "quit", quit },
                    { "complete", complete },
                    { "set_image_size", set_image_size },
                    { "reset_image", reset_image },
                    { "set_image_position", set_image_position },
                    { "set_image_gaps", set_image_gaps },
                    { "set_lines", set_lines },
                    { "screenshot", screenshot },
                    { "set_columns", set_columns },
                    { "set_x", set_x },
                    { "set_y", set_y },
                    { "set_w", set_w },
                    { "toggle_module", toggle_module },
                { "show_module", show_module },
                { "hide_module", hide_module },
                { "toggle_regex", toggle_regex },
                    { "toggle_fuzzy_matching", toggle_fuzzy_matching },
                    { "set_profile", set_profile },
                    { "set_line_height", set_line_height },
                    { "toggle_mode", toggle_mode },
                    { "output_hover", output_hover },
                    { "select_hover", select_hover },
                    { "mark_hover", mark_hover },
                    { "spawn", spawn },
            };

            for (const auto& it : builtin) {
                auto* fn = it.second;
                m[it.first] = [fn](Arg& arg) { fn(arg); };
            }


            const std::pair<const char*, void(*)()> plain[] = {
                { "draw_menu",       draw_menu },
                { "draw_menu_layer", draw_menu_layer },
                { "resize_client",   resize_client },
                { "match",           match },
                { "read_stdin",      read_stdin },
            };

            for (const auto& it : plain) {
                auto* fn = it.second;
                m[it.first] = [fn](Arg&) { fn(); };
            }

            return m;
        }();

        return t;
    }
}

const menuu_function* find_function(const std::string& name) {
    std::lock_guard<std::mutex> lock(mtx);

    auto& t = table();
    const auto it = t.find(name);

    return it == t.end() ? nullptr : &it->second;
}

void register_function(const std::string& name, menuu_function fn) {
    std::lock_guard<std::mutex> lock(mtx);

    table()[name] = std::move(fn);
}

std::vector<std::string> function_names() {
    std::lock_guard<std::mutex> lock(mtx);

    std::vector<std::string> ret;
    for (const auto& it : table()) {
        ret.push_back(it.first);
    }

    return ret;
}
