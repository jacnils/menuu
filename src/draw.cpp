#include <draw.hpp>
#include <menuu.hpp>
#include <primitive.hpp>
#include <x11/init.hpp>
#include <match.hpp>
#include <stream.hpp>
#include <rtl.hpp>
#include <schemes.hpp>
#include <coalesce.hpp>
#include <layout.hpp>
#include <image.hpp>
#include <layout/modules.hpp>
#include <algorithm>
#ifdef MENUU_WINDOWS
#include <win/init.hpp>
#else
#include <unistd.h>
#endif
#include <iomanip>
#include <algorithm>
#include <atomic>

void drawhighlights(item *item, int x, int y, int w, int p, char *itemtext) {
	char restorechar, text[sizeof strings.input_text], *highlight,  *ctext;
	int indent, highlightlen;

    if ((columns > 5 && lines > 1) || (!(strlen(itemtext) && strlen(strings.input_text))) || strstr(itemtext, "</") || is_selected(item->index)) {
        return;
    }

	strcpy(text, strings.input_text);

	for (ctext = text; ctext; ctext = nullptr) {
		highlight = fstrstr(itemtext, ctext);

		while (highlight) {
			highlightlen = highlight - itemtext;
			restorechar = *highlight;

			itemtext[highlightlen] = '\0';

			indent = TEXTW(itemtext);
			itemtext[highlightlen] = restorechar;

			restorechar = highlight[strlen(ctext)];
			highlight[strlen(ctext)] = '\0';

			if (indent - (ctx.lrpad / 2) - 1 < w) {
			    draw.draw_text({
			        .x = x + indent - (ctx.lrpad / 2) - 1,
			        .y = y,
			        .w = static_cast<int>(MIN(w - indent, TEXTW(highlight) - ctx.lrpad)),
			        .h = ctx.item_height,
			    }, 0, highlight, false, {
			        .foreground = item == selecteditem ? col_hlselfg : col_hlnormfg,
			        .background = item == selecteditem ? col_hlselbg : col_hlnormbg,
			        .foreground_alpha = item == selecteditem ? alpha_hlselfg : alpha_hlnormfg,
			        .background_alpha = item == selecteditem ? alpha_hlselbg : alpha_hlnormbg,
			    });
            }

			highlight[strlen(ctext)] = restorechar;

			if (strlen(highlight) - strlen(ctext) < strlen(ctext))
				break;

			highlight = fstrstr(highlight + strlen(ctext), ctext);
		}
	}
}

char* get_text_n_sgr(item *item) {
    char buffer[MAXITEMLENGTH];
    int character, escape;

    char *sgrtext = static_cast<char*>(malloc(sizeof(buffer)));
    sgrtext[0] = '\0';

    for (character = 0, escape = 0; item->raw_text[escape]; escape++) {
        if (item->raw_text[escape] == '' && item->raw_text[escape + 1] == '[') {
            size_t colindex = strspn(item->raw_text + escape + 2, "0123456789;");
            if (item->raw_text[escape + colindex + 2] == 'm' && sgr) {
                buffer[character] = '\0';

                strcat(sgrtext, buffer);

                escape += colindex + 2;
                character = 0;

                continue;
            }
        }

        buffer[character++] = item->raw_text[escape];
    }

    buffer[character] = '\0';
    strcat(sgrtext, buffer);

    return sgrtext;
}

int item_icon_width() {
    if (!itemicons || !any_images) return 0;

    return std::max(0, ctx.item_height - ctx.lrpad / 2);
}

int drawitemtext(item *item, int x, int y, int w) {
    char buffer[MAXITEMLENGTH];
    int character, escape;
    int leftpadding = ctx.lrpad / 2;
    int fg = 7;
    int bg = 0;
    int bgfg = 0;
    int ignore = 0;
    int priitem = 0;
    char *bgcol;
    char *fgcol;
    char *obgcol;
    char *ofgcol;
    int bga;
    int fga;
    int obga;
    int ofga;

    int ox;
    int oy;
    int ow;

    int oleftpadding;


    if (item == selecteditem) {
        if (itemn) {
            bgcol = strdup(col_itemselbg2.c_str());
            fgcol = strdup(col_itemselfg2.c_str());
            bga = alpha_itemselbg2;
            fga = alpha_itemselfg2;
        } else {
            bgcol = strdup(col_itemselbg.c_str());
            fgcol = strdup(col_itemselfg.c_str());
            bga = alpha_itemselbg;
            fga = alpha_itemselfg;
        }

        if (item->high_priority) {
            priitem = 1;
            bgcol = strdup(col_itemselpribg.c_str());
            fgcol = strdup(col_itemselprifg.c_str());

            fga = alpha_itemselprifg;
            bga = alpha_itemselpribg;
        }
    } else {
        if (itemn) {
            bgcol = strdup(col_itemnormbg2.c_str());
            fgcol = strdup(col_itemnormfg2.c_str());
            fga = alpha_itemnormfg2;
            bga = alpha_itemnormbg2;
        } else {
            bgcol = strdup(col_itemnormbg.c_str());
            fgcol = strdup(col_itemnormfg.c_str());
            fga = alpha_itemnormfg;
            bga = alpha_itemnormbg;
        }

        if (item->high_priority) {
            priitem = 1;
            bgcol = strdup(col_itemnormpribg.c_str());
            fgcol = strdup(col_itemnormprifg.c_str());
            fga = alpha_itemnormprifg;
            bga = alpha_itemnormpribg;
        }
    }

    if (is_selected(item->index)) {
        bgcol = strdup(col_itemmarkedbg.c_str());
        fgcol = strdup(col_itemmarkedfg.c_str());
        fga = alpha_itemmarkedfg;
        bga = alpha_itemmarkedbg;
    }


    if ((!priitem) && lines) {
        leftpadding += selitempadding;
    } else if (priitem && lines) {
        leftpadding += priitempadding;
    } else if (lines) {
        leftpadding += normitempadding;
    }


    if (!coloritems) {
        bgcol = itemn ? strdup(col_itemnormbg2.c_str()) : strdup(col_itemnormbg.c_str());
        fgcol = itemn ? strdup(col_itemnormfg2.c_str()) : strdup(col_itemnormfg.c_str());
        bga = itemn ? alpha_itemnormbg2 : alpha_itemnormbg;
        fga = itemn ? alpha_itemnormfg2 : alpha_itemnormfg;
    }

    ofga = fga;
    obga = bga;
    ofgcol = fgcol;
    obgcol = bgcol;
    oleftpadding = leftpadding;

    if (!hidepowerline && powerlineitems) {
        if (itempwlstyle == 2) {

            draw.draw_circle({
                .x = x - ctx.powerline_width,
                .y = y,
                .w = ctx.powerline_width,
                .h = ctx.item_height,
            }, 0, {
                .prev = col_menu,
                .next = bgcol,
                .prev_alpha = alpha_menu,
                .next_alpha = bga,
            });
        } else {

            draw.draw_arrow({
                .x = x - ctx.powerline_width,
                .y = y,
                .w = ctx.powerline_width,
                .h = ctx.item_height,
            }, 0, itempwlstyle, {
                .prev = col_menu,
                .next = bgcol,
                .prev_alpha = alpha_menu,
                .next_alpha = bga,
            });
        }
    }



    if (const int icon_w = item_icon_width()) {
        const int size = icon_w;

        draw.draw_rect({
            .x = x,
            .y = y,
            .w = w,
            .h = ctx.item_height,
        }, {
            .foreground = fgcol,
            .background = bgcol,
            .foreground_alpha = fga,
            .background_alpha = bga,
            .invert = 1,
            .filled = 1,
        });

        if (item->image) {
            if (const auto bmp = get_bitmap(item->image, size, size)) {

                draw.draw_image(const_cast<std::uint32_t*>(bmp->pixels.data()), {
                    .x = x + (size - bmp->w) / 2,
                    .y = y + ctx.lrpad / 4 + (size - bmp->h) / 2,
                    .w = bmp->w,
                    .h = bmp->h,
                }, true);
            }
        }

        x += icon_w;
        w -= icon_w;
    }

    ox = x;
    oy = y;
    ow = w;


    for (character = 0, escape = 0; item->raw_text[escape]; escape++) {
        if (item->raw_text[escape] == '' && item->raw_text[escape + 1] == '[') {
            size_t colindex = strspn(item->raw_text + escape + 2, "0123456789;");
            if (item->raw_text[escape + colindex + 2] == 'm' && sgr) {
                buffer[character] = '\0';

                apply_fribidi(buffer);

                draw.draw_text({
                    .x = x,
                    .y = y,
                    .w = static_cast<int>(w),
                    .h = ctx.item_height,
                }, leftpadding, buffer, pango_item ? true : false, {
                    .foreground = fgcol,
                    .background = bgcol,
                    .foreground_alpha = fga,
                    .background_alpha = bga,
                    .filled = true,
                });

                x += MIN(w, TEXTW(buffer) - ctx.lrpad + leftpadding);
                w -= MIN(w, TEXTW(buffer) - ctx.lrpad + leftpadding);

                leftpadding = 0;

                char *c_character = item->raw_text + escape + 1;


                while (*c_character != 'm') {
                    unsigned nextchar = strtoul(c_character + 1, &c_character, 10);
                    if (ignore)
                        continue;
                    if (bgfg) {
                        if (bgfg < 4 && nextchar == 5) {
                            bgfg <<= 1;
                            continue;
                        }
                        if (bgfg == 4) {
                            fgcol = strdup(textcolors[fg = nextchar].c_str());
                        } else if (bgfg == 6) {
                            bgcol = strdup(textcolors[bg = nextchar].c_str());
                        }

                        ignore = 1;
                        continue;
                    }

                    if (nextchar == 1) {
                        fg |= 8;
                        fgcol = strdup(textcolors[fg].c_str());
                    } else if (nextchar == 22) {
                        fg &= ~8;
                        fgcol = strdup(textcolors[fg].c_str());
                    } else if (nextchar == 38) {
                        int r, g, b, c;

                        c = strtoul(c_character + 1, nullptr, 10);

                        if (c == 5) {
                            bgfg = 2;
                            continue;
                        }

                        strtoul(c_character + 1, &c_character, 10);

                        r = strtoul(c_character + 1, &c_character, 10);
                        g = strtoul(c_character + 1, &c_character, 10);
                        b = strtoul(c_character + 1, &c_character, 10);

                        fgcol = static_cast<char*>(malloc(8 * sizeof(char)));
                        snprintf(fgcol, 8, "#%02X%02X%02X", r, g, b);
                    } else if (nextchar == 39) {
                        fga = ofga;
                        fgcol = ofgcol;
                    } else if (nextchar >= 30 && nextchar <= 37) {
                        fg = nextchar % 10 | (fg & 8);
                        fgcol = strdup(textcolors[fg].c_str());
                    } else if (nextchar >= 40 && nextchar <= 47) {
                        bg = nextchar % 10;
                        bgcol = strdup(textcolors[bg].c_str());
                    } else if (nextchar >= 90 && nextchar <= 97) {
                        fg = (nextchar - 60) % 10 | (fg & 8);
                        fgcol = strdup(textcolors[fg].c_str());
                    } else if (nextchar >= 100 && nextchar <= 107) {
                        bg = (nextchar - 60) % 10;
                        bgcol = strdup(textcolors[bg].c_str());
                    } else if (nextchar == 48) {
                        int r, g, b, c;

                        c = strtoul(c_character + 1, nullptr, 10);

                        if (c == 5) {
                            bgfg = 3;
                            continue;
                        }

                        strtoul(c_character + 1, &c_character, 10);

                        r = strtoul(c_character + 1, &c_character, 10);
                        g = strtoul(c_character + 1, &c_character, 10);
                        b = strtoul(c_character + 1, &c_character, 10);

                        bgcol = static_cast<char*>(malloc(8 * sizeof(char)));
                        snprintf(bgcol, 8, "#%02X%02X%02X", r, g, b);
                    } else if (nextchar == 49) {
                        bga = obga;
                        bgcol = obgcol;
                    } else if (nextchar == 0) {
                        fgcol = ofgcol;
                        bgcol = obgcol;
                        fga = ofga;
                        bga = obga;
                    }
                }

                escape += colindex + 2;
                character = 0;

                continue;
            }
        }

        buffer[character++] = item->raw_text[escape];
    }

    buffer[character] = '\0';


    apply_fribidi(buffer);
    int ret = draw.draw_text({
        .x = x,
        .y = y,
        .w = w,
        .h = ctx.item_height,
    }, leftpadding, buffer, pango_item ? true : false, {
        .foreground = fgcol,
        .background = bgcol,
        .foreground_alpha = fga,
        .background_alpha = bga,
        .filled = true,
    });

    if (!hidehighlight)
        drawhighlights(item, ox, oy, ow, oleftpadding, item->text_without_sequences);

    if (!hidepowerline && powerlineitems) {
        if (itempwlstyle == 2) {
            draw.draw_circle({
                .x = ret,
                .y = y,
                .w = ctx.powerline_width,
                .h = ctx.item_height,
            }, 1, {
                .prev = col_menu,
                .next = obgcol,
                .prev_alpha = alpha_menu,
                .next_alpha = obga,
            });
        } else {
            draw.draw_arrow({
                .x = ret,
                .y = y,
                .w = ctx.powerline_width,
                .h = ctx.item_height,
            }, 1, itempwlstyle, {
                .prev = col_menu,
                .next = obgcol,
                .prev_alpha = alpha_menu,
                .next_alpha = obga,
            });
        }
    }

    if (fgcol) free(fgcol);
    if (bgcol) free(bgcol);

    return ret;
}

void draw_powerline(int x, int y, int w, int h, const Powerline& pl, const std::string& color, int alpha) {
    if (!pl.enabled || w <= 0) return;


    const int direction = pl.right_edge ? 1 : 0;

    if (pl.style == 2) {
        draw.draw_circle({.x = x, .y = y, .w = w, .h = h}, direction, {
            .prev = pl.outside,
            .next = color,
            .prev_alpha = pl.outside_alpha,
            .next_alpha = alpha,
        });
    } else {
        draw.draw_arrow({.x = x, .y = y, .w = w, .h = h}, direction, pl.style, {
            .prev = pl.outside,
            .next = color,
            .prev_alpha = pl.outside_alpha,
            .next_alpha = alpha,
        });
    }
}

int drawprompt(int x, int y, int w, const Powerline& pl) {
    if (prompt.empty() || hideprompt) return x;

    const int plw = pl.enabled ? ctx.powerline_width : 0;


    if (pl.enabled && !pl.right_edge) {
        draw_powerline(x, y, plw, ctx.item_height, pl, col_promptbg, alpha_promptbg);
        x += plw;
    }

    x = draw.draw_text({
        .x = x,
        .y = y,
        .w = w,
        .h = ctx.item_height,
    }, ctx.lrpad / 2, prompt, pango_prompt, {
        .foreground = col_promptfg,
        .background = col_promptbg,
        .foreground_alpha = alpha_promptfg,
        .background_alpha = alpha_promptbg,
    });

    if (pl.enabled && pl.right_edge) {
        draw_powerline(x, y, plw, ctx.item_height, pl, col_promptbg, alpha_promptbg);
        x += plw;
    }

    return x;
}

int drawinput(int x, int y, int w) {
    std::string censort;
    unsigned int curpos = 0;
    int fh = caretheight;
    int fw = MAX(2, caretwidth);
    int fp = caretpadding;

    if (fh > ctx.item_height) {
        fh = ctx.item_height;
    } else if (!fh) {
        fh = ctx.item_height - ctx.lrpad / 4;
    }

    if (passwd && !hideinput) {
        for (int i = 0; i < strlen(strings.input_text); i++) {
            censort += password;
        }

        apply_fribidi(censort);

        draw.draw_text({
            .x = x,
            .y = y,
            .w = w,
            .h = ctx.item_height,
        }, ctx.lrpad / 2, censort, pango_password, {
            .foreground = col_inputfg,
            .background = col_inputbg,
            .foreground_alpha = alpha_inputfg,
            .background_alpha = alpha_inputbg,
        });

        curpos = TEXTW(censort) - TEXTW(&strings.input_text[ctx.cursor]);
    } else if (!passwd) {
        if (strlen(strings.input_text) && !hideinput) {
            char ptext[BUFSIZ];
            char *p;

            memcpy(ptext, strings.input_text, BUFSIZ);

            p = ptext;

            while (TEXTW(p) > ctx.max_length) {
                p++;
            }

            memmove(ptext, p, strlen(p) + 1);

            apply_fribidi(ptext);

            draw.draw_text({
                .x = x,
                .y = y,
                .w = w,
                .h = ctx.item_height,
            }, ctx.lrpad / 2, ptext, pango_input, {
                .foreground = col_inputfg,
                .background = col_inputbg,
                .foreground_alpha = alpha_inputfg,
                .background_alpha = alpha_inputbg,
            });

            curpos = TEXTW(ptext) - TEXTW(&ptext[ctx.cursor]);
        } else if (!pretext.empty()) {
            if (hidepretext) {
                pretext = "";
            }

            apply_fribidi(pretext);

            draw.draw_text({
                .x = x + fw,
                .y = y,
                .w = w,
                .h = ctx.item_height,
            }, ctx.lrpad / 2, pretext, pango_pretext, {
                .foreground = col_pretextfg,
                .background = col_pretextbg,
                .foreground_alpha = alpha_pretextfg,
                .background_alpha = alpha_pretextbg,
            });
        }
    }

    if ((curpos += ctx.lrpad / 2 - 1) < w && !hidecaret && !hideinput) {
        curpos += fp;

        draw.draw_rect({
            .x = static_cast<int>(x + curpos),
            .y = 2 + (ctx.item_height - fh) / 2 + y,
            .w = fw,
            .h = fh - 4,
        }, {
            .foreground = col_caretfg,
            .background = col_caretbg,
            .foreground_alpha = alpha_caretfg,
            .background_alpha = alpha_caretbg,
            .filled = true,
        });
    }

    return x;
}

int drawlarrow(int x, int y, int w) {
    if (hidelarrow) return x;

    if (currentitem->left) {

        draw.draw_text({
            .x = x,
            .y = y,
            .w = w,
            .h = ctx.item_height,
        }, ctx.lrpad / 2, leftarrow, pango_leftarrow, {
            .foreground = col_larrowfg,
            .background = col_larrowbg,
            .foreground_alpha = alpha_larrowfg,
            .background_alpha = alpha_larrowbg,
        });
        x += w;
    }

    return x;
}

int drawrarrow(int x, int y, int w) {
    if (hiderarrow) return x;

    if (nextitem) {

        draw.draw_text({
            .x = x,
            .y = y,
            .w = w,
            .h = ctx.item_height,
        }, ctx.lrpad / 2, rightarrow, pango_rightarrow, {
            .foreground = col_rarrowfg,
            .background = col_rarrowbg,
            .foreground_alpha = alpha_rarrowfg,
            .background_alpha = alpha_rarrowbg,
        });
        x += w;
    }

    return x;
}


static int draw_indicator(int x, int y, int w, const char* text, bool markup,
        const std::string& fg, const std::string& bg, int fg_alpha, int bg_alpha, const Powerline& pl) {

    const int pad = (pl.enabled && !pl.right_edge) ? ctx.powerline_width / 2 : 0;

    draw.draw_text({
        .x = x,
        .y = y,
        .w = w,
        .h = ctx.item_height,
    }, ctx.lrpad / 2 + pad, text, markup, {
        .foreground = fg,
        .background = bg,
        .foreground_alpha = fg_alpha,
        .background_alpha = bg_alpha,
    });

    if (pl.enabled) {
        draw_powerline(pl.right_edge ? x + w - ctx.powerline_width : x, y, ctx.powerline_width, ctx.item_height, pl, bg, bg_alpha);
        x += ctx.powerline_width;
    }

    return x;
}

int drawnumber(int x, int y, int w, const Powerline& pl) {
    if (hidematchcount) return x;
    return draw_indicator(x, y, w, strings.number_text, pango_numbers, col_numfg, col_numbg, alpha_numfg, alpha_numbg, pl);
}

int drawmode(int x, int y, int w, const Powerline& pl) {
    if (hidemode) return x;
    return draw_indicator(x, y, w, strings.mode_text, pango_mode, col_modefg, col_modebg, alpha_modefg, alpha_modebg, pl);
}

int draw_caps_indicator(int x, int y, int w, const Powerline& pl) {
    if (!w || hidecaps) return x;
    return draw_indicator(x, y, w, strings.caps_text, pango_caps, col_capsfg, col_capsbg, alpha_capsfg, alpha_capsbg, pl);
}

static Coalescer drawing;

static void draw_menu_once() {
    ctx.initialized = true;
    ctx.is_drawing = true;
#ifdef MENUU_WINDOWS
    if (!listfile.empty()) {
        read_stdin();

        if (ctx.list_changed) {
            match();

            for (int i = 0; i < ctx.item_number; i++) {
                if (selecteditem && selecteditem->right && (selecteditem = selecteditem->right) == nextitem) {
                    currentitem = nextitem;
                }
            }
        }
    }

    draw_menu_layer();

    present_win();
#elif WAYLAND
    if (protocol) {
        if (!listfile.empty()) {
            read_stdin();

            if (ctx.list_changed) {
                resize_client();
                match();

                for (int i = 0; i < ctx.item_number; i++) {
                    if (selecteditem && selecteditem->right && (selecteditem = selecteditem->right) == nextitem) {
                        currentitem = nextitem;
                    }
                }
            }
        }

        draw_menu_layer();

        commit_drawable(&state);
    } else {
#endif
#if X11
        if (!listfile.empty()) {
            read_stdin();

            if (ctx.list_changed) {
                match();

                for (int i = 0; i < ctx.item_number; i++) {
                    if (selecteditem && selecteditem->right && (selecteditem = selecteditem->right) == nextitem) {
                        currentitem = nextitem;
                    }
                }
            }
        }

        draw_menu_layer();

        draw.map(win);
#endif
#if WAYLAND
    }
#endif

    ctx.is_drawing = false;
}




void draw_menu() {
    drawing.request(draw_menu_once);
}

void redraw_all() {
    if (!ctx.initialized) return;


    if (layout::preferred_height() + 2 * menumarginv != ctx.win_height) {
        resize_client();
    }

    draw_menu();
}

void draw_menu_layer() {

    layout::sync_flags();

    ctx.powerline_width = hidepowerline ? 0 : draw.get_font_manager().get_height() / 2 + 1;

    sp_strncpy(strings.mode_text, ctx.mode ? instext.c_str() : normtext.c_str(), sizeof(strings.mode_text));

    if (regex && !regextext.empty() && ctx.mode) {
        sp_strncpy(strings.mode_text, regextext.c_str(), sizeof(strings.mode_text));
    }


    draw.draw_rect({
        .x = 0,
        .y = 0,
        .w = ctx.win_width,
        .h = ctx.win_height,
    }, {
        .foreground = col_menu,
        .background = col_menu,
        .foreground_alpha = alpha_menu,
        .background_alpha = alpha_menu,
        .filled = true,
    });

    if (!hidematchcount) {
        recalculatenumbers();
    }

    get_mh();


    const int drawable_w = ctx.win_width - 2 * ctx.hpadding - 2 * borderwidth;

    layout::arrange({
        menumarginh,
        menumarginv,
        std::max(0, drawable_w - 2 * menumarginh),
        std::max(0, ctx.win_height - 2 * menumarginv),
    });

    layout::draw();
}

