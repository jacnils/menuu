

#include <py/canvas.hpp>
#include <menuu.hpp>
#include <draw.hpp>
#include <options.hpp>
#include <macros.hpp>

namespace pycanvas {
    void rect(int x, int y, int w, int h, const std::string& color, int alpha) {
        draw.draw_rect({.x = x, .y = y, .w = w, .h = h}, {
            .foreground = color,
            .background = color,
            .foreground_alpha = alpha,
            .background_alpha = alpha,
            .filled = true,
        });
    }

    void text(int x, int y, int w, int h, const std::string& text, const std::string& fg, const std::string& bg,
              int fg_alpha, int bg_alpha, bool markup, int padding, bool transparent) {
        draw.draw_text({.x = x, .y = y, .w = w, .h = h}, padding, text, markup, {
            .foreground = fg,
            .background = bg,
            .foreground_alpha = fg_alpha,
            .background_alpha = bg_alpha,
            .transparent_background = transparent,
        });
    }

    int text_width(const std::string& text, bool markup) {
        return markup ? TEXTWM(text) : TEXTW(text);
    }

    void powerline_shape(int x, int y, int w, int h, int style, bool right_edge, const std::string& color, int alpha,
                         const std::string& outside, int outside_alpha) {
        Powerline pl;
        pl.enabled = true;
        pl.style = style;
        pl.right_edge = right_edge;
        pl.outside = outside;
        pl.outside_alpha = outside_alpha;

        draw_powerline(x, y, w, h, pl, color, alpha);
    }

    int powerline_width() { return ctx.powerline_width; }

    int line_height() { return ctx.item_height; }
    int padding() { return ctx.lrpad / 2; }

    PyObject* theme() {
        PyObject* d = PyDict_New();
        if (!d) return nullptr;

        const std::pair<const char*, const std::string*> colors[] = {
            {"menu", &col_menu},
            {"input_fg", &col_inputfg},
            {"input_bg", &col_inputbg},
            {"prompt_fg", &col_promptfg},
            {"prompt_bg", &col_promptbg},
            {"item_fg", &col_itemnormfg},
            {"item_bg", &col_itemnormbg},
            {"selected_fg", &col_itemselfg},
            {"selected_bg", &col_itemselbg},
            {"count_fg", &col_numfg},
            {"count_bg", &col_numbg},
            {"mode_fg", &col_modefg},
            {"mode_bg", &col_modebg},
            {"caps_fg", &col_capsfg},
            {"caps_bg", &col_capsbg},
        };

        for (const auto& c : colors) {
            PyObject* v = PyUnicode_FromString(c.second->c_str());
            if (!v || PyDict_SetItemString(d, c.first, v) < 0) {
                Py_XDECREF(v);
                Py_DECREF(d);
                return nullptr;
            }
            Py_DECREF(v);
        }

        return d;
    }

    namespace {
        bool set(PyObject* d, const char* key, PyObject* value) {
            if (!value) return false;
            const int rc = PyDict_SetItemString(d, key, value);
            Py_DECREF(value);
            return rc == 0;
        }
    }

    PyObject* state() {
        PyObject* d = PyDict_New();
        if (!d) return nullptr;

        const char* selected = selecteditem && selecteditem->raw_text ? selecteditem->raw_text : nullptr;

        bool ok = set(d, "input", PyUnicode_FromString(strings.input_text))
            && set(d, "selected", selected ? PyUnicode_FromString(selected) : (Py_INCREF(Py_None), Py_None))
            && set(d, "mode", PyUnicode_FromString(ctx.mode ? "insert" : "normal"))
            && set(d, "caps_lock", PyBool_FromLong(ctx.caps_state))
            && set(d, "lines", PyLong_FromLong(lines))
            && set(d, "columns", PyLong_FromLong(columns))
            && set(d, "width", PyLong_FromLong(ctx.win_width))
            && set(d, "height", PyLong_FromLong(ctx.win_height))
            && set(d, "line_height", PyLong_FromLong(ctx.item_height));

        if (!ok) {
            Py_DECREF(d);
            return nullptr;
        }

        return d;
    }

    void redraw() {
        redraw_all();
    }
}
