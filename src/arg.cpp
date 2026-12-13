#include <arg.hpp>
#include <options.hpp>
#include <menuu.hpp>
#include <draw.hpp>
#include <match.hpp>
#include <history.hpp>
#include <x11/clipboard.hpp>
#include <win/init.hpp>
#include <layout.hpp>
#include <layout/modules.hpp>
#include <chrono>
#include <ctime>
#include <algorithm>
#include <stdexcept>

void move_left(const Arg& arg) {
    struct item *tmpsel;
    int i, offscreen = 0;
    int argu = arg.i ? arg.i : 1;


    if (!lines) {
        move_up(arg);
        return;
    }

    if (columns > 1) {
        if (!selecteditem) {
            return;
        }

        tmpsel = selecteditem;
        for (i = 0; i < lines; i++) {
            if (!tmpsel->left || tmpsel->left->right != tmpsel) {
                if (offscreen)
                    draw_menu();
                return;
            }
            if (tmpsel == currentitem)
                offscreen = 1;
            tmpsel = tmpsel->left;
        }
        selecteditem = tmpsel;
        if (offscreen) {
            for (int j = 0; j < argu; j++) {
                currentitem = previousitem;
            }
        }

        draw_menu();
        calcoffsets();
    }
}

void move_right(const Arg& arg) {
    struct item *tmpsel;
    int i, offscreen = 0;
    int argu = arg.i ? arg.i : 1;

    if (!lines) {
        move_down(arg);
        return;
    }

    if (columns > 1) {
        if (!selecteditem)
            return;
        tmpsel = selecteditem;
        for (i = 0; i < lines; i++) {
            if (!tmpsel->right ||  tmpsel->right->left != tmpsel) {
                if (offscreen)
                    draw_menu();
                return;
            }
            tmpsel = tmpsel->right;
            if (tmpsel == nextitem)
                offscreen = 1;
        }
        selecteditem = tmpsel;
        if (offscreen) {
            for (int j = 0; j < argu; j++)
                currentitem = nextitem;
        }
        calcoffsets();
    }

    draw_menu();
}

void move_down(const Arg& arg) {
    int argu = arg.i ? arg.i : 1;

    for (int j = 0; j < argu; j++) {
        if (selecteditem && selecteditem->right && (selecteditem = selecteditem->right) == nextitem) {
            currentitem = nextitem;
        }
    }

    calcoffsets();
    draw_menu();
}

void move_up(const Arg& arg) {
    int argu = arg.i ? arg.i : 1;

    for (int j = 0; j < argu; j++) {
        if (selecteditem && selecteditem->left && (selecteditem = selecteditem->left)->right == currentitem) {
            currentitem = previousitem;
        }
    }

    calcoffsets();
    draw_menu();
}

void complete(const Arg& arg) {
    int itc = 0;
    struct item *item;

    if (hideitem) return;

    if (matchend) {
        itc++;

        for (item = matchend; item && item->left; item = item->left)
            itc++;
    }

    if (!itc) {
        return;
    }

    strncpy(strings.input_text, selecteditem->text_without_sequences, sizeof strings.input_text - 1);
    strings.input_text[sizeof strings.input_text - 1] = '\0';
    ctx.cursor = strlen(strings.input_text);

    match();
    draw_menu();
}

void move_next(const Arg& arg) {
    if (!nextitem) {
        return;
    }

    selecteditem = currentitem = nextitem;
    draw_menu();
}

void move_prev(const Arg& arg) {
    if (!previousitem) {
        return;
    }

    selecteditem = currentitem = previousitem;
    calcoffsets();
    draw_menu();
}

void move_item(const Arg& arg) {
    for (int i = 0; i < arg.i; i++) {
        if (selecteditem && selecteditem->right && (selecteditem = selecteditem->right) == nextitem) {
            currentitem = nextitem;
            calcoffsets();
        }
    }

    draw_menu();
}

void move_start(const Arg& arg) {
    if (selecteditem == matches) {
        ctx.cursor = 0;
        draw_menu();
        return;
    }

    selecteditem = currentitem = matches;
    calcoffsets();
    draw_menu();
}

void move_end(const Arg& arg) {
    if (strings.input_text[ctx.cursor] != '\0') {
        ctx.cursor = strlen(strings.input_text);
        draw_menu();
        return;
    }

    if (nextitem) {
        currentitem = matchend;
        calcoffsets();
        currentitem = previousitem;
        calcoffsets();

        while (nextitem && (currentitem = currentitem->right))
            calcoffsets();
    }

    selecteditem = matchend;
    draw_menu();
}

void paste(const Arg& arg) {
#ifdef MENUU_WINDOWS
    paste_win();
#elif WAYLAND
    if (protocol) {
        paste_wl();
    } else {
#if X11
        paste_x11(arg.i);
#endif
    }
#elif X11
    paste_x11(arg.i);
#endif
}

void view_history(const Arg& arg) {
    int i;

    if (!histfile.empty()) {
        if (!history_items) {
            history_items = items;
            items = static_cast<item*>(calloc(histsz + 1, sizeof(struct item)));

            if (!items) {
                die("menuu: cannot allocate memory");
            }

            for (i = 0; i < histsz; i++) {
                items[i].raw_text = history[i];
            }
        } else {
            free(items);
            items = history_items;
            history_items = nullptr;
        }
    }

    match();
    draw_menu();
}

void delete_word(const Arg& arg) {
    if (ctx.cursor == 0) return;

    while (ctx.cursor > 0 && strchr(worddelimiters.c_str(), strings.input_text[nextrune(-1)])) {
        insert(nullptr, nextrune(-1) - ctx.cursor);
    } while (ctx.cursor > 0 && !strchr(worddelimiters.c_str(), strings.input_text[nextrune(-1)])) {
        insert(nullptr, nextrune(-1) - ctx.cursor);
    }

    draw_menu();
}

void move_word(const Arg& arg) {
    if (arg.i < 0) {
        while (ctx.cursor > 0 && strchr(worddelimiters.c_str(), strings.input_text[nextrune(-1)])) {
            ctx.cursor = nextrune(-1);
        } while (ctx.cursor > 0 && !strchr(worddelimiters.c_str(), strings.input_text[nextrune(-1)])) {
            ctx.cursor = nextrune(-1);
        }
    } else {
        while (strings.input_text[ctx.cursor] && strchr(worddelimiters.c_str(), strings.input_text[ctx.cursor])) {
            ctx.cursor = nextrune(+1);
        } while (strings.input_text[ctx.cursor] && !strchr(worddelimiters.c_str(), strings.input_text[ctx.cursor])) {
            ctx.cursor = nextrune(+1);
        }
    }

    draw_menu();
}

void move_cursor(const Arg& arg) {
    if (arg.i < 0) {
        if (ctx.cursor > 0) {
            ctx.cursor = nextrune(-1);
        }
    } else {
        if (strings.input_text[ctx.cursor]) {
            ctx.cursor = nextrune(+1);
        }
    }

    draw_menu();
}

void backspace(const Arg& arg) {
    if (ctx.cursor == 0)
        return;

    insert(nullptr, nextrune(-1) - ctx.cursor);
    draw_menu();
}

void mark_item(const Arg& arg) {
    if (!mark) return;
    if (selecteditem && is_selected(selecteditem->index)) {
        for (int i = 0; i < sel_size; i++) {
            if (sel_index[i] == selecteditem->index) {
                sel_index[i] = -1;
            }
        }
    } else {
        for (int i = 0; i < sel_size; i++) {
            if (sel_index[i] == -1) {
                sel_index[i] = selecteditem->index;
                return;
            }
        }

        sel_size++;
        sel_index = static_cast<int*>(realloc(sel_index, (sel_size + 1) * sizeof(int)));
        sel_index[sel_size - 1] = selecteditem->index;
    }
}

void select_item(const Arg& arg) {
    char *selection;


    if (printindex && selecteditem && arg.i) {
        fprintf(stdout, "%d\n", selecteditem->index);
        cleanup();
        exit(0);
    }


    if (selecteditem && arg.i && !hideitem) {
        selection = selecteditem->raw_text;
    } else {
        selection = strings.input_text;
    }

    for (int i = 0; i < sel_size; i++) {
        if (sel_index[i] != -1 && (!selecteditem || selecteditem->index != sel_index[i])) {
            puts(items[sel_index[i]].raw_text);
        }
    }

    if (!selection)
        return;

    puts(selection);
    savehistory(selection);

    cleanup();
    exit(0);
}

void navigate_history(const Arg& arg) {
    navigatehistfile(arg.i);
    draw_menu();
}

void restore_selection(const Arg& arg) {
    strings.input_text[ctx.cursor] = '\0';
    match();
    draw_menu();
}

void clear(const Arg& arg) {
    insert(nullptr, 0 - ctx.cursor);
    draw_menu();
}

void clear_and_insert(const Arg& arg) {
    insert(nullptr, 0 - ctx.cursor);

    ctx.mode = 1;
    ctx.allow_input = 0;
    strncpy(strings.mode_text, instext.c_str(), 15);

    calcoffsets();
    draw_menu();
}

void quit(const Arg& arg) {
    cleanup();
    exit(0);
}

void set_line_height(const Arg& arg) {
    lineheight += arg.i;
    ctx.item_height = std::max(draw.get_font_manager().get_height(), draw.get_font_manager().get_height() + 2 + lineheight);

    resize_client();
    draw_menu();
}


static void change_image_prop(const char* name, int fallback, int delta, int minimum) {
    layout::Module* m = layout::find("image");
    if (!m) return;

    const int value = layout::get_int(m->props, name, fallback) + delta;
    m->props[name] = std::max(value, minimum);

    resize_client();
    draw_menu();
}

void set_image_size(const Arg& arg) {
    change_image_prop("size", std::max(imagewidth, imageheight), arg.i, 16);
}

void set_image_position(const Arg& arg) {
    layout::Module* m = layout::find("image");
    if (!m) return;


    const int position = (layout::get_int(m->props, "position", imageposition) + arg.i + 4) % 4;
    m->props["position"] = position;

    draw_menu();
}

void set_image_gaps(const Arg& arg) {
    change_image_prop("gaps", imagegaps, arg.i, 0);
}

void reset_image(const Arg& arg) {
    layout::Module* m = layout::find("image");
    if (!m) return;

    m->props.erase("size");
    m->props.erase("gaps");
    m->props.erase("position");

    resize_client();
    draw_menu();
}

void toggle_regex(const Arg& arg) {
    regex = !regex;

    match();
    draw_menu();
}

void toggle_fuzzy_matching(const Arg& arg) {
    fuzzy = !fuzzy;

    match();
    draw_menu();
}

void set_lines(const Arg& arg) {
    if (!overridelines || (hideprompt && hideinput && hidemode && hidematchcount && hidecaps)) return;

    insert(nullptr, 0 - ctx.cursor);
    selecteditem = currentitem = matches;

    if (lines + arg.i >= minlines) {
        lines += arg.i;
    }

    if (lines < 0) {
        lines = 0;
    }

    if (lines == 0) {
        match();
    }


    layout::refresh_default();

    resize_client();
    calcoffsets();
    draw_menu();
}

void set_columns(const Arg& arg) {
    if (!overridecolumns || (hideprompt && hideinput && hidemode && hidematchcount && hidecaps)) return;

    columns += arg.i;

    if (columns < 1) {
        columns = 1;
    }

    if (lines == 0) {
        match();
    }

    resize_client();
    calcoffsets();
    draw_menu();
}

void set_x(const Arg& arg) {
    xpos += arg.i;

    resize_client();
    draw_menu();
}

void set_y(const Arg& arg) {
    ypos += arg.i;

    resize_client();
    draw_menu();
}

void set_w(const Arg& arg) {
    menuwidth += arg.i;

    resize_client();
    draw_menu();
}

void spawn(const Arg& arg) {
    if (!system(arg.c.c_str()))
        die("menuu: failed to execute command '%s'", arg.c.c_str());
    else
        exit(0);
}

void set_profile(const Arg& arg) {
#ifdef MENUU_WINDOWS
    const std::string profile_cmd = "where menuu_profile >NUL 2>&1 && menuu_profile --menuu-set-profile";
#else
    const std::string profile_cmd = "command -v menuu_profile > /dev/null && menuu_profile --menuu-set-profile";
#endif

    if (!system(profile_cmd.c_str())) {
        die("menuu: failed to run profile menu\n");
    } else {
        exit(0);
    }
}

void toggle_mode(const Arg& arg) {
    if (forceinsertmode) {
        return;
    }

    ctx.mode = !ctx.mode;

    if (!type) ctx.mode = 0;

    ctx.allow_input = !ctx.mode;

    strncpy(strings.mode_text, ctx.mode ? instext.c_str() : normtext.c_str(), 15);
    draw_menu();
}





void output_hover(const Arg& arg) {
    char *selection;

    if (printindex && mouseitem && arg.i) {
        fprintf(stdout, "%d\n", mouseitem->index);
        cleanup();
        exit(0);
    }

    selection = mouseitem->raw_text;

    for (int i = 0; i < sel_size; i++) {
        if (sel_index[i] != -1 && (!mouseitem || mouseitem->index != sel_index[i])) {
            puts(items[sel_index[i]].raw_text);
        }
    }

    if (!selection)
        return;

    puts(selection);
    savehistory(selection);

    cleanup();
    exit(0);
}

void select_hover(const Arg& arg) {
    if (selecteditem != mouseitem) {
        selecteditem = mouseitem;
    } else {
        selecteditem = mouseitem;
        output_hover(arg);

        return;
    }

    draw_menu();
}

void mark_hover(const Arg& arg) {
    if (!mark) return;
    if (mouseitem && is_selected(mouseitem->index)) {
        for (int i = 0; i < sel_size; i++) {
            if (sel_index[i] == mouseitem->index) {
                sel_index[i] = -1;
            }
        }
    } else {
        for (int i = 0; i < sel_size; i++) {
            if (sel_index[i] == -1) {
                sel_index[i] = mouseitem->index;
                return;
            }
        }

        sel_size++;
        sel_index = static_cast<int*>(realloc(sel_index, (sel_size + 1) * sizeof(int)));
        sel_index[sel_size - 1] = mouseitem->index;
    }

    draw_menu();
}

void screenshot(const Arg& arg) {
    std::string filename = screenshotfile;

    if (filename.find("%h") != std::string::npos) {
        const std::string home = menuu_home_dir();
        if (home.empty()) {
            throw std::runtime_error{"failed to get home directory"};
        }
        filename.replace(filename.find("%h"), 2, home);
    }

    const std::time_t now = std::time(nullptr);
    std::tm local{};
#ifdef MENUU_WINDOWS
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif

    if (filename.find("%d") != std::string::npos) {
        char date[32];
        std::strftime(date, sizeof(date), "%Y-%m-%d", &local);

        filename.replace(filename.find("%d"), 2, date);
    }
    if (filename.find("%t") != std::string::npos) {
        char time[32];
        std::strftime(time, sizeof(time), "%H_%M_%S", &local);

        filename.replace(filename.find("%t"), 2, time);
    }

    draw.save_screen(filename);
}




static void module_visibility(const Arg& arg, int action) {
    if (arg.c.empty()) return;

    bool found = false;
    if (action == 0) found = layout::set_visible(arg.c, false);
    else if (action == 1) found = layout::set_visible(arg.c, true);
    else found = layout::toggle(arg.c);

    if (!found) return;

    resize_client();
    draw_menu();
}

void toggle_module(const Arg& arg) { module_visibility(arg, 2); }
void show_module(const Arg& arg) { module_visibility(arg, 1); }
void hide_module(const Arg& arg) { module_visibility(arg, 0); }
