



#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <compat.hpp>
#ifndef MENUU_WINDOWS
#include <unistd.h>
#endif
#include <history.hpp>
#include <macros.hpp>
#include <menuu.hpp>
#include <primitive.hpp>
#include <options.hpp>
#include <draw.hpp>
#include <wl/wayland.hpp>
#include <wl/init.hpp>
#include <win/init.hpp>
#include <layout.hpp>
#include <layout/modules.hpp>
#include <argv.hpp>
#include <stream.hpp>
#include <schemes.hpp>
#include <x11/init.hpp>
#include <x11/event.hpp>
#include <x11/client.hpp>
#include <functions.hpp>
#include <match.hpp>
#include <cctype>
#include <filesystem>

int is_selected(size_t index) {
    for (int i = 0; i < sel_size; i++) {
        if (sel_index[i] == index) {
            return 1;
        }
    }

    return 0;
}

void appenditem(struct item *item, struct item **list, struct item **last) {
    if (*last)
        (*last)->right = item;
    else
        *list = item;

    item->left = *last;
    item->right = NULL;
    *last = item;
}

void recalculatenumbers() {
    unsigned int numer = 0, denom = 0, selected = 0;
    struct item *item;

    if (matchend) {
        numer++;

        for (item = matchend; item && item->left; item = item->left)
            numer++;
    }

    for (item = items; item && item->raw_text; item++) {
        denom++;
    }

    for (int i = 0; i < sel_size; i++) {
        if (sel_index[i] == -1) {
            break;
        }

        selected++;
    }

    if (selected) {
        snprintf(strings.number_text, NUMBERSBUFSIZE, "%d/%d/%d", numer, denom, selected);
    } else {
        snprintf(strings.number_text, NUMBERSBUFSIZE, "%d/%d", numer, denom);
    }
}

void calcoffsets() {
    int i, offset;
    int larroww = 0;
    int rarroww = 0;

    if (!hidelarrow) larroww = pango_leftarrow ? TEXTWM(leftarrow) : TEXTW(leftarrow);
    if (!hiderarrow) rarroww = pango_rightarrow ? TEXTWM(rightarrow) : TEXTW(rightarrow);

    if (lines > 0) {
        offset = lines * columns * ctx.item_height;
    } else {
        offset = ctx.list_width - (larroww + rarroww);
    }

    for (i = 0, nextitem = currentitem; nextitem; nextitem = nextitem->right) {
        nextitem->text_without_sequences = get_text_n_sgr(nextitem);

        if ((i += (lines > 0) ? ctx.item_height : MIN(item_icon_width() + TEXTWM(nextitem->text_without_sequences) + (powerlineitems ? !lines ? 3 * ctx.powerline_width : 0 : 0), offset)) > offset)
            break;
    }

    for (i = 0, previousitem = currentitem; previousitem && previousitem->left; previousitem = previousitem->left) {
        previousitem->text_without_sequences = get_text_n_sgr(previousitem);

        if ((i += (lines > 0) ? ctx.item_height : MIN(item_icon_width() + TEXTWM(previousitem->left->text_without_sequences) + (powerlineitems ? !lines ? 3 * ctx.powerline_width : 0 : 0), offset)) > offset)
            break;
    }
}

int max_textw() {
    int len = 0;

    for (struct item *item = items; item && item->raw_text; item++)
        len = MAX(TEXTW(item->raw_text), len);

    return len;
}

void cleanup() {
    size_t i;


    for (i = 0; i < hplength; ++i)
        if (hpitems[i]) {
            free(hpitems[i]);
        }

#if X11
    if (!protocol) {
        cleanup_x11(dpy);
    }
#endif

#ifdef MENUU_WINDOWS
    cleanup_win();
#endif

    if (sel_index) {
        free(sel_index);
    }
}

char * cistrstr(const char *h, const char *n) {
    size_t i;

    if (!n[0])
        return (char *)h;

    for (; *h; ++h) {
        for (i = 0; n[i] && tolower((unsigned char)n[i]) ==
                tolower((unsigned char)h[i]); ++i);

        if (n[i] == '\0')
            return (char *)h;
    }

    return NULL;
}

void insert(const char *str, ssize_t n) {
    if (strlen(strings.input_text) + n > sizeof strings.input_text - 1)
        return;

    static char l[BUFSIZ] = "";

    if (requirematch) {
        memcpy(l, strings.input_text, BUFSIZ);
    }


    memmove(
            &strings.input_text[ctx.cursor + n],
            &strings.input_text[ctx.cursor],
            sizeof strings.input_text - ctx.cursor - MAX(n, 0)
    );

    if (n > 0 && str && n) {
        memcpy(&strings.input_text[ctx.cursor], str, n);
    }

    ctx.cursor += n;
    match();

    if (!matches && requirematch) {
        memcpy(strings.input_text, l, BUFSIZ);
        ctx.cursor -= n;
        match();
    }


    if (incremental) {
        puts(strings.input_text);
        fflush(stdout);
    }
}

size_t nextrune(int inc) {
    ssize_t rune;


    for (rune = ctx.cursor + inc; rune + inc >= 0 && (strings.input_text[rune] & 0xc0) == 0x80; rune += inc)
        ;

    return rune;
}

void resize_client() {
#ifdef MENUU_WINDOWS
    resizeclient_win();
#elif WAYLAND
    if (protocol) {
        resizeclient_wl(&state);
    } else {
#if X11
        resizeclient_x11();
#endif
    }
#elif X11
    resizeclient_x11();
#endif
}





void get_width() {
    ctx.input_width = ctx.win_width * inputwidth;
}

void get_mh() {
    int epad;


    layout::sync_flags();
    ctx.win_height = layout::preferred_height() + 2 * menumarginv;

    epad = 2 * menupaddingv;


    if (monitor.output_height && !xpos && !ypos) {
        ctx.win_height = MIN(ctx.win_height, monitor.output_height - epad);

        if (ctx.win_height == monitor.output_height - epad) {
            lines = ((monitor.output_height - epad) / ctx.item_height);
        }
    }
}

void set_mode() {
    if (!type) {
        ctx.mode = 0;
    }


    if (mode) {
        ctx.mode = 1;
        ctx.allow_input = 1;

        sp_strncpy(strings.mode_text, instext.c_str(), sizeof(strings.mode_text));
    } else {
        ctx.mode = 0;
        ctx.allow_input = !ctx.mode;

        sp_strncpy(strings.mode_text, normtext.c_str(), sizeof(strings.mode_text));
    }

    if (forceinsertmode) {
        ctx.mode = 1;
        ctx.allow_input = 1;
    }
}

void handle() {
#ifdef MENUU_WINDOWS
    handle_win();
#else
    if (!protocol) {
#if X11
        handle_x11();

        try {
            draw.initialize_font(font);
        } catch (const std::exception &e) {
            fprintf(stderr, "menuu: %s\n", e.what());
            exit(1);
        }

        load_history();

        if (fast && !isatty(0)) {
            if (grabkeyboard) {
                grabkeyboard_x11();
            }

            read_stdin();
        } else {
            read_stdin();

            if (grabkeyboard) {
                grabkeyboard_x11();
            }
        }

        set_mode();

        init_appearance();

        setupdisplay_x11();
        eventloop_x11();
#endif
#if WAYLAND
    } else {
        load_history();


        menupaddingv = menupaddingh = 0;
        xpos = ypos = 0;
        borderwidth = 0;
        managed = 0;

        draw.initialize_font(font);

        read_stdin();
        set_mode();
        init_appearance();


        handle_wl();
#endif
    }
#endif
}

int main(int argc, char *argv[]) {
#ifdef MENUU_WINDOWS

    win_get_utf8_args(argc, argv);
#endif

    readargs(argc, argv);


    if (!layout_spec.empty()) {
        try {
            layout::set_layout(layout_spec);
        } catch (const std::exception& e) {
            fprintf(stderr, "menuu: %s\n", e.what());
            return 1;
        }
    }




#ifdef __OpenBSD__
    if (pledge("stdio rpath wpath cpath", NULL) == -1)
        die("pledge");
#endif

    handle();

    return 1;
}
