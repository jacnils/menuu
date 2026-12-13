#pragma once

#ifdef MENUU_WINDOWS

void handle_win();
void prepare_window_size_win();
void setupdisplay_win();
void resizeclient_win();
void cleanup_win();

void present_win();

void eventloop_win();
void grabfocus_win();
void paste_win();

void win_get_utf8_args(int& argc, char**& argv);

#endif
