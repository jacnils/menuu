#pragma once

#ifndef _WIN32

#include <X11/XKBlib.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/keysym.h>
#include <X11/Xutil.h>
#include <X11/Xproto.h>
#include <X11/extensions/Xrender.h>
#if XINERAMA
#include <X11/extensions/Xinerama.h>
#endif
#include <X11/Xresource.h>

#endif
