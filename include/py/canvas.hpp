#pragma once

#include <Python.h>
#include <string>

namespace pycanvas {
    void rect(int x, int y, int w, int h, const std::string& color, int alpha);

    void text(int x, int y, int w, int h, const std::string& text, const std::string& fg, const std::string& bg,
              int fg_alpha, int bg_alpha, bool markup, int padding, bool transparent);

    int text_width(const std::string& text, bool markup);

    void powerline_shape(int x, int y, int w, int h, int style, bool right_edge, const std::string& color, int alpha,
                         const std::string& outside, int outside_alpha);

    int powerline_width();

    int line_height();
    int padding();

    PyObject* theme();

    PyObject* state();

    void redraw();
}
