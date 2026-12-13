







#define PY_SSIZE_T_CLEAN
#include <Python.h>

#include <py/python.hpp>
#include <functions.hpp>
#include <config/load.hpp>
#include <fstream>
#include <memory>
#include <sstream>
#include <stdexcept>

#ifndef MENUU_PYTHON_DIR
#define MENUU_PYTHON_DIR ""
#endif

namespace {
    bool initialized = false;

    struct GilLock {
        PyGILState_STATE state;
        GilLock() : state(PyGILState_Ensure()) {}
        ~GilLock() { PyGILState_Release(state); }
        GilLock(const GilLock&) = delete;
        GilLock& operator=(const GilLock&) = delete;
    };

    PyObject* arg_to_py(const Arg& arg) {
        if (!arg.c.empty()) {
            return PyUnicode_FromStringAndSize(arg.c.data(), static_cast<Py_ssize_t>(arg.c.size()));
        }
        if (arg.f != 0.0f) {
            return PyFloat_FromDouble(static_cast<double>(arg.f));
        }
        return PyLong_FromLong(arg.i);
    }


    bool py_to_arg(PyObject* obj, Arg& arg) {
        if (!obj || obj == Py_None) {
            return true;
        }
        if (PyUnicode_Check(obj)) {
            Py_ssize_t len = 0;
            const char* s = PyUnicode_AsUTF8AndSize(obj, &len);
            if (!s) return false;
            arg.c.assign(s, static_cast<size_t>(len));
            return true;
        }
        if (PyBool_Check(obj) || PyLong_Check(obj)) {
            const long v = PyLong_AsLong(obj);
            if (v == -1 && PyErr_Occurred()) return false;
            arg.i = static_cast<int>(v);
            arg.ui = static_cast<unsigned int>(v);
            return true;
        }
        if (PyFloat_Check(obj)) {
            arg.f = static_cast<float>(PyFloat_AsDouble(obj));
            return true;
        }

        PyErr_SetString(PyExc_TypeError, "argument must be None, str, int or float");
        return false;
    }


    menuu_function wrap_callable(PyObject* callable) {
        Py_INCREF(callable);

        std::shared_ptr<PyObject> holder(callable, [](PyObject* o) {
            if (Py_IsInitialized()) {
                GilLock lock;
                Py_DECREF(o);
            }
        });

        return [holder](Arg& arg) {
            GilLock lock;

            PyObject* py_arg = arg_to_py(arg);
            PyObject* result = py_arg ? PyObject_CallFunctionObjArgs(holder.get(), py_arg, nullptr) : nullptr;

            Py_XDECREF(py_arg);

            if (!result) {

                PyErr_Print();
                return;
            }

            Py_DECREF(result);
        };
    }




    PyObject* m_apply(PyObject*, PyObject* args) {
        const char* text = nullptr;
        Py_ssize_t len = 0;

        if (!PyArg_ParseTuple(args, "s#", &text, &len)) {
            return nullptr;
        }

        try {
            apply_config_json(std::string(text, static_cast<size_t>(len)));
        } catch (const std::exception& e) {
            PyErr_SetString(PyExc_ValueError, e.what());
            return nullptr;
        }

        Py_RETURN_NONE;
    }


    PyObject* m_call(PyObject*, PyObject* args) {
        const char* name = nullptr;
        PyObject* py_arg = nullptr;

        if (!PyArg_ParseTuple(args, "s|O", &name, &py_arg)) {
            return nullptr;
        }

        const menuu_function* fn = find_function(name);
        if (!fn) {
            PyErr_Format(PyExc_LookupError, "no such function: %s", name);
            return nullptr;
        }

        Arg arg{};
        if (!py_to_arg(py_arg, arg)) {
            return nullptr;
        }


        Py_BEGIN_ALLOW_THREADS
        try {
            menuu_function copy = *fn;
            copy(arg);
        } catch (...) {
        }
        Py_END_ALLOW_THREADS

        Py_RETURN_NONE;
    }




    PyObject* m_register_function(PyObject*, PyObject* args) {
        const char* name = nullptr;
        PyObject* callable = nullptr;

        if (!PyArg_ParseTuple(args, "sO", &name, &callable)) {
            return nullptr;
        }

        if (!PyCallable_Check(callable)) {
            PyErr_SetString(PyExc_TypeError, "second argument must be callable");
            return nullptr;
        }

        register_function(name, wrap_callable(callable));

        Py_INCREF(callable);
        return callable;
    }

    PyObject* m_functions(PyObject*, PyObject*) {
        const auto names = function_names();
        PyObject* list = PyList_New(static_cast<Py_ssize_t>(names.size()));
        if (!list) return nullptr;

        for (size_t i = 0; i < names.size(); i++) {
            PyList_SET_ITEM(list, static_cast<Py_ssize_t>(i), PyUnicode_FromString(names[i].c_str()));
        }

        return list;
    }

    PyMethodDef methods[] = {
        {"apply", m_apply, METH_VARARGS, "apply(json) -> None\nApply a settings document (see libmenuu.settings.serialize_to_json)."},
        {"call", m_call, METH_VARARGS, "call(name, argument=None) -> None\nCall a built-in or registered function."},
        {"register_function", m_register_function, METH_VARARGS, "register_function(name, callable) -> callable\nAdd a function that key and mouse bindings can refer to. Can be used as a decorator factory with functools.partial."},
        {"functions", m_functions, METH_NOARGS, "functions() -> list[str]\nNames of every function available to bindings."},
        {nullptr, nullptr, 0, nullptr},
    };

    PyModuleDef module_def = {
        PyModuleDef_HEAD_INIT,
        "menuu",
        "Built into menuu. Only available to the configuration file (menuu.py) and anything it imports.",
        -1,
        methods,
        nullptr, nullptr, nullptr, nullptr,
    };
}

PyObject* menuu_extend_module(PyObject* module);

extern "C" {
    static PyObject* PyInit_menuu(void) {
        PyObject* module = PyModule_Create(&module_def);
        if (!module) {
            return nullptr;
        }

        PyModule_AddStringConstant(module, "version", VERSION);

        return menuu_extend_module(module);
    }
}

void py_initialize() {
    if (initialized) {
        return;
    }

    if (PyImport_AppendInittab("menuu", PyInit_menuu) == -1) {
        throw std::runtime_error("failed to register the menuu Python module");
    }


    PyPreConfig preconfig;
    PyPreConfig_InitPythonConfig(&preconfig);
    preconfig.utf8_mode = 1;

    PyStatus pre_status = Py_PreInitialize(&preconfig);
    if (PyStatus_Exception(pre_status)) {
        throw std::runtime_error(std::string("failed to start Python: ") + (pre_status.err_msg ? pre_status.err_msg : "unknown error"));
    }

    PyConfig config;
    PyConfig_InitPythonConfig(&config);

    config.parse_argv = 0;
    config.install_signal_handlers = 0;

    const PyStatus status = Py_InitializeFromConfig(&config);
    PyConfig_Clear(&config);

    if (PyStatus_Exception(status)) {
        throw std::runtime_error(std::string("failed to start Python: ") + (status.err_msg ? status.err_msg : "unknown error"));
    }


    if (PyObject* argv = Py_BuildValue("[s]", "menuu")) {
        PySys_SetObject("argv", argv);
        Py_DECREF(argv);
    }

    if (PyObject* path = PySys_GetObject("path")) {
        auto add = [&](const std::string& dir) {
            if (dir.empty()) return;
            if (PyObject* s = PyUnicode_FromString(dir.c_str())) {
                PyList_Append(path, s);
                Py_DECREF(s);
            }
        };

        if (const char* extra = std::getenv("MENUU_PYTHONPATH")) {
            add(extra);
        }
        add(MENUU_PYTHON_DIR);
    }


    PyEval_SaveThread();

    initialized = true;
}

bool py_active() {
    return initialized;
}

bool py_run_file(const std::string& path) {
    py_initialize();

    std::ifstream in(path, std::ios::binary);
    if (!in) {
        fprintf(stderr, "menuu: could not open %s\n", path.c_str());
        return false;
    }

    std::stringstream buffer;
    buffer << in.rdbuf();
    const std::string source = buffer.str();

    GilLock lock;

    PyObject* main_module = PyImport_AddModule("__main__");
    if (!main_module) {
        PyErr_Print();
        return false;
    }

    PyObject* globals = PyModule_GetDict(main_module);

    if (PyObject* file = PyUnicode_FromString(path.c_str())) {
        PyDict_SetItemString(globals, "__file__", file);
        Py_DECREF(file);
    }

    PyObject* code = Py_CompileString(source.c_str(), path.c_str(), Py_file_input);
    if (!code) {
        PyErr_Print();
        return false;
    }

    PyObject* result = PyEval_EvalCode(code, globals, globals);
    Py_DECREF(code);

    if (!result) {
        PyErr_Print();
        return false;
    }

    Py_DECREF(result);
    return true;
}
