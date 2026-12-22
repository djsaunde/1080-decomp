/* port/gfx/fast3d: on-screen touch controls (touch_controls.h, plan 39). PORT_TOUCH builds only. */
#ifdef PORT_TOUCH

#include "touch_controls.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>

#include "menu_font.h"
#include "menu_overlay_gl.h"
#include "port_gl.h"
#include "settings_menu.h"

extern "C" {
#include "../../input_map.h"
#include "../../settings.h"
}

namespace {

/* OSContPad bits (input_map.c) */
enum : unsigned short {
    B_A = 0x8000, B_B = 0x4000, B_Z = 0x2000, B_START = 0x1000, B_L = 0x0020, B_R = 0x0010,
    C_U = 0x0008, C_D = 0x0004, C_L = 0x0002, C_R = 0x0001
};

/* the layout, in units of a hundredth of the window's height (or half its width, if smaller) at size 100 %:
 * x from the left (side 0) or right (side 1) edge, or the centre (side 2); y up from the bottom */
struct Place {
    const char* name;
    const char* label;
    unsigned short bits;
    int side;
    float x, y, r;
    uint8_t r8, g8, b8;
    int arrow;
};
const Place kPlaces[] = {
    { "stick", "", 0, 0, 24, 36, 16, 200, 200, 210, -1 },
    /* Z (crouch) under the stick: the left thumb rocks down onto it without leaving the stick's side */
    { "z", "Z", B_Z, 0, 24, 9, 7, 170, 170, 180, -1 },
    { "l", "L", B_L, 0, 13, 80, 6, 170, 170, 180, -1 },
    { "gear", "", 0, 0, 30, 90, 4.5f, 200, 200, 210, -1 },
    { "a", "A", B_A, 1, 15, 20, 9, 60, 110, 230, -1 },
    { "b", "B", B_B, 1, 34, 33, 8, 40, 170, 80, -1 },
    { "cu", "", C_U, 1, 17, 66.5f, 4.8f, 230, 190, 40, 0 },
    { "cd", "", C_D, 1, 17, 49.5f, 4.8f, 230, 190, 40, 1 },
    { "cl", "", C_L, 1, 25.5f, 58, 4.8f, 230, 190, 40, 2 },
    { "cr", "", C_R, 1, 8.5f, 58, 4.8f, 230, 190, 40, 3 },
    { "r", "R", B_R, 1, 13, 82, 6, 170, 170, 180, -1 },
    { "start", "START", B_START, 1, 36, 88, 5, 170, 170, 180, -1 },
};
/* a tapped button's shortest press in polls: one game step's frames (fps / 30, plan 27.3) + 1 */
int tap_polls() {
    return std::max(1, (int)std::lround(port_settings()->fps / 30.0)) + 1;
}
const float kSlack = 1.25f;   /* a button's touch radius / its drawn radius */
const float kKnob = 0.45f;    /* the stick's knob radius / its ring's */

const PortSettings* cfg() {
    return port_settings();
}

/* ---- the triangle list ---- */
struct V {
    float x, y;
    uint8_t c[4];
};
struct Mesh {
    std::vector<V> v;
    void tri(float x0, float y0, float x1, float y1, float x2, float y2, const uint8_t* c0, const uint8_t* c1,
             const uint8_t* c2) {
        v.push_back({ x0, y0, { c0[0], c0[1], c0[2], c0[3] } });
        v.push_back({ x1, y1, { c1[0], c1[1], c1[2], c1[3] } });
        v.push_back({ x2, y2, { c2[0], c2[1], c2[2], c2[3] } });
    }
    /* the band between radii r0 and r1, colour ci inside and co outside (r0 = 0: a disc) */
    void band(float cx, float cy, float r0, float r1, const uint8_t* ci, const uint8_t* co) {
        const int n = std::clamp((int)(r1 * 0.6f), 24, 96);
        for (int i = 0; i < n; i++) {
            const float a0 = (float)i * 6.2831853f / n, a1 = (float)(i + 1) * 6.2831853f / n;
            const float c0 = std::cos(a0), s0 = std::sin(a0), c1 = std::cos(a1), s1 = std::sin(a1);
            tri(cx + c0 * r0, cy + s0 * r0, cx + c0 * r1, cy + s0 * r1, cx + c1 * r1, cy + s1 * r1, ci, co, co);
            if (r0 > 0.0f) {
                tri(cx + c0 * r0, cy + s0 * r0, cx + c1 * r1, cy + s1 * r1, cx + c1 * r0, cy + s1 * r0, ci, co, ci);
            }
        }
    }
    /* anti-aliased: a disc / a ring of thickness t, with a one-pixel feather */
    void disc(float cx, float cy, float r, const uint8_t* c) {
        uint8_t z[4] = { c[0], c[1], c[2], 0 };
        band(cx, cy, 0.0f, r - 0.75f, c, c);
        band(cx, cy, r - 0.75f, r + 0.75f, c, z);
    }
    void ring(float cx, float cy, float r, float t, const uint8_t* c) {
        uint8_t z[4] = { c[0], c[1], c[2], 0 };
        band(cx, cy, r - t - 0.75f, r - t + 0.75f, z, c);
        band(cx, cy, r - t + 0.75f, r - 0.75f, c, c);
        band(cx, cy, r - 0.75f, r + 0.75f, c, z);
    }
    void quad(float x0, float y0, float x1, float y1, const uint8_t* c) {
        tri(x0, y0, x1, y0, x1, y1, c, c, c);
        tri(x0, y0, x1, y1, x0, y1, c, c, c);
    }
    /* the menu font, s pixels per font pixel, centred on (cx, cy) */
    void text(const char* s, float cx, float cy, float px, const uint8_t* c) {
        const int n = (int)std::strlen(s);
        const float x0 = cx - (float)n * 8.0f * px / 2.0f, y0 = cy - 8.5f * px;
        for (int i = 0; i < n; i++) {
            unsigned ch = (unsigned char)s[i];
            const unsigned char* g = kMenuFont[(ch < 32 || ch > 126 ? '?' : ch) - 32];
            for (int y = 0; y < 16; y++) {
                for (int x = 0; x < 8; x++) {
                    if (g[y] & (0x80 >> x)) {
                        const float qx = x0 + (float)(i * 8 + x) * px, qy = y0 + (float)y * px;
                        quad(qx, qy, qx + px, qy + px, c);
                    }
                }
            }
        }
    }
};

GLuint compile(GLenum type, const char* src) {
    GLuint sh = glCreateShader(type);
    glShaderSource(sh, 1, &src, nullptr);
    glCompileShader(sh);
    GLint ok = 0;
    glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        GLsizei n = 0;
        glGetShaderInfoLog(sh, sizeof(log), &n, log);
        std::fprintf(stderr, "touch: shader: %.*s\n", (int)n, log);
    }
    return sh;
}

} // namespace

void TouchControls::resize(uint32_t w, uint32_t h) {
    if (w != mW || h != mH) {
        mW = w;
        mH = h;
        mSize = -1;
    }
}

void TouchControls::layout() {
    const int size = std::clamp(cfg()->touch_size, 50, 150);
    if (size == mSize && !mCtl.empty()) {
        return;
    }
    mSize = size;
    mCtl.clear();
    const float u = std::min((float)mH, (float)mW * 0.5f) / 100.0f * (float)size / 100.0f;
    for (const Place& p : kPlaces) {
        Ctl c;
        c.name = p.name;
        c.label = p.label;
        c.bits = p.bits;
        c.r = p.r * u;
        c.x = p.side == 0 ? p.x * u : p.side == 1 ? (float)mW - p.x * u : (float)mW * 0.5f + p.x * u;
        c.y = (float)mH - p.y * u;
        c.rgb[0] = p.r8;
        c.rgb[1] = p.g8;
        c.rgb[2] = p.b8;
        c.arrow = p.arrow;
        mCtl.push_back(c);
    }
}

const TouchControls::Ctl* TouchControls::hit(float x, float y, float slack) const {
    const Ctl* best = nullptr;
    float bestD = 0;
    for (const Ctl& c : mCtl) {
        if (std::strcmp(c.name, "stick") == 0) {
            continue;
        }
        const float d = std::hypot(x - c.x, y - c.y) / c.r;
        if (d <= slack && (best == nullptr || d < bestD)) {
            best = &c;
            bestD = d;
        }
    }
    return best;
}

bool TouchControls::where(const std::string& name, float* x, float* y, float* r) const {
    const_cast<TouchControls*>(this)->layout();
    for (const Ctl& c : mCtl) {
        if (name == c.name) {
            *x = c.x;
            *y = c.y;
            *r = c.r;
            return true;
        }
    }
    return false;
}

bool TouchControls::visible() const {
    const int mode = cfg()->touch;
    if (mode == 2) {
        return true;
    }
    return mode == 1 && (mLastConnected == 0 || !mPadMode);
}

void TouchControls::keyUsed() {
    mPadMode = true;
}

/* the menu (open): a tap selects / changes / pages, a drag scrolls, a tap outside closes it */
void TouchControls::menuFinger(Finger& f, Kind kind, float x, float y) {
    uint32_t dx, dy, dw, dh;
    menu_overlay_rect(SettingsMenu::kW, SettingsMenu::kH, mW, mH, &dx, &dy, &dw, &dh);
    const float sy = (float)dh / SettingsMenu::kH; /* window pixels per menu pixel */
    if (kind == DOWN) {
        f.sx = x;
        f.sy = y;
        f.anchorY = y;
        f.moved = false;
        return;
    }
    if (kind == MOVE) {
        const float row = 16.0f * sy;
        if (std::fabs(y - f.sy) > row * 0.5f || std::fabs(x - f.sx) > row * 0.5f) {
            f.moved = true;
        }
        while (y - f.anchorY >= row) { /* the content follows the finger: down = earlier rows */
            menu->scroll(-1);
            f.anchorY += row;
        }
        while (f.anchorY - y >= row) {
            menu->scroll(1);
            f.anchorY -= row;
        }
        return;
    }
    if (f.moved) {
        return;
    }
    const float mx = (f.sx - (float)dx) / sy, my = (f.sy - (float)dy) / sy;
    if (mx < 0 || my < 0 || mx >= SettingsMenu::kW || my >= SettingsMenu::kH) {
        menu->key("Escape", true); /* outside: close (or cancel a "press a key") */
        return;
    }
    menu->tap((int)mx, (int)my);
}

void TouchControls::finger(int64_t id, Kind kind, float x, float y) {
    if (cfg()->touch == 0 && !(menu != nullptr && menu->isOpen())) {
        return;
    }
    layout();
    auto it = std::find_if(mFingers.begin(), mFingers.end(), [id](const Finger& f) { return f.id == id; });
    if (kind == DOWN) {
        if (it != mFingers.end()) {
            mFingers.erase(it);
        }
        Finger f{ id, x, y, 0, x, y, y, false };
        mPadMode = false; /* the player is on the touch screen */
        if (menu != nullptr && menu->isOpen()) {
            f.role = 2;
            menuFinger(f, DOWN, x, y);
        } else if (cfg()->touch != 0) {
            const Ctl* c = hit(x, y, kSlack);
            const Ctl& st = mCtl[0]; /* the stick */
            const bool stickFree = std::none_of(mFingers.begin(), mFingers.end(), [](const Finger& g) { return g.role == 1; });
            if (c != nullptr && std::strcmp(c->name, "gear") == 0) {
                f.role = 3;
                if (menu != nullptr) {
                    menu->toggle();
                }
            } else if (c != nullptr) {
                mTapped |= c->bits;
                mTapPolls = tap_polls();
            } else if (stickFree && x < (float)mW * 0.5f) {
                f.role = 1;
                /* on the ring: the ring's centre is the origin (a fixed stick); elsewhere the thumb's landing point */
                if (std::hypot(x - st.x, y - st.y) > st.r) {
                    f.sx = x;
                    f.sy = y;
                } else {
                    f.sx = st.x;
                    f.sy = st.y;
                }
            }
        }
        mFingers.push_back(f);
        return;
    }
    if (it == mFingers.end()) {
        return;
    }
    it->x = x;
    it->y = y;
    if (it->role == 2 && menu != nullptr && menu->isOpen() && kind != DOWN) {
        menuFinger(*it, kind, x, y);
    }
    if (kind == UP) {
        mFingers.erase(it);
    }
}

void TouchControls::poll() {
    /* the gamepads: connected, in use */
    int connected = 0;
    bool used = false;
    for (int i = 0; i < PORT_MAX_GAMEPADS; i++) {
        const PortGamepad* g = port_input_gamepad(i);
        if (g == nullptr || !g->connected) {
            continue;
        }
        connected++;
        const int t = 16000;
        used |= g->buttons != 0 || std::abs(g->axis[0]) > t || std::abs(g->axis[1]) > t || std::abs(g->axis[3]) > t ||
                std::abs(g->axis[4]) > t || g->axis[2] > 0 || g->axis[5] > 0 || g->axis[6] != 0 || g->axis[7] != 0;
    }
    if (connected > 0 && (mLastConnected <= 0 || used)) {
        mPadMode = true; /* a gamepad plugged in (or present at start), or one used */
    }
    mLastConnected = connected;
    layout();

    PortTouchPad tp = {};
    mButtons = 0;
    mStickActive = false;
    if (visible()) {
        mButtons = mTapped;
        const Ctl& st = mCtl[0];
        for (const Finger& f : mFingers) {
            if (f.role == 1) {
                float kx = (f.x - f.sx) / st.r, ky = (f.y - f.sy) / st.r;
                const float m = std::hypot(kx, ky);
                if (m > 1.0f) {
                    kx /= m;
                    ky /= m;
                }
                mStickActive = true;
                mStickX = kx;
                mStickY = ky;
            } else if (f.role == 0) {
                const Ctl* c = hit(f.x, f.y, kSlack);
                if (c != nullptr) {
                    mButtons |= c->bits;
                }
            }
        }
        tp.button = mButtons;
        tp.stick_active = mStickActive ? 1 : 0;
        tp.axis_x = (int)std::lround(mStickX * 32767.0f);
        tp.axis_y = (int)std::lround(mStickY * 32767.0f); /* down positive, as a gamepad's */
    }
    if (mTapPolls > 0 && --mTapPolls == 0) {
        mTapped = 0;
    }
    port_input_set_touch(&tp);
}

void TouchControls::draw() {
    if (!visible() || mBroken || mW == 0 || (menu != nullptr && menu->isOpen())) {
        return;
    }
    layout();
    if (mProg == 0) {
        static const char* vs = "#version 300 es\n"
                                "in vec2 aPos;\n"
                                "in vec4 aCol;\n"
                                "uniform vec2 uWin;\n"
                                "out vec4 vCol;\n"
                                "void main() {\n"
                                "    gl_Position = vec4(aPos.x / uWin.x * 2.0 - 1.0, 1.0 - aPos.y / uWin.y * 2.0, 0.0, 1.0);\n"
                                "    vCol = aCol;\n"
                                "}\n";
        static const char* fs = "#version 300 es\n"
                                "precision mediump float;\n"
                                "in vec4 vCol;\n"
                                "out vec4 oColor;\n"
                                "void main() { oColor = vCol; }\n";
        GLuint v = compile(GL_VERTEX_SHADER, vs), f = compile(GL_FRAGMENT_SHADER, fs);
        mProg = glCreateProgram();
        glAttachShader(mProg, v);
        glAttachShader(mProg, f);
        glBindAttribLocation(mProg, 0, "aPos");
        glBindAttribLocation(mProg, 1, "aCol");
        glLinkProgram(mProg);
        glDeleteShader(v);
        glDeleteShader(f);
        GLint ok = 0;
        glGetProgramiv(mProg, GL_LINK_STATUS, &ok);
        if (!ok) {
            std::fprintf(stderr, "touch: the controls' program failed to link: no touch controls drawn\n");
            mBroken = true;
            return;
        }
        mLocWin = glGetUniformLocation(mProg, "uWin");
        GLuint vao = 0, vbo = 0;
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        mVao = vao;
        mVbo = vbo;
    }

    /* the triangles */
    const float op = (float)std::clamp(cfg()->touch_opacity, 10, 100) / 100.0f;
    auto col = [op](const uint8_t* rgb, float a, uint8_t* out) {
        out[0] = rgb[0];
        out[1] = rgb[1];
        out[2] = rgb[2];
        out[3] = (uint8_t)std::lround(std::clamp(a * op, 0.0f, 1.0f) * 255.0f);
    };
    static const uint8_t kWhite[3] = { 255, 255, 255 }, kDark[3] = { 20, 20, 28 };
    Mesh m;
    uint8_t fill[4], line[4], lab[4], dark[4];
    for (const Ctl& c : mCtl) {
        const bool down = (c.bits & mButtons) != 0;
        if (std::strcmp(c.name, "stick") == 0) {
            col(c.rgb, 0.18f, fill);
            col(c.rgb, 0.75f, line);
            col(kDark, 0.4f, dark);
            m.disc(c.x, c.y, c.r, fill);
            m.ring(c.x, c.y, c.r + std::max(2.0f, c.r * 0.045f), std::max(2.0f, c.r * 0.045f), dark);
            m.ring(c.x, c.y, c.r, std::max(2.0f, c.r * 0.06f), line);
            float kx = c.x, ky = c.y;
            if (mStickActive) {
                for (const Finger& f : mFingers) {
                    if (f.role == 1) {
                        kx = f.sx + mStickX * c.r;
                        ky = f.sy + mStickY * c.r;
                        if (std::hypot(f.sx - c.x, f.sy - c.y) > 1.0f) { /* a floating origin: its ring there */
                            col(c.rgb, 0.5f, line);
                            m.ring(f.sx, f.sy, c.r, std::max(2.0f, c.r * 0.04f), line);
                        }
                    }
                }
            }
            col(c.rgb, mStickActive ? 0.85f : 0.55f, fill);
            m.disc(kx, ky, c.r * kKnob + std::max(2.0f, c.r * 0.04f), dark);
            m.disc(kx, ky, c.r * kKnob, fill);
            continue;
        }
        if (std::strcmp(c.name, "gear") == 0) {
            col(kDark, 0.45f, dark);
            m.disc(c.x, c.y, c.r * 1.08f, dark);
            col(c.rgb, 0.8f, line);
            m.ring(c.x, c.y, c.r * 0.78f, c.r * 0.34f, line);
            for (int k = 0; k < 8; k++) {
                const float a = (float)k * 0.785398f, ca = std::cos(a), sa = std::sin(a);
                const float r0 = c.r * 0.6f, r1 = c.r, hw = c.r * 0.16f;
                /* a tooth: a quad along the radius */
                const float px = -sa * hw, py = ca * hw;
                m.tri(c.x + ca * r0 + px, c.y + sa * r0 + py, c.x + ca * r1 + px, c.y + sa * r1 + py,
                      c.x + ca * r1 - px, c.y + sa * r1 - py, line, line, line);
                m.tri(c.x + ca * r0 + px, c.y + sa * r0 + py, c.x + ca * r1 - px, c.y + sa * r1 - py,
                      c.x + ca * r0 - px, c.y + sa * r0 - py, line, line, line);
            }
            continue;
        }
        col(c.rgb, down ? 0.85f : 0.35f, fill);
        col(c.rgb, 0.9f, line);
        col(kDark, 0.45f, dark);
        const float t = std::max(2.0f, c.r * 0.08f);
        m.disc(c.x, c.y, c.r, fill);
        m.ring(c.x, c.y, c.r + t * 0.75f, t * 0.75f, dark); /* a dark edge: the ring shows on snow too */
        m.ring(c.x, c.y, c.r, t, line);
        if (c.arrow >= 0) {
            col(kDark, 0.9f, dark);
            const float a = c.r * 0.45f;
            static const float kDir[4][2] = { { 0, -1 }, { 0, 1 }, { -1, 0 }, { 1, 0 } };
            const float ux = kDir[c.arrow][0], uy = kDir[c.arrow][1];
            m.tri(c.x + ux * a, c.y + uy * a, c.x - ux * a * 0.6f - uy * a * 0.8f, c.y - uy * a * 0.6f + ux * a * 0.8f,
                  c.x - ux * a * 0.6f + uy * a * 0.8f, c.y - uy * a * 0.6f - ux * a * 0.8f, dark, dark, dark);
        } else if (c.label[0] != '\0') {
            const int n = (int)std::strlen(c.label);
            const float px = std::max(1.0f, std::floor(std::min(c.r * 1.5f / (8.0f * (float)n), c.r * 0.9f / 9.0f)));
            col(kDark, 0.7f, dark);
            m.text(c.label, c.x + px * 0.75f, c.y + px * 0.75f, px, dark); /* a shadow */
            col(kWhite, 1.0f, lab);
            m.text(c.label, c.x, c.y, px, lab);
        }
    }

    /* the GL state this changes, restored after */
    GLint prevProg = 0, prevVao = 0, prevBuf = 0, prevDraw = 0, prevVp[4], src[2], dst[2], eq[2];
    glGetIntegerv(GL_CURRENT_PROGRAM, &prevProg);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &prevVao);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &prevBuf);
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &prevDraw);
    glGetIntegerv(GL_VIEWPORT, prevVp);
    glGetIntegerv(GL_BLEND_SRC_RGB, &src[0]);
    glGetIntegerv(GL_BLEND_SRC_ALPHA, &src[1]);
    glGetIntegerv(GL_BLEND_DST_RGB, &dst[0]);
    glGetIntegerv(GL_BLEND_DST_ALPHA, &dst[1]);
    glGetIntegerv(GL_BLEND_EQUATION_RGB, &eq[0]);
    glGetIntegerv(GL_BLEND_EQUATION_ALPHA, &eq[1]);
    const GLboolean blend = glIsEnabled(GL_BLEND), depth = glIsEnabled(GL_DEPTH_TEST),
                    scissor = glIsEnabled(GL_SCISSOR_TEST), cull = glIsEnabled(GL_CULL_FACE),
                    stencil = glIsEnabled(GL_STENCIL_TEST);
    GLboolean colorMask[4];
    glGetBooleanv(GL_COLOR_WRITEMASK, colorMask);

    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    glViewport(0, 0, (GLsizei)mW, (GLsizei)mH);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_STENCIL_TEST);
    glEnable(GL_BLEND);
    glBlendEquationSeparate(GL_FUNC_ADD, GL_FUNC_ADD);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glUseProgram(mProg);
    glUniform2f(mLocWin, (float)mW, (float)mH);
    glBindVertexArray(mVao);
    glBindBuffer(GL_ARRAY_BUFFER, mVbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(m.v.size() * sizeof(V)), m.v.data(), GL_STREAM_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(V), (const void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(V), (const void*)offsetof(V, c));
    glDrawArrays(GL_TRIANGLES, 0, (GLsizei)m.v.size());

    glBindVertexArray((GLuint)prevVao);
    glBindBuffer(GL_ARRAY_BUFFER, (GLuint)prevBuf);
    glUseProgram((GLuint)prevProg);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)prevDraw);
    glViewport(prevVp[0], prevVp[1], prevVp[2], prevVp[3]);
    glBlendEquationSeparate((GLenum)eq[0], (GLenum)eq[1]);
    glBlendFuncSeparate((GLenum)src[0], (GLenum)dst[0], (GLenum)src[1], (GLenum)dst[1]);
    glColorMask(colorMask[0], colorMask[1], colorMask[2], colorMask[3]);
    (blend ? glEnable : glDisable)(GL_BLEND);
    (depth ? glEnable : glDisable)(GL_DEPTH_TEST);
    (scissor ? glEnable : glDisable)(GL_SCISSOR_TEST);
    (cull ? glEnable : glDisable)(GL_CULL_FACE);
    (stencil ? glEnable : glDisable)(GL_STENCIL_TEST);
}

#endif
