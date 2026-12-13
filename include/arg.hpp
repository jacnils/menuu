#pragma once

#include <string>




struct Arg {
    int i{};
    unsigned int ui{};
    float f{};
    const void *v{};
    std::string c{};
};





void move_up(const Arg& arg);
void move_down(const Arg& arg);
void move_left(const Arg& arg);
void move_right(const Arg& arg);
void move_end(const Arg& arg);
void move_start(const Arg& arg);
void move_next(const Arg& arg);
void move_prev(const Arg& arg);
void move_item(const Arg& arg);
void move_word(const Arg& arg);
void move_cursor(const Arg& arg);


void paste(const Arg& arg);
void restore_selection(const Arg& arg);
void clear(const Arg& arg);
void clear_and_insert(const Arg& arg);
void delete_word(const Arg& arg);
void backspace(const Arg& arg);
void complete(const Arg& arg);


void view_history(const Arg& arg);
void navigate_history(const Arg& arg);


void mark_item(const Arg& arg);
void select_item(const Arg& arg);


void set_image_size(const Arg& arg);
void reset_image(const Arg& arg);
void set_image_position(const Arg& arg);
void set_image_gaps(const Arg& arg);


void set_lines(const Arg& arg);
void set_columns(const Arg& arg);


void spawn(const Arg& arg);
void screenshot(const Arg& arg);
void toggle_mode(const Arg& arg);
void set_profile(const Arg& arg);
void set_line_height(const Arg& arg);
void set_x(const Arg& arg);
void set_y(const Arg& arg);
void set_w(const Arg& arg);
void quit(const Arg& arg);


void toggle_module(const Arg& arg);
void show_module(const Arg& arg);
void hide_module(const Arg& arg);
void toggle_regex(const Arg& arg);
void toggle_fuzzy_matching(const Arg& arg);


void select_hover(const Arg& arg);
void output_hover(const Arg& arg);
void mark_hover(const Arg& arg);
