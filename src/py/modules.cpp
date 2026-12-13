













#define PY_SSIZE_T_CLEAN
#include <Python.h>

#include <layout.hpp>
#include <py/canvas.hpp>
#include <algorithm>
#include <atomic>
#include <memory>
#include <stdexcept>

namespace {
    struct GilLock {
        PyGILState_STATE state;
        GilLock() : state(PyGILState_Ensure()) {}
        ~GilLock() { PyGILState_Release(state); }
        GilLock(const GilLock&) = delete;
        GilLock& operator=(const GilLock&) = delete;
    };

    PyObject* g_canvas = nullptr;
    std::atomic<int> g_counter{0};




    bool to_value(PyObject* obj, layout::Value& out) {
        if (obj == Py_None) {
            out = std::monostate{};
        } else if (PyBool_Check(obj)) {
            out = obj == Py_True;
        } else if (PyLong_Check(obj)) {
            const long v = PyLong_AsLong(obj);
            if (v == -1 && PyErr_Occurred()) return false;
            out = static_cast<int>(v);
        } else if (PyFloat_Check(obj)) {
            out = PyFloat_AsDouble(obj);
        } else if (PyUnicode_Check(obj)) {
            Py_ssize_t len = 0;
            const char* s = PyUnicode_AsUTF8AndSize(obj, &len);
            if (!s) return false;
            out = std::string(s, static_cast<size_t>(len));
        } else {
            PyErr_Format(PyExc_TypeError, "module properties must be bool, int, float or str, not %s", Py_TYPE(obj)->tp_name);
            return false;
        }

        return true;
    }

    bool dict_to_props(PyObject* dict, layout::Props& props, bool skip_structure) {
        PyObject* key = nullptr;
        PyObject* value = nullptr;
        Py_ssize_t pos = 0;

        while (PyDict_Next(dict, &pos, &key, &value)) {
            if (!PyUnicode_Check(key)) {
                PyErr_SetString(PyExc_TypeError, "module property names must be strings");
                return false;
            }

            const char* name = PyUnicode_AsUTF8(key);
            if (!name) return false;

            if (skip_structure && (!strcmp(name, "type") || !strcmp(name, "children"))) continue;

            layout::Value v;
            if (!to_value(value, v)) return false;
            if (!std::holds_alternative<std::monostate>(v)) props[name] = std::move(v);
        }

        return true;
    }

    PyObject* props_to_kwargs(const layout::Props& props) {
        PyObject* kwargs = PyDict_New();
        if (!kwargs) return nullptr;

        for (const auto& [name, value] : props) {
            PyObject* v = nullptr;

            if (const auto* b = std::get_if<bool>(&value)) v = PyBool_FromLong(*b);
            else if (const auto* i = std::get_if<int>(&value)) v = PyLong_FromLong(*i);
            else if (const auto* d = std::get_if<double>(&value)) v = PyFloat_FromDouble(*d);
            else if (const auto* s = std::get_if<std::string>(&value)) v = PyUnicode_FromStringAndSize(s->data(), static_cast<Py_ssize_t>(s->size()));
            else continue;

            if (!v || PyDict_SetItemString(kwargs, name.c_str(), v) < 0) {
                Py_XDECREF(v);
                Py_DECREF(kwargs);
                return nullptr;
            }
            Py_DECREF(v);
        }

        return kwargs;
    }



    class PyModule : public layout::Module {
    public:
        explicit PyModule(PyObject* object) : obj(object) { Py_INCREF(obj); }

        ~PyModule() override {
            if (Py_IsInitialized()) {
                GilLock lock;
                Py_DECREF(obj);
            }
        }



        std::optional<layout::Fill> fill() const override {
            GilLock lock;

            PyObject* attr = PyObject_GetAttrString(obj, "background");
            if (!attr) {
                PyErr_Clear();
                return std::nullopt;
            }

            PyObject* value = PyCallable_Check(attr) ? PyObject_CallNoArgs(attr) : attr;
            if (value != attr) Py_DECREF(attr);

            std::optional<layout::Fill> result;
            if (value && PyUnicode_Check(value)) {
                result = layout::Fill{PyUnicode_AsUTF8(value), 255};
            } else if (!value) {
                PyErr_Print();
            }

            Py_XDECREF(value);
            return result;
        }

        layout::Size measure() override {
            const int line = pycanvas::line_height();
            if (broken || !has("measure")) return {0, line};

            GilLock lock;
            tell_surroundings();
            PyObject* result = PyObject_CallMethod(obj, "measure", "O", g_canvas);
            if (!result) return fail(line);

            layout::Size size{0, line};

            if (PyLong_Check(result)) {
                size.w = static_cast<int>(PyLong_AsLong(result));
            } else if (!PyArg_ParseTuple(result, "ii", &size.w, &size.h)) {
                Py_DECREF(result);
                PyErr_Clear();
                PyErr_SetString(PyExc_TypeError, "measure() must return (width, height)");
                return fail(line);
            }

            Py_DECREF(result);
            return size;
        }

        void draw() override {
            if (broken || !has("draw") || rect.w <= 0 || rect.h <= 0) return;

            GilLock lock;
            tell_surroundings();
            PyObject* result = PyObject_CallMethod(obj, "draw", "Oiiii", g_canvas, rect.x, rect.y, rect.w, rect.h);
            if (!result) {
                fail(0);
                return;
            }
            Py_DECREF(result);
        }

        bool hit(int x, int y, ClickType& click) override {
            if (!rect.contains(x, y)) return false;
            click = ClickType::ClickCustom;
            return true;
        }



        int refresh_interval() const override {
            if (broken || !has("refresh")) return 0;

            GilLock lock;

            PyObject* attr = PyObject_GetAttrString(obj, "interval");
            if (!attr) {
                PyErr_Clear();
                return 0;
            }

            double seconds = PyNumber_Check(attr) ? PyFloat_AsDouble(attr) : 0.0;
            if (PyErr_Occurred()) {
                PyErr_Clear();
                seconds = 0.0;
            }
            Py_DECREF(attr);

            return seconds > 0.0 ? std::max(50, static_cast<int>(seconds * 1000.0)) : 0;
        }

        bool refresh() override {
            if (broken || !has("refresh")) return false;

            GilLock lock;
            PyObject* result = PyObject_CallMethod(obj, "refresh", nullptr);
            if (!result) {
                fail(0);
                return false;
            }

            const bool changed = PyObject_IsTrue(result) == 1;
            Py_DECREF(result);
            return changed;
        }

        void click(int button, int x, int y) override {
            if (broken || !has("click")) return;

            GilLock lock;
            PyObject* result = PyObject_CallMethod(obj, "click", "iii", button, x - rect.x, y - rect.y);
            if (!result) {
                fail(0);
                return;
            }
            Py_DECREF(result);
        }

    private:
        PyObject* obj;
        bool broken{false};

        void set_attr(const char* name, const std::string* value) {
            PyObject* v = value ? PyUnicode_FromString(value->c_str()) : (Py_INCREF(Py_None), Py_None);
            if (!v || PyObject_SetAttrString(obj, name, v) < 0) PyErr_Clear();
            Py_XDECREF(v);
        }




        void tell_surroundings() {
            const char* names[] = {"left", "center", "right"};
            const std::string placement_name = names[static_cast<int>(layout::placement(*this))];
            set_attr("placement", &placement_name);

            const auto left = layout::neighbour_fill(*this, false);
            const auto right = layout::neighbour_fill(*this, true);
            set_attr("outside_left", left ? &left->color : nullptr);
            set_attr("outside_right", right ? &right->color : nullptr);
        }

        bool has(const char* name) const {
            GilLock lock;
            return PyObject_HasAttrString(obj, name) != 0;
        }



        layout::Size fail(int line) {
            PyErr_Print();
            fprintf(stderr, "menuu: module '%s' raised an exception and has been disabled\n", id.c_str());
            broken = true;
            return {0, line};
        }
    };




    bool instance_props(PyObject* instance, layout::Props& props) {
        PyObject* attr = PyObject_GetAttrString(instance, "props");
        if (!attr) {
            PyErr_Clear();
            return true;
        }

        if (PyDict_Check(attr)) {
            PyObject* key = nullptr;
            PyObject* value = nullptr;
            Py_ssize_t pos = 0;

            while (PyDict_Next(attr, &pos, &key, &value)) {
                const char* name = PyUnicode_Check(key) ? PyUnicode_AsUTF8(key) : nullptr;
                if (!name) {
                    PyErr_Clear();
                    continue;
                }

                layout::Value v;
                if (!to_value(value, v)) {
                    PyErr_Clear();
                    continue;
                }

                if (!std::holds_alternative<std::monostate>(v)) props[name] = std::move(v);
            }
        }

        Py_DECREF(attr);
        return true;
    }

    layout::Factory factory_for_instance(PyObject* instance) {
        Py_INCREF(instance);
        std::shared_ptr<PyObject> holder(instance, [](PyObject* o) {
            if (Py_IsInitialized()) {
                GilLock lock;
                Py_DECREF(o);
            }
        });

        return [holder](const layout::Props&) { return std::make_unique<PyModule>(holder.get()); };
    }

    layout::Factory factory_for_class(PyObject* cls) {
        Py_INCREF(cls);
        std::shared_ptr<PyObject> holder(cls, [](PyObject* o) {
            if (Py_IsInitialized()) {
                GilLock lock;
                Py_DECREF(o);
            }
        });

        return [holder](const layout::Props& props) -> std::unique_ptr<layout::Module> {
            GilLock lock;

            PyObject* kwargs = props_to_kwargs(props);
            PyObject* empty = PyTuple_New(0);
            PyObject* instance = (kwargs && empty) ? PyObject_Call(holder.get(), empty, kwargs) : nullptr;

            Py_XDECREF(kwargs);
            Py_XDECREF(empty);

            if (!instance) {
                PyErr_Print();
                throw std::runtime_error("could not create a module from a Python class (see above)");
            }

            auto module = std::make_unique<PyModule>(instance);
            Py_DECREF(instance);

            return module;
        };
    }




    bool node_from_py(PyObject* obj, layout::Node& out) {
        if (PyUnicode_Check(obj)) {
            const char* s = PyUnicode_AsUTF8(obj);
            if (!s) return false;
            try {
                out = layout::parse(s);
            } catch (const std::exception& e) {
                PyErr_SetString(PyExc_ValueError, e.what());
                return false;
            }
            return true;
        }

        if (PyDict_Check(obj)) {
            PyObject* type = PyDict_GetItemString(obj, "type");
            if (!type || !PyUnicode_Check(type)) {
                PyErr_SetString(PyExc_ValueError, "every module needs a \"type\", e.g. {\"type\": \"prompt\"}");
                return false;
            }

            out.type = PyUnicode_AsUTF8(type);
            if (!dict_to_props(obj, out.props, true)) return false;

            if (PyObject* children = PyDict_GetItemString(obj, "children")) {
                PyObject* seq = PySequence_Fast(children, "\"children\" must be a list");
                if (!seq) return false;

                const Py_ssize_t n = PySequence_Fast_GET_SIZE(seq);
                for (Py_ssize_t i = 0; i < n; i++) {
                    layout::Node child;
                    if (!node_from_py(PySequence_Fast_GET_ITEM(seq, i), child)) {
                        Py_DECREF(seq);
                        return false;
                    }
                    out.children.push_back(std::move(child));
                }
                Py_DECREF(seq);
            }

            return true;
        }


        const bool is_class = PyType_Check(obj);

        if (is_class || PyObject_HasAttrString(obj, "draw") || PyObject_HasAttrString(obj, "measure")) {
            const std::string name = "__python_" + std::to_string(g_counter.fetch_add(1));

            if (is_class) {
                layout::register_type(name, factory_for_class(obj));
            } else {
                if (!instance_props(obj, out.props)) return false;
                layout::register_type(name, factory_for_instance(obj));
            }

            out.type = name;
            return true;
        }

        PyErr_Format(PyExc_TypeError, "can't make a module from %s (expected a layout string, a dict, or an object with draw/measure)", Py_TYPE(obj)->tp_name);
        return false;
    }





    PyObject* m_set_layout(PyObject*, PyObject* args) {
        PyObject* spec = nullptr;
        if (!PyArg_ParseTuple(args, "O", &spec)) return nullptr;

        layout::Node node;
        if (!node_from_py(spec, node)) return nullptr;

        std::unique_ptr<layout::Module> root;
        try {
            root = layout::build(node);
        } catch (const std::exception& e) {
            PyErr_SetString(PyExc_ValueError, e.what());
            return nullptr;
        }


        Py_BEGIN_ALLOW_THREADS
        layout::set_root(std::move(root));
        Py_END_ALLOW_THREADS

        Py_RETURN_NONE;
    }



    PyObject* m_register_module(PyObject*, PyObject* args) {
        const char* name = nullptr;
        PyObject* cls = nullptr;
        if (!PyArg_ParseTuple(args, "sO", &name, &cls)) return nullptr;

        if (!PyCallable_Check(cls)) {
            PyErr_SetString(PyExc_TypeError, "second argument must be a class or a function that creates modules");
            return nullptr;
        }

        layout::register_type(name, factory_for_class(cls));

        Py_INCREF(cls);
        return cls;
    }

    PyObject* m_redraw(PyObject*, PyObject*) {
        Py_BEGIN_ALLOW_THREADS
        pycanvas::redraw();
        Py_END_ALLOW_THREADS

        Py_RETURN_NONE;
    }

    PyObject* m_theme(PyObject*, PyObject*) { return pycanvas::theme(); }
    PyObject* m_state(PyObject*, PyObject*) { return pycanvas::state(); }
    PyObject* m_line_height(PyObject*, PyObject*) { return PyLong_FromLong(pycanvas::line_height()); }
    PyObject* m_padding(PyObject*, PyObject*) { return PyLong_FromLong(pycanvas::padding()); }

    PyObject* m_rect(PyObject*, PyObject* args) {
        int x, y, w, h, alpha;
        const char* color;
        if (!PyArg_ParseTuple(args, "iiiisi", &x, &y, &w, &h, &color, &alpha)) return nullptr;

        pycanvas::rect(x, y, w, h, color, alpha);
        Py_RETURN_NONE;
    }

    PyObject* m_text(PyObject*, PyObject* args) {
        int x, y, w, h, fg_alpha, bg_alpha, markup, padding, transparent;
        const char* text;
        const char* fg;
        const char* bg;
        if (!PyArg_ParseTuple(args, "iiiisssiipip", &x, &y, &w, &h, &text, &fg, &bg, &fg_alpha, &bg_alpha, &markup, &padding, &transparent)) return nullptr;

        pycanvas::text(x, y, w, h, text, fg, bg, fg_alpha, bg_alpha, markup != 0, padding, transparent != 0);
        Py_RETURN_NONE;
    }

    PyObject* m_powerline(PyObject*, PyObject* args) {
        int x, y, w, h, style, right_edge, alpha, outside_alpha;
        const char* color;
        const char* outside;
        if (!PyArg_ParseTuple(args, "iiiiipsisi", &x, &y, &w, &h, &style, &right_edge, &color, &alpha, &outside, &outside_alpha)) return nullptr;

        pycanvas::powerline_shape(x, y, w, h, style, right_edge != 0, color, alpha, outside, outside_alpha);
        Py_RETURN_NONE;
    }

    PyObject* m_powerline_width(PyObject*, PyObject*) { return PyLong_FromLong(pycanvas::powerline_width()); }

    PyObject* m_text_width(PyObject*, PyObject* args) {
        const char* text;
        int markup;
        if (!PyArg_ParseTuple(args, "sp", &text, &markup)) return nullptr;

        return PyLong_FromLong(pycanvas::text_width(text, markup != 0));
    }

    PyMethodDef methods[] = {
        {"set_layout", m_set_layout, METH_VARARGS, "set_layout(layout) -> None\nReplace what menuu shows. A string such as 'row(prompt, input(grow=1))', a dict, or modules."},
        {"register_module", m_register_module, METH_VARARGS, "register_module(name, cls) -> cls\nMake a Python module available to layouts under `name`."},
        {"redraw", m_redraw, METH_NOARGS, "redraw() -> None\nDraw again. Safe to call from any thread."},
        {"theme", m_theme, METH_NOARGS, "theme() -> dict\nThe colors menuu is using."},
        {"state", m_state, METH_NOARGS, "state() -> dict\nInput text, selected item, mode and so on."},
        {"_line_height", m_line_height, METH_NOARGS, nullptr},
        {"_padding", m_padding, METH_NOARGS, nullptr},
        {"_rect", m_rect, METH_VARARGS, nullptr},
        {"_text", m_text, METH_VARARGS, nullptr},
        {"_text_width", m_text_width, METH_VARARGS, nullptr},
        {"_powerline", m_powerline, METH_VARARGS, nullptr},
        {"_powerline_width", m_powerline_width, METH_NOARGS, nullptr},
        {nullptr, nullptr, 0, nullptr},
    };

    const char* bootstrap = R"PY(
_STYLES = {"arrow": 0, "slash": 1, "rounded": 2, "round": 2, "circle": 2}


def _style(style):
    if isinstance(style, str):
        try:
            return _STYLES[style]
        except KeyError:
            raise ValueError("powerline style must be 'arrow', 'slash' or 'rounded', not %r" % (style,)) from None
    return int(style)


class Canvas:
    """What modules draw with. Coordinates are pixels, relative to the menu window."""
    __slots__ = ()

    def rect(self, x, y, w, h, color=None, alpha=255):
        _rect(x, y, w, h, color if color is not None else theme()["menu"], alpha)

    def text(self, x, y, w, h, text, fg=None, bg=None, markup=False, padding=None, fg_alpha=255, bg_alpha=255):
        """Draw text in the rectangle. Without bg the text goes on top of whatever is there already
        (for instance a rectangle you drew first); with bg the rectangle is filled with that color first."""
        t = theme()
        _text(x, y, w, h, str(text), fg or t["item_fg"], bg or "#000000", fg_alpha, bg_alpha,
              bool(markup), _padding() if padding is None else padding, bg is None)

    def text_width(self, text, markup=False):
        """Width of the text including the usual padding"""
        return _text_width(str(text), bool(markup))

    # ---- powerline shapes ------------------------------------------------------------------------------------
    # A powerline shape sits on the edge of a block of color and blends it into what is next to it. `color` is the
    # block's color, `outside` the color on the other side of the shape (default: the menu). `edge` is the edge of
    # the block the shape is on: on "right" the shape points right, on "left" it is turned around, so a block on
    # the left of the menu has its shape on the right edge and a block on the right has it on the left edge.
    # The shape is drawn in the strip x .. x + w, w being powerline_width unless you say otherwise.

    def powerline(self, x, y, h, style, edge, color, outside=None, alpha=255, outside_alpha=255, w=None):
        """One powerline end. style: "arrow", "slash" or "rounded". Returns the width of the strip."""
        if edge not in ("left", "right"):
            raise ValueError("edge must be 'left' or 'right', not %r" % (edge,))
        w = _powerline_width() if w is None else w
        _powerline(x, y, w, h, _style(style), edge == "right", color, alpha,
                   outside or theme()["menu"], outside_alpha)
        return w

    def arrow(self, x, y, w, h, color, outside=None, edge="right", slash=False, alpha=255, outside_alpha=255):
        """The arrow (or slash) shape on its own, in the rectangle x, y, w, h"""
        return self.powerline(x, y, h, "slash" if slash else "arrow", edge, color, outside, alpha, outside_alpha, w)

    def circle(self, x, y, w, h, color, outside=None, edge="right", alpha=255, outside_alpha=255):
        """The rounded shape on its own, in the rectangle x, y, w, h"""
        return self.powerline(x, y, h, "rounded", edge, color, outside, alpha, outside_alpha, w)

    @property
    def powerline_width(self):
        return _powerline_width()

    @property
    def line_height(self):
        return _line_height()

    @property
    def padding(self):
        return _padding()

    @property
    def theme(self):
        return theme()


canvas = Canvas()


_UNSET = object()


class Module:
    """Base class for modules written in Python. Override what you need."""

    def __init__(self, **props):
        self.props = props

    @property
    def interval(self):
        """Seconds between checks for changes, which is when refresh() is called. 0 (the default): never.
        Pass interval=... to a module to change it."""
        return self.props.get("interval", 0)

    def refresh(self):
        """Called every `interval` seconds. Return True if what the module shows is different from before: menuu then
        lays out and draws again (and makes the window taller or shorter if that is needed)."""
        return False

    def changed(self, value):
        """True if value differs from the one given to changed() last time, which it remembers. The first call counts
        as a change. Makes refresh() one line:

            def refresh(self):
                return self.changed(read_battery_level())
        """
        last = self.__dict__.get("_changed_last", _UNSET)
        self._changed_last = value
        return last is _UNSET or value != last

    def measure(self, canvas):
        return (0, canvas.line_height)

    def draw(self, canvas, x, y, w, h):
        pass

    def click(self, button, x, y):
        pass


class Segment(Module):
    """A block of colored text with powerline ends, which turn the right way by themselves.

        class Battery(menuu.Segment):
            def text(self):
                return "87%"

    Properties (keyword arguments): text (a string, or override text()), fg and bg (default: the mode indicator's
    colors), powerline ("rounded" by default, or "arrow", "slash", or False for none), edge ("auto", "left", "right"
    or "both"), markup.

    With edge="auto" the shape is on the right edge of a module that is on the left side of the row and on the left
    edge of one on the right side (the shape is turned around), and it blends into whatever is next to the module.
    menuu tells the module where it is through placement ("left", "center", "right"), outside_left and outside_right
    (the neighbours' colors), which are updated before every measure and draw."""

    placement = "left"
    outside_left = None
    outside_right = None

    def text(self):
        t = self.props.get("text", "")
        return str(t() if callable(t) else t)

    # Text that can change is checked once a second, and menuu draws again when it differs from what was shown last.
    # That is the case when text= is a function, or text() is overridden. interval=... changes how often (0: never).
    def _dynamic(self):
        return callable(self.props.get("text")) or type(self).text is not Segment.text

    @property
    def interval(self):
        return self.props.get("interval", 1.0 if self._dynamic() else 0)

    def refresh(self):
        return self.text() != getattr(self, "_shown", None)

    def colors(self):
        t = theme()
        return (self.props.get("fg") or t["mode_fg"], self.props.get("bg") or t["mode_bg"])

    def background(self):
        return self.colors()[1]

    def _style(self):
        p = self.props.get("powerline", "rounded")
        if p is None or p is False or p == "none":
            return None
        return "rounded" if p is True else p

    def _edges(self):
        if self._style() is None:
            return ()
        edge = self.props.get("edge", "auto")
        if edge == "both":
            return ("left", "right")
        if edge in ("left", "right"):
            return (edge,)
        if edge != "auto":
            raise ValueError("edge must be 'auto', 'left', 'right' or 'both', not %r" % (edge,))
        return ("left",) if self.placement == "right" else ("right",)

    def measure(self, canvas):
        s = self._shown = self.text()
        width = canvas.text_width(s, self.props.get("markup", False)) if s else 0
        return (width + len(self._edges()) * canvas.powerline_width, canvas.line_height)

    def draw(self, canvas, x, y, w, h):
        fg, bg = self.colors()
        pw = canvas.powerline_width
        edges = self._edges()
        left = pw if "left" in edges else 0
        right = pw if "right" in edges else 0

        canvas.rect(x + left, y, w - left - right, h, bg)
        s = self._shown = self.text()
        if s:
            canvas.text(x + left, y, w - left - right, h, s, fg=fg, markup=self.props.get("markup", False))
        if left:
            canvas.powerline(x, y, h, self._style(), "left", bg, outside=self.outside_left)
        if right:
            canvas.powerline(x + w - pw, y, h, self._style(), "right", bg, outside=self.outside_right)


class Label(Module):
    """Text that can change: text= is a string, or a function returning one. A function is called once a second (or
    every interval= seconds, 0 for never), and menuu draws again when the text differs from what was shown last."""

    def text(self):
        t = self.props.get("text", "")
        return str(t() if callable(t) else t)

    def _dynamic(self):
        return callable(self.props.get("text")) or type(self).text is not Label.text

    @property
    def interval(self):
        return self.props.get("interval", 1.0 if self._dynamic() else 0)

    def refresh(self):
        return self.text() != getattr(self, "_shown", None)

    def measure(self, canvas):
        s = self._shown = self.text()
        return (canvas.text_width(s, self.props.get("markup", False)) if s else 0, canvas.line_height)

    def draw(self, canvas, x, y, w, h):
        s = self._shown = self.text()
        if s:
            canvas.text(x, y, w, h, s, fg=self.props.get("fg"), bg=self.props.get("bg"),
                        markup=self.props.get("markup", False))   # no bg: drawn on the menu background
)PY";
}

PyObject* menuu_extend_module(PyObject* module) {
    for (PyMethodDef* m = methods; m->ml_name; m++) {
        PyObject* fn = PyCFunction_New(m, nullptr);
        if (!fn || PyModule_AddObject(module, m->ml_name, fn) < 0) {
            Py_XDECREF(fn);
            Py_DECREF(module);
            return nullptr;
        }
    }

    PyObject* dict = PyModule_GetDict(module);
    PyDict_SetItemString(dict, "__builtins__", PyEval_GetBuiltins());

    PyObject* result = PyRun_String(bootstrap, Py_file_input, dict, dict);
    if (!result) {
        Py_DECREF(module);
        return nullptr;
    }
    Py_DECREF(result);

    g_canvas = PyDict_GetItemString(dict, "canvas");
    Py_XINCREF(g_canvas);

    return module;
}
