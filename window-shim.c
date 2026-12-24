// set an xwayland title and app id on the bridge's top-level window.
#include <dlfcn.h>
#include <string.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>

Window XCreateWindow(
    Display *dpy,
    Window parent,
    int x,
    int y,
    unsigned int width,
    unsigned int height,
    unsigned int border_width,
    int depth,
    unsigned int class,
    Visual *visual,
    unsigned long valuemask,
    XSetWindowAttributes *attributes)
{
  // load the real underlying function
  static Window (*real)(Display *, Window, int, int, unsigned int,
      unsigned int, unsigned int, int, unsigned int, Visual *, unsigned long,
      XSetWindowAttributes *) = NULL;
  if (!real) real = dlsym(RTLD_NEXT, "XCreateWindow");

  // create the window
  Window win = real(dpy, parent, x, y, width, height, border_width, depth,
      class, visual, valuemask, attributes);

  if (parent == DefaultRootWindow(dpy))
  {
    // set the window hint
    XClassHint hint = {
      (char *)"LookingGlassBridge",
      (char *)"LookingGlassBridge",
    };
    XSetClassHint(dpy, win, &hint);
    XStoreName(dpy, win, "Looking Glass Bridge");

    Atom net_wm_name = XInternAtom(dpy, "_NET_WM_NAME", False);
    Atom utf8_string = XInternAtom(dpy, "UTF8_STRING", False);
    const char *title = "Looking Glass Bridge";
    XChangeProperty(dpy, win, net_wm_name, utf8_string, 8, PropModeReplace,
        (const unsigned char *)title, strlen(title));
  }
  return win;
}
