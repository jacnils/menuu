#pragma once

#include <cstddef>
#include <cstdio>
#include <compat.hpp>
#include <macros.hpp>
#include <primitive.hpp>
#include <options.hpp>
#if X11
#include <x11/x11_libs.hpp>
#include <x11/key.hpp>
#include <x11/mouse.hpp>
#endif
#include <wl/wayland.hpp>
#ifdef MENUU_WINDOWS
#include <win/key.hpp>
#include <win/mouse.hpp>
#endif

struct item {
    char *raw_text{};
    char *text_without_sequences{};
    char *image{};
    item* left{}, *right{};
    bool high_priority{};
    int index{};
    double distance{};
};


inline bool any_images = false;

struct context {
    int item_height{};
    int win_width{};
    int win_height{};
    int vpadding{};
    int hpadding{};
    int lrpad{};

    bool mode{};
    int allow_input{};
    bool caps_state{};
    bool is_drawing{};

    int input_width{};
    int prompt_width{};
    int powerline_width{};

    int item_number{};
    int line_count{};
    bool list_changed{};

    int max_length{};
    int list_width{};

    std::size_t cursor{};

    bool initialized{false};
};

struct monitor {
    int output_width{};
    int output_height{};
    int output_xpos{};
    int output_ypos{};
};


struct strings {
    char mode_text[64];
    char input_text[BUFSIZ];
    char number_text[NUMBERSBUFSIZE];
    char caps_text[64];
};

#if X11
struct x11 {
    int numlockmask{};
    bool use_argb{};
    int depth{};
    std::string embed{};
    int screen{};
    Visual *visual{};
    Colormap cmap{};
};
#endif

inline context ctx{};
inline strings strings{};
inline monitor monitor{};
#if X11
inline x11 x11{};
#endif

inline item *items = nullptr;
inline item *history_items;
inline item *list_items;
inline item *matches;
inline item *matchend;

inline item *previousitem;
inline item *currentitem;
inline item *nextitem;
inline item *selecteditem;
inline item *mouseitem;

inline menuu::primitive::draw_manager draw{};

inline int hplength = 0;
inline char **hpitems = nullptr;

inline int theme_override = 0;
inline int binds_override = 0;
inline int protocol_override = 0;

inline int *sel_index = nullptr;
inline unsigned int sel_size = 0;
inline int itemn = 0;

#if RTL
inline bool isrtl = true;
#else
inline bool isrtl = false;
#endif

int is_selected(size_t index);
void calcoffsets();
void recalculatenumbers();
void insert(const char *str, ssize_t n);
void cleanup();
void resize_client();
void get_width();
void get_mh();
void set_mode();
void handle();
void appenditem(struct item *item, struct item **list, struct item **last);
int max_textw();
size_t nextrune(int inc);

char * cistrstr(const char *s, const char *sub);
inline int (*fstrncmp)(const char *, const char *, size_t) = strncasecmp;
inline char *(*fstrstr)(const char *, const char *) = cistrstr;

inline char **list;
inline size_t listsize;

#if X11
inline std::vector<Key> keys{
    { -1,      0,              XK_Return,    select_item,      {.i = +1 } },
    { -1,      Shift,          XK_Return,    select_item,      {0} },
    { -1,      Ctrl,           XK_Return,    mark_item,        {0} },
    { -1,      0,              XK_Tab,       complete,        {0} },
    { -1,      Ctrl,           XK_v,         paste,           {.i = 2  } },
    { -1,      0,              XK_BackSpace, backspace,       {0} },
    { -1,      Ctrl,           XK_BackSpace, delete_word,      {0} },
    { -1,      Ctrl|Shift,     XK_p,         set_profile,      {0} },
    { -1,      0,              XK_Print,     screenshot,      {0} },
    { -1,      Ctrl,           XK_equal,     set_image_size,      {.i = +10 } },
    { -1,      Ctrl,           XK_minus,     set_image_size,      {.i = -10 } },
    { -1,      0,              XK_Up,        move_up,          {0} },
    { -1,      0,              XK_Down,      move_down,        {0} },
    { -1,      0,              XK_Left,      move_left,        {0} },
    { -1,      0,              XK_Right,     move_right,       {0} },
    { -1,      Ctrl,           XK_u,         move_up,          {.i = 5  } },
    { -1,      Ctrl,           XK_d,         move_down,        {.i = 5  } },
    { -1,      Shift,          XK_h,         view_history,        {0} },
    { -1,      0,              XK_Escape,    quit,            {0} },
    { -1,      Ctrl,           XK_p,         navigate_history,      {.i = -1 } },
    { -1,      Ctrl,           XK_n,         navigate_history,      {.i = +1 } },
};
#endif
#if WAYLAND
inline std::vector<WlKey> wl_keys{
    { -1,      WL_None,              XKB_KEY_Return,    select_item,      {.i = +1 } },
    { -1,      WL_Shift,             XKB_KEY_Return,    select_item,      {0} },
    { -1,      WL_Ctrl,              XKB_KEY_Return,    mark_item,        {0} },
    { -1,      WL_None,              XKB_KEY_Tab,       complete,        {0} },
    { -1,      WL_Ctrl,              XKB_KEY_v,         paste,           {.i = 2  } },
    { -1,      WL_None,              XKB_KEY_BackSpace, backspace,       {0} },
    { -1,      WL_Ctrl,              XKB_KEY_BackSpace, delete_word,      {0} },
    { -1,      WL_CtrlShift,         XKB_KEY_p,         set_profile,      {0} },
    { -1,      WL_None,              XKB_KEY_Print,     screenshot,      {0} },
    { -1,      WL_Ctrl,              XKB_KEY_equal,     set_image_size,      {.i = +10 } },
    { -1,      WL_Ctrl,              XKB_KEY_minus,     set_image_size,      {.i = -10 } },
    { -1,      WL_None,              XKB_KEY_Up,        move_up,          {0} },
    { -1,      WL_None,              XKB_KEY_Down,      move_down,        {0} },
    { -1,      WL_None,              XKB_KEY_Left,      move_left,        {0} },
    { -1,      WL_None,              XKB_KEY_Right,     move_right,       {0} },
    { -1,      WL_Ctrl,              XKB_KEY_u,         move_up,          {.i = 5  } },
    { -1,      WL_Ctrl,              XKB_KEY_d,         move_down,        {.i = 5  } },
    { -1,      WL_Shift,             XKB_KEY_h,         view_history,        {0} },
    { -1,      WL_None,              XKB_KEY_Escape,    quit,            {0} },
    { -1,      WL_Ctrl,              XKB_KEY_p,         navigate_history,      {.i = -1 } },
    { -1,      WL_Ctrl,              XKB_KEY_n,         navigate_history,      {.i = +1 } },

};
#endif

#ifdef MENUU_WINDOWS
inline std::vector<WinKey> win_keys{
    { -1,      WIN_None,              WinK_Return,    select_item,      {.i = +1 } },
    { -1,      WIN_Shift,             WinK_Return,    select_item,      {0} },
    { -1,      WIN_Ctrl,              WinK_Return,    mark_item,        {0} },
    { -1,      WIN_None,              WinK_Tab,       complete,        {0} },
    { -1,      WIN_Ctrl,              'v',            paste,           {.i = 2  } },
    { -1,      WIN_None,              WinK_BackSpace, backspace,       {0} },
    { -1,      WIN_Ctrl,              WinK_BackSpace, delete_word,      {0} },
    { -1,      WIN_Ctrl|WIN_Shift,    'p',            set_profile,      {0} },
    { -1,      WIN_None,              WinK_Print,     screenshot,      {0} },
    { -1,      WIN_Ctrl,              '=',            set_image_size,      {.i = +10 } },
    { -1,      WIN_Ctrl,              '-',            set_image_size,      {.i = -10 } },
    { -1,      WIN_None,              WinK_Up,        move_up,          {0} },
    { -1,      WIN_None,              WinK_Down,      move_down,        {0} },
    { -1,      WIN_None,              WinK_Left,      move_left,        {0} },
    { -1,      WIN_None,              WinK_Right,     move_right,       {0} },
    { -1,      WIN_Ctrl,              'u',            move_up,          {.i = 5  } },
    { -1,      WIN_Ctrl,              'd',            move_down,        {.i = 5  } },
    { -1,      WIN_Shift,             'h',            view_history,        {0} },
    { -1,      WIN_None,              WinK_Escape,    quit,            {0} },
    { -1,      WIN_Ctrl,              'p',            navigate_history,      {.i = -1 } },
    { -1,      WIN_Ctrl,              'n',            navigate_history,      {.i = +1 } },
};

inline std::vector<WinMouse> win_buttons{
    { ClickType::ClickInput,           WinButtonType::LeftClick,         clear,        {0} },
    { ClickType::ClickPrompt,          WinButtonType::LeftClick,         clear,        {0} },
    { ClickType::ClickModeIndicator,   WinButtonType::LeftClick,         toggle_mode,  {0} },
    { ClickType::ClickMatchCounter,    WinButtonType::LeftClick,         view_history, {0} },
    { ClickType::ClickItem,            WinButtonType::LeftClick,         select_hover, {0} },
    { ClickType::ClickItem,            WinButtonType::RightClick,        mark_hover,   {0} },
    { ClickType::ClickNone,            WinButtonType::ScrollDown,        move_next,    {0} },
    { ClickType::ClickNone,            WinButtonType::ScrollUp,          move_prev,    {0} },
};
#endif

#if X11
inline std::vector<Mouse> buttons{
    { ClickType::ClickInput,           XButtonType::LeftClick,         clear,        {0} },
    { ClickType::ClickPrompt,          XButtonType::LeftClick,         clear,        {0} },
    { ClickType::ClickModeIndicator,   XButtonType::LeftClick,         toggle_mode,  {0} },
    { ClickType::ClickMatchCounter,    XButtonType::LeftClick,         view_history, {0} },
    { ClickType::ClickItem,            XButtonType::LeftClick,         select_hover, {0} },
    { ClickType::ClickItem,            XButtonType::RightClick,         mark_hover,   {0} },
    { ClickType::ClickNone,            XButtonType::ScrollDown,         move_next,    {0} },
    { ClickType::ClickNone,            XButtonType::ScrollUp,         move_prev,    {0} },
};
#endif

#if WAYLAND
inline std::vector<WlMouse> wl_buttons{
    { ClickType::ClickInput,           WlButtonType::LeftClick,         clear,        {0} },
    { ClickType::ClickPrompt,          WlButtonType::LeftClick,         clear,        {0} },
    { ClickType::ClickModeIndicator,   WlButtonType::LeftClick,         toggle_mode,   {0} },
    { ClickType::ClickMatchCounter,    WlButtonType::LeftClick,         view_history,     {0} },
    { ClickType::ClickItem,            WlButtonType::LeftClick,         select_hover,  {0} },
    { ClickType::ClickItem,            WlButtonType::RightClick,        mark_hover,    {0} },
    { ClickType::ClickNone,            WlButtonType::ScrollDown,         move_next,     {0} },
    { ClickType::ClickNone,            WlButtonType::ScrollUp,           move_prev,     {0} },
};
#endif

int is_selected(size_t index);
void appenditem(item *item, struct item **list, struct item **last);
void recalculatenumbers();
void calcoffsets();
int max_textw();
void cleanup();
char* cistrstr(const char *h, const char *n);
void insert(const char *str, ssize_t n);
size_t nextrune(int inc);
void resize_client();
void get_width();
void get_mh();
void set_mode();
void handle();
