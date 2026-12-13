

#pragma once

#include <primitive.hpp>

struct RectDrawProperty {
    menuu::primitive::draw_position pos{};
    menuu::primitive::draw_properties props{};
    std::string key{};
    int new_x{};
};

struct TextDrawProperty {
    menuu::primitive::draw_position pos{};
    int padding{};
    std::string input_text{};
    bool markup{};
    menuu::primitive::draw_properties props{};
    std::string key{};
    int new_x{};
};

void drawhighlights(struct item *item, int x, int y, int w, int p, char *itemtext);
char* get_text_n_sgr(struct item *item);
int drawitemtext(struct item *item, int x, int y, int w);

struct Powerline {
    bool enabled{false};
    int style{2};
    bool right_edge{false};
    std::string outside{};
    int outside_alpha{255};
};

void draw_powerline(int x, int y, int w, int h, const Powerline& pl, const std::string& color, int alpha);
int item_icon_width();

int drawprompt(int x, int y, int w, const Powerline& pl);
int drawinput(int x, int y, int w);
int drawlarrow(int x, int y, int w);
int drawrarrow(int x, int y, int w);
int drawnumber(int x, int y, int w, const Powerline& pl);
int drawmode(int x, int y, int w, const Powerline& pl);
int draw_caps_indicator(int x, int y, int w, const Powerline& pl);
void draw_menu();



void redraw_all();
void draw_menu_layer();
