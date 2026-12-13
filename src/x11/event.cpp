#include <x11/event.hpp>
#include <x11/x11_libs.hpp>
#include <x11/init.hpp>
#include <x11/clipboard.hpp>
#include <x11/focus.hpp>
#include <menuu.hpp>
#include <draw.hpp>

void eventloop_x11() {
    XEvent ev;

    while (!XNextEvent(dpy, &ev)) {
        if (XFilterEvent(&ev, None))
            continue;

        switch(ev.type) {
            case DestroyNotify:
                if (ev.xdestroywindow.window != win)
                    break;
                cleanup();
                exit(1);
            case ButtonPress:
                buttonpress_x11(ev);
                break;
            case MotionNotify:
                break;
            case Expose:
                if (ev.xexpose.count == 0)
                    draw.map(win);
                break;
            case FocusIn:

                if (ev.xfocus.window != win)
                    grabfocus_x11();
                break;
            case KeyPress:
                keypress_x11(ev);
                break;
            case SelectionNotify:
                if (ev.xselection.property == utf8)
                    pastesel_x11();
                break;
            case VisibilityNotify:
                if (ev.xvisibility.state != VisibilityUnobscured)
                    XRaiseWindow(dpy, win);
                break;
            case KeyRelease:
                getcapsstate();
                draw_menu();
                break;
        }
    }
}
