#pragma once

#include <string>
#include <filesystem>
#include <compat.hpp>


inline std::string window_class        = "menuu";
#ifdef MENUU_WINDOWS
inline int protocol                    = 2;
#else
inline int protocol                    = 1;
#endif
inline bool fast                       = false;
inline bool xresources                 = true;
inline bool loadconfig                  = true;
inline int mon                         = -1;
inline bool managed                     = false;
inline bool grabkeyboard                = true;


inline int scrolldistance              = 512;


inline std::string configfile                = {};


inline bool alpha                       = true;
inline int menuposition                = 2;
inline int menupaddingv                = 0;
inline int menupaddingh                = 0;
inline int menuwidth                   = 0;
inline int menumarginv                 = 0;
inline int menumarginh                 = 0;
inline int centerwidth                 = 1000;
inline double inputwidth               = 0.3;
inline int xpos                        = 0;
inline int ypos                        = 0;


inline bool powerlineprompt             = true;
inline bool powerlinecount              = true;
inline bool powerlinemode               = true;
inline bool powerlinecaps               = true;
inline bool powerlineitems              = true;
inline int promptpwlstyle              = 2;
inline int matchcountpwlstyle          = 2;
inline int modepwlstyle                = 2;
inline int capspwlstyle                = 2;
inline int itempwlstyle                = 2;


inline bool dockproperty                = true;


inline int imagewidth                  = 200;
inline int imageheight                 = 200;
inline bool imageresize                 = true;
inline int imagegaps                   = 0;
inline int imageposition               = 0;
inline bool displayimage               = true;
inline std::string cachedir            = "default";


inline bool displayicons               = false;


inline std::string screenshotfile            = "%h/Screenshots/menuu-%d-%t.png";


inline int mode                        = 0;
inline bool forceinsertmode             = true;
inline std::string normtext                  = "Normal";
inline std::string instext                   = "Insert";
inline std::string regextext                 = "Regex";
inline std::string capslockontext            = "Caps Lock";
inline std::string capslockofftext           = {};


inline int borderwidth                 = 0;


#ifdef MENUU_WINDOWS
inline std::string font                     = "Consolas 10";
#else
inline std::string font                     = "Noto Sans Mono 10";
#endif
inline int textpadding                 = 0;
inline int normitempadding             = 0;
inline int selitempadding              = 0;
inline int priitempadding              = 0;


inline std::string leftarrow                 = "<";
inline std::string rightarrow                = ">";
inline std::string password                  = "*";
inline std::string prompt                    = {};
inline std::string input                     = {};
inline std::string pretext                   = {};


inline bool type                        = true;
inline bool passwd                      = false;
inline bool sortmatches                 = true;
inline bool casesensitive               = false;
inline bool mark                        = true;
inline int preselected                 = 0;
inline bool fuzzy                       = true;
inline bool regex                       = false;
inline std::string listfile                  = {};


inline int itemposition                = 0;
inline int lineheight                  = 1;
inline int lines                       = 0;
inline int columns                     = 10;
inline bool overridelines               = true;
inline bool overridecolumns             = true;
inline int minlines                    = 0;


inline std::string histfile                  = {};
inline int maxhist                     = 64;
inline bool histdup                     = false;


inline bool indentitems                 = false;


inline int caretwidth                  = 0;
inline int caretheight                 = 0;
inline int caretpadding                = 0;


inline std::string layout_spec          = "";



inline bool itemicons = false;
inline bool hideinput                   = false;
inline bool hidepretext                 = false;
inline bool hidelarrow                  = false;
inline bool hiderarrow                  = false;
inline bool hideitem                    = false;
inline bool hideprompt                  = false;
inline bool hidecaps                    = false;
inline bool hidepowerline               = false;
inline bool hidecaret                   = false;
inline bool hidehighlight               = false;
inline bool hidematchcount              = false;
inline bool hidemode                    = false;
inline bool hideimage                   = false;




inline std::string col_itemnormfg           = "#bbbbbb";
inline std::string col_itemnormbg           = "#110f1f";
inline std::string col_itemnormfg2          = "#bbbbbb";
inline std::string col_itemnormbg2          = "#110f1f";
inline std::string col_itemselfg            = "#110f1f";
inline std::string col_itemselbg            = "#8e93c2";
inline std::string col_itemselfg2           = "#110f1f";
inline std::string col_itemselbg2           = "#8e93c2";
inline std::string col_itemmarkedfg         = "#110f1f";
inline std::string col_itemmarkedbg         = "#8e93c2";
inline std::string col_itemnormprifg        = "#bbbbbb";
inline std::string col_itemnormpribg        = "#110f1f";
inline std::string col_itemselprifg         = "#110f1f";
inline std::string col_itemselpribg         = "#8e93c2";


inline std::string col_inputfg              = "#eeeeee";
inline std::string col_inputbg              = "#110f1f";


inline std::string col_pretextfg            = "#999888";
inline std::string col_pretextbg            = "#110f1f";


inline std::string col_menu                 = "#110f1f";


inline std::string col_promptfg             = "#110f1f";
inline std::string col_promptbg             = "#c66e5b";


inline std::string col_larrowfg             = "#bbbbbb";
inline std::string col_rarrowfg             = "#bbbbbb";
inline std::string col_larrowbg             = "#110f1f";
inline std::string col_rarrowbg             = "#110f1f";


inline std::string col_hlnormfg             = "#ffffff";
inline std::string col_hlnormbg             = "#000000";


inline std::string col_hlselfg              = "#ffffff";
inline std::string col_hlselbg              = "#000000";


inline std::string col_numfg                = "#110f1f";
inline std::string col_numbg                = "#eba62a";


inline std::string col_border               = "#8e93c2";


inline std::string col_caretfg              = "#ffffff";
inline std::string col_caretbg              = "#110f1f";


inline std::string col_modefg               = "#110f1f";
inline std::string col_modebg               = "#92c94b";


inline std::string col_capsfg               = "#110f1f";
inline std::string col_capsbg               = "#f8d3e6";


inline std::string col_sgr0                 = "#20201d";
inline std::string col_sgr1                 = "#d73737";
inline std::string col_sgr2                 = "#60ac39";
inline std::string col_sgr3                 = "#cfb017";
inline std::string col_sgr4                 = "#6684e1";
inline std::string col_sgr5                 = "#b854d4";
inline std::string col_sgr6                 = "#1fad83";
inline std::string col_sgr7                 = "#a6a28c";
inline std::string col_sgr8                 = "#7d7a68";
inline std::string col_sgr9                 = "#d73737";
inline std::string col_sgr10                = "#60ac39";
inline std::string col_sgr11                = "#cfb017";
inline std::string col_sgr12                = "#6684e1";
inline std::string col_sgr13                = "#b854d4";
inline std::string col_sgr14                = "#1fad83";
inline std::string col_sgr15                = "#fefbec";


inline int alpha_itemnormfg            = 255;
inline int alpha_itemnormbg            = 222;
inline int alpha_itemnormfg2           = 255;
inline int alpha_itemnormbg2           = 222;
inline int alpha_itemselfg             = 255;
inline int alpha_itemselbg             = 222;
inline int alpha_itemselfg2            = 255;
inline int alpha_itemselbg2            = 222;
inline int alpha_itemmarkedfg          = 255;
inline int alpha_itemmarkedbg          = 222;
inline int alpha_itemnormprifg         = 255;
inline int alpha_itemnormpribg         = 222;
inline int alpha_itemselprifg          = 255;
inline int alpha_itemselpribg          = 222;
inline int alpha_inputfg               = 255;
inline int alpha_inputbg               = 222;
inline int alpha_pretextfg             = 255;
inline int alpha_pretextbg             = 222;
inline int alpha_menu                  = 222;
inline int alpha_promptfg              = 255;
inline int alpha_promptbg              = 222;
inline int alpha_larrowfg              = 255;
inline int alpha_larrowbg              = 222;
inline int alpha_rarrowfg              = 255;
inline int alpha_rarrowbg              = 222;
inline int alpha_hlnormfg              = 255;
inline int alpha_hlnormbg              = 222;
inline int alpha_hlselfg               = 255;
inline int alpha_hlselbg               = 222;
inline int alpha_numfg                 = 255;
inline int alpha_numbg                 = 222;
inline int alpha_border                = 255;
inline int alpha_caretfg               = 255;
inline int alpha_caretbg               = 222;
inline int alpha_modefg                = 255;
inline int alpha_modebg                = 222;
inline int alpha_capsfg                = 255;
inline int alpha_capsbg                = 222;


inline bool pango_item                  = true;
inline bool pango_prompt                = true;
inline bool pango_caps                  = true;
inline bool pango_input                 = true;
inline bool pango_pretext               = true;
inline bool pango_leftarrow             = false;
inline bool pango_rightarrow            = false;
inline bool pango_numbers               = false;
inline bool pango_mode                  = false;
inline bool pango_password              = false;


inline bool printindex                  = false;
inline bool requirematch                = false;
inline bool incremental                 = false;
inline bool coloritems                  = true;
inline bool sgr                         = true;
inline std::string worddelimiters            = " /?\"&[]";
