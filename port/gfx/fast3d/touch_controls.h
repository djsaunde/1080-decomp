/* port/gfx/fast3d: on-screen touch controls for phones (Android; plan 39). Built only with PORT_TOUCH (the Android
 * host and the Linux check of it, port/android/linux-gles-check.sh): no desktop build compiles this.
 *
 * A semi-transparent N64 pad drawn over the frame (the whole window: letterboxed or widescreen alike): an analog
 * stick on the left (it centres where the thumb lands, or on its ring when the thumb lands there), Z and L above it;
 * A, B, the four C buttons, R and START on the right; a gear (top left) that opens / closes the
 * settings menu, which is then driven by touch (SettingsMenu::tap / scroll: tap a page, a row, a value's left / right
 * half; drag to scroll; tap outside the menu to close it). Multi-touch: every finger counts; a finger may slide from
 * one button to another. Controller 1 gets the pad through port_input_set_touch (input_map.h): the buttons OR'd into
 * the keys' / gamepads', the stick over theirs while a thumb is on it.
 *
 * [touch] controls (settings.h): 0 off; 1 (Android's default) shown while no gamepad is in use: hidden when a
 * gamepad is connected at start or one is used (a button, a stick / trigger past half), shown again at the next touch
 * and whenever no gamepad is connected; 2 always. opacity / size in percent, set on the menu's Window page.
 *
 * Coordinates: window pixels, the top-left corner (0, 0), as SDL's touch events (normalised) times the window's
 * drawable size. GL: OpenGL ES 3.0 (#version 300 es), one program, one buffer of coloured triangles, drawn into the
 * default framebuffer after the frame (and the PNG of the frame, tests); every GL state it changes is restored. */
#ifndef PORT_GFX_FAST3D_TOUCH_CONTROLS_H
#define PORT_GFX_FAST3D_TOUCH_CONTROLS_H

#ifdef PORT_TOUCH

#include <cstdint>
#include <string>
#include <vector>

class SettingsMenu;

class TouchControls {
  public:
    enum Kind { DOWN, MOVE, UP };
    SettingsMenu* menu = nullptr; /* the gear opens it; while it is open the fingers drive it */

    /* the window's drawable size (each frame; the layout follows it) */
    void resize(uint32_t w, uint32_t h);
    /* a finger went down / moved / went up, at window pixels */
    void finger(int64_t id, Kind kind, float x, float y);
    /* a key was pressed (a keyboard is in use: like a gamepad, it hides the controls in mode 1) */
    void keyUsed();
    /* each input poll, after the gamepads' states are set (port_input_set_gamepad): visibility, then the pad into
     * port_input_set_touch */
    void poll();
    /* GL: the controls over the frame in the default framebuffer, if shown and the menu is closed */
    void draw();
    bool visible() const;
    /* tests (PORT_NATIVE_TOUCH_INJECT "@name"): a control's centre and radius in window pixels; names: stick a b z l
     * r start cu cd cl cr gear */
    bool where(const std::string& name, float* x, float* y, float* r) const;

  private:
    struct Ctl {
        const char* name;
        const char* label;
        unsigned short bits; /* OSContPad; 0: the stick / the gear */
        float x, y, r;       /* window pixels */
        uint8_t rgb[3];
        int arrow;           /* C buttons: 0 up, 1 down, 2 left, 3 right; -1 none */
    };
    struct Finger {
        int64_t id;
        float x, y;
        int role;     /* 0 buttons (whatever it is on), 1 the stick, 2 the menu's, 3 the gear's (ignored until up) */
        float sx, sy; /* the menu: where it went down; the stick: its origin */
        float anchorY;
        bool moved;
    };
    void layout();
    const Ctl* hit(float x, float y, float slack) const;
    void menuFinger(Finger& f, Kind kind, float x, float y);

    uint32_t mW = 0, mH = 0;
    int mSize = -1; /* the size the layout was made for */
    std::vector<Ctl> mCtl;
    std::vector<Finger> mFingers;
    bool mPadMode = false;  /* mode 1: a gamepad / keyboard is in use (hidden) */
    int mLastConnected = -1;
    bool mStickActive = false;
    float mStickX = 0, mStickY = 0; /* the stick's knob, -1..1 */
    unsigned short mButtons = 0;
    /* buttons a finger went down on, pressed for at least the next tap_polls() polls (one game step's polls + 1): a
     * quick tap (down and up between two polls, or between two of the game's pad reads, one per 30 Hz step while
     * the polls run at the frame rate) still reaches the game. Counted in polls, not time: a headless run's steps
     * take no wall-clock time */
    unsigned short mTapped = 0;
    int mTapPolls = 0;
    /* GL */
    unsigned mProg = 0, mVao = 0, mVbo = 0;
    int mLocWin = -1;
    bool mBroken = false;
};

#endif
#endif
