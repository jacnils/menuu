

#include <win/win.hpp>

#ifdef MENUU_WINDOWS

#include <menuu.hpp>
#include <options.hpp>
#include <history.hpp>
#include <schemes.hpp>
#include <stream.hpp>
#include <draw.hpp>

void handle_win() {
    protocol = 2;

    win_init_dpi_awareness();
    win_select_monitor();

    try {

        draw.set_font_dpi(static_cast<double>(w32.dpi));
        draw.initialize_font(font);
    } catch (const std::exception& e) {
        fprintf(stderr, "menuu: %s\n", e.what());
        exit(1);
    }

    load_history();


    read_stdin();

    set_mode();
    init_appearance();

    setupdisplay_win();

    eventloop_win();
}

#endif
