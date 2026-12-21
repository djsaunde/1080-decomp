/* port/gfx/fast3d: the live window (X11 + EGL) and its input; see live_window.h. Moved out of
 * presenter.cpp (runs 856 / 858 / 861) so the native 64-bit game (native_host.cpp, plan 21.9) uses the
 * same code. */
#include "live_window.h"
#include "live_audio.h"
#include "settings_menu.h"

#include <dlfcn.h>
#include <fcntl.h>
#include <linux/joystick.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include <EGL/egl.h>
#include <X11/XKBlib.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#define GL_GLEXT_PROTOTYPES 1
#include <GL/gl.h>
#include <GL/glext.h>

double live_now_s() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + ts.tv_nsec * 1e-9;
}

/* why XOpenDisplay failed, as far as can be told (WSLg's socket, the X socket of a local display) */
static void explain_display(const char* disp) {
    bool wsl = false;
    if (FILE* f = std::fopen("/proc/version", "r")) {
        char v[512] = {};
        size_t n = std::fread(v, 1, sizeof(v) - 1, f);
        v[n] = '\0';
        std::fclose(f);
        wsl = std::strstr(v, "microsoft") != nullptr || std::strstr(v, "Microsoft") != nullptr;
    }
    std::string sock;
    if (disp[0] == ':') {
        sock = "/tmp/.X11-unix/X" + std::string(disp + 1).substr(0, std::string(disp + 1).find('.'));
    }
    struct stat st;
    if (!sock.empty() && stat(sock.c_str(), &st) != 0) {
        std::fprintf(stderr, "  the X socket %s does not exist: no X server on that display.\n", sock.c_str());
        if (wsl) {
            std::fprintf(stderr, "  WSL2: WSLg is not running or not mounted (/tmp/.X11-unix should link to /mnt/wslg/.X11-unix).\n"
                                 "  From Windows: `wsl --shutdown`, reopen the distro; check `wsl --version` lists WSLg\n"
                                 "  and .wslconfig does not set guiApplications=false.\n");
        }
    } else if (!sock.empty()) {
        std::fprintf(stderr, "  %s exists but the server did not accept the connection (not running, or no access:\n"
                             "  XAUTHORITY / xhost).%s\n", sock.c_str(),
                     wsl ? " WSL2: a stale WSLg session; `wsl --shutdown` from Windows restarts it." : "");
    } else {
        std::fprintf(stderr, "  a remote / TCP display: check that it is reachable and accepts this client.\n");
    }
}

#define D ((Display*)dpy)
#define ED ((EGLDisplay)edpy)

/* Where the window opens: centred on one monitor. The X root can span several monitors with gaps between
 * them (WSLg with two screens: 0,0 is in a gap, so a window there opened half off-screen). libXrandr is
 * loaded at run time (no build dependency); the monitor is the primary one, else the one under the pointer,
 * else the first. Without RandR (or with one monitor) the root itself is the monitor. */
struct PortMonitor {
    Atom name;
    Bool primary, automatic;
    int noutput, x, y, width, height, mwidth, mheight;
    unsigned long* outputs;
};
static void pick_monitor(Display* d, int scr, int* mx, int* my, int* mw, int* mh) {
    *mx = 0;
    *my = 0;
    *mw = DisplayWidth(d, scr);
    *mh = DisplayHeight(d, scr);
    void* lib = dlopen("libXrandr.so.2", RTLD_NOW | RTLD_LOCAL);
    if (lib == nullptr) {
        return;
    }
    auto get = (PortMonitor * (*)(Display*, Window, Bool, int*)) dlsym(lib, "XRRGetMonitors");
    auto fre = (void (*)(PortMonitor*))dlsym(lib, "XRRFreeMonitors");
    int n = 0;
    PortMonitor* m = (get != nullptr && fre != nullptr) ? get(d, RootWindow(d, scr), True, &n) : nullptr;
    if (m != nullptr && n > 0) {
        int pick = -1;
        for (int i = 0; i < n && pick < 0; i++) {
            if (m[i].primary) {
                pick = i;
            }
        }
        Window r, c;
        int px, py, wx, wy;
        unsigned mask;
        if (pick < 0 && XQueryPointer(d, RootWindow(d, scr), &r, &c, &px, &py, &wx, &wy, &mask)) {
            for (int i = 0; i < n && pick < 0; i++) {
                if (px >= m[i].x && px < m[i].x + m[i].width && py >= m[i].y && py < m[i].y + m[i].height) {
                    pick = i;
                }
            }
        }
        if (pick < 0) {
            pick = 0;
        }
        *mx = m[pick].x;
        *my = m[pick].y;
        *mw = m[pick].width;
        *mh = m[pick].height;
    }
    if (m != nullptr) {
        fre(m);
    }
    dlclose(lib);
}

bool LiveX11::open(uint32_t width, uint32_t height, const char* title, int vsync) {
    w = width;
    h = height;
    const char* disp = getenv("DISPLAY");
    if (disp == nullptr || *disp == '\0') {
        std::fprintf(stderr, "%s: DISPLAY is not set: the window needs an X server.\n"
                             "  WSL2: WSLg provides one at DISPLAY=:0 (export DISPLAY=:0; WSLg must be on: `wsl --version`\n"
                             "  on Windows lists it; .wslconfig guiApplications=true). Elsewhere start X or use ssh -X.\n", tag);
        return false;
    }
    dpy = XOpenDisplay(nullptr);
    if (dpy == nullptr) {
        std::fprintf(stderr, "%s: cannot open the X display DISPLAY=%s.\n", tag, disp);
        explain_display(disp);
        return false;
    }
    int scr = DefaultScreen(D);
    int mx, my, mw, mh;
    pick_monitor(D, scr, &mx, &my, &mw, &mh);
    /* a window bigger than the monitor shrinks to fit it, its aspect kept (16:9 or 4:3, plan 39) */
    if (w > (uint32_t)mw || h > (uint32_t)mh) {
        const double f = std::min((double)mw / w, (double)mh / h);
        const uint32_t w0 = w, h0 = h;
        w = std::max<uint32_t>(320, (uint32_t)(w0 * f));
        h = std::max<uint32_t>(240, (uint32_t)((double)w * h0 / w0));
    }
    int x = mx + std::max(0, (mw - (int)w) / 2), y = my + std::max(0, (mh - (int)h) / 2);
    win = XCreateSimpleWindow(D, RootWindow(D, scr), x, y, w, h, 0, BlackPixel(D, scr), BlackPixel(D, scr));
    XStoreName(D, win, title);
    /* resizable (run 861): the frame is letterboxed at 4:3 into whatever size the window has (viewport()) */
    XSizeHints* sh = XAllocSizeHints();
    sh->flags = PMinSize | PPosition | USPosition;
    sh->x = x;
    sh->y = y;
    sh->min_width = 320;
    sh->min_height = 240;
    XSetWMNormalHints(D, win, sh);
    XFree(sh);
    XSelectInput(D, win, KeyPressMask | KeyReleaseMask | StructureNotifyMask | FocusChangeMask | ExposureMask);
    Atom del = XInternAtom(D, "WM_DELETE_WINDOW", 0);
    wmDelete = del;
    XSetWMProtocols(D, win, &del, 1);
    int supported = 0;
    XkbSetDetectableAutoRepeat(D, 1, &supported); /* no fake KeyRelease while a key is held */
    XMapRaised(D, win);
    XFlush(D);

    edpy = eglGetDisplay((EGLNativeDisplayType)D);
    EGLint maj, min;
    if (edpy == EGL_NO_DISPLAY || !eglInitialize(ED, &maj, &min)) {
        std::fprintf(stderr, "%s: eglInitialize failed on the X display (0x%x): no usable GL driver for it;\n"
                             "  try software GL (play.sh -S, or LIBGL_ALWAYS_SOFTWARE=1)\n", tag, eglGetError());
        return false;
    }
    eglBindAPI(EGL_OPENGL_API);
    const EGLint cfgAttr[] = { EGL_SURFACE_TYPE, EGL_WINDOW_BIT, EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8,
                               EGL_DEPTH_SIZE, 24, EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT, EGL_NONE };
    EGLConfig cfg;
    EGLint n = 0;
    if (!eglChooseConfig(ED, cfgAttr, &cfg, 1, &n) || n == 0) {
        std::fprintf(stderr, "%s: no EGL window config (RGB8 + depth 24, desktop GL); try software GL "
                             "(play.sh -S, or LIBGL_ALWAYS_SOFTWARE=1)\n", tag);
        return false;
    }
    ctx = eglCreateContext(ED, cfg, EGL_NO_CONTEXT, nullptr);
    surf = eglCreateWindowSurface(ED, cfg, (EGLNativeWindowType)win, nullptr);
    if (ctx == EGL_NO_CONTEXT || surf == EGL_NO_SURFACE || !eglMakeCurrent(ED, (EGLSurface)surf, (EGLSurface)surf, (EGLContext)ctx)) {
        std::fprintf(stderr, "%s: EGL context / window surface failed (0x%x); try software GL (play.sh -S, "
                             "or LIBGL_ALWAYS_SOFTWARE=1)\n", tag, eglGetError());
        return false;
    }
    /* 0: frames are shown as they arrive (the game paces itself); 1: each swap waits for the display */
    eglSwapInterval(ED, vsync);
    std::printf("%s: %ux%u window, EGL %d.%d, %s / %s%s\n", tag, w, h, maj, min, (const char*)glGetString(GL_RENDERER),
                (const char*)glGetString(GL_VERSION), vsync ? ", vsync" : "");
    return true;
}

void LiveX11::swap() {
    eglSwapBuffers(ED, (EGLSurface)surf);
}

void LiveX11::setVsync(int interval) {
    eglSwapInterval(ED, interval);
}

void LiveX11::black() {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDisable(GL_SCISSOR_TEST);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
}

void LiveX11::setTitle(const char* title) {
    XStoreName(D, win, title);
}

int LiveX11::fd() const {
    return ConnectionNumber(D);
}

void LiveX11::viewport(uint32_t* x, uint32_t* y, uint32_t* vw, uint32_t* vh) const {
    *vw = w;
    *vh = w * 3 / 4;
    if (*vh > h) {
        *vh = h;
        *vw = h * 4 / 3;
    }
    *x = (w - *vw) / 2;
    *y = (h - *vh) / 2;
}

void LiveX11::toggleFullscreen() {
    fullscreen = !fullscreen;
    XEvent ev = {};
    ev.xclient.type = ClientMessage;
    ev.xclient.window = win;
    ev.xclient.message_type = XInternAtom(D, "_NET_WM_STATE", 0);
    ev.xclient.format = 32;
    ev.xclient.data.l[0] = fullscreen ? 1 : 0; /* _NET_WM_STATE_ADD / _REMOVE */
    ev.xclient.data.l[1] = (long)XInternAtom(D, "_NET_WM_STATE_FULLSCREEN", 0);
    ev.xclient.data.l[3] = 1; /* a normal application */
    XSendEvent(D, RootWindow(D, DefaultScreen(D)), 0, SubstructureRedirectMask | SubstructureNotifyMask, &ev);
    XFlush(D);
}

bool LiveX11::sendKey(const char* keysymName, bool down) {
    KeySym ks = XStringToKeysym(keysymName);
    if (ks == NoSymbol) {
        return false;
    }
    XEvent ev = {};
    ev.xkey.type = down ? KeyPress : KeyRelease;
    ev.xkey.display = D;
    ev.xkey.window = win;
    ev.xkey.root = DefaultRootWindow(D);
    ev.xkey.keycode = XKeysymToKeycode(D, ks);
    ev.xkey.same_screen = 1;
    XSendEvent(D, win, 1, down ? KeyPressMask : KeyReleaseMask, &ev);
    XFlush(D);
    return true;
}

/* ---------------- input ---------------- */

void LiveInput::key(const char* name, bool isDown) {
    port_input_key(name, isDown ? 1 : 0);
}

void LiveInput::releaseAll() {
    port_input_release_keys();
}

void LiveInput::openJoystick(const char* path) {
    pads.open(path);
}

void LiveInput::pollJoystick() {
    pads.poll();
    if (menu != nullptr) {
        menu->tick();
    }
}

void LiveInput::allPads(LivePad out[LIVE_PADS]) const {
    PortN64Pad p[PORT_SETTINGS_PLAYERS];
    port_input_pads(port_settings(), p);
    for (int i = 0; i < LIVE_PADS; i++) {
        out[i] = LivePad{};
        if (i < PORT_SETTINGS_PLAYERS) {
            out[i].button = p[i].button;
            out[i].stick_x = p[i].stick_x;
            out[i].stick_y = p[i].stick_y;
            out[i].connected = p[i].connected;
        }
    }
}

LivePad LiveInput::pad() const {
    LivePad p[LIVE_PADS];
    allPads(p);
    return p[0];
}

int live_pump(LiveX11& w, LiveInput& in, uint32_t step) {
    int n = 0;
    while (XPending((Display*)w.dpy) > 0) {
        XEvent ev;
        XNextEvent((Display*)w.dpy, &ev);
        n++;
        if (ev.type == KeyPress || ev.type == KeyRelease) {
            KeySym ks = XLookupKeysym(&ev.xkey, 0);
            const char* name = XKeysymToString(ks);
            bool down = ev.type == KeyPress;
            if (name == nullptr) {
                /* no name: nothing is bound to it */
            } else if (in.menu != nullptr && (in.menu->isOpen() || (down && ks == XK_F1)) && ks != XK_F11) {
                if (!in.menu->isOpen()) {
                    in.menu->toggle();
                } else {
                    in.menu->key(name, down);
                }
            } else if (down && ks == XK_Escape) {
                in.quit = true;
            } else {
                in.key(name, down);
            }
            if (ev.xkey.send_event) {
                std::printf("%s: synthetic %s %s (step %u)\n", w.tag, XKeysymToString(ks),
                            ev.type == KeyPress ? "down" : "up", step);
            }
            if (ev.type == KeyPress && ks == XK_F3) {
                in.perfToggle = true;
            }
            if (ev.type == KeyPress && ks == XK_F11) {
                /* WSLg maps the window again: no stream may be playing then (live_audio.h, run 867) */
                live_audio_suspend(2500);
                w.toggleFullscreen();
            }
        } else if (ev.type == ConfigureNotify) {
            w.w = (uint32_t)std::max(1, ev.xconfigure.width);
            w.h = (uint32_t)std::max(1, ev.xconfigure.height);
        } else if (ev.type == ClientMessage && (unsigned long)ev.xclient.data.l[0] == w.wmDelete) {
            in.quit = true;
        } else if (ev.type == FocusOut) {
            in.releaseAll();
        }
    }
    return n;
}
