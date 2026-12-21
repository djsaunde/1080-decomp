/* port/gfx/fast3d: draws the settings menu's image over the window's frame (settings_menu.h, plan 27).
 * One texture behind a read framebuffer, blitted (nearest, integer scale when it fits) to the default
 * framebuffer's centre: no shader, no blending, nothing of Fast3D's GL state is touched but the framebuffer
 * bindings and the scissor test, which are restored. GL 3.0 (glBlitFramebuffer); no window-system code, so a
 * Windows host uses it as is. */
#include "menu_overlay_gl.h"

#include <algorithm>

#include "port_gl.h"

namespace {
GLuint sTex, sFbo;
}

void menu_overlay_rect(int w, int h, uint32_t winW, uint32_t winH, uint32_t* x, uint32_t* y, uint32_t* dw, uint32_t* dh) {
    /* the largest integer scale that fits, else the largest fit (nearest) */
    float k = std::min((float)winW / (float)w, (float)winH / (float)h);
    if (k >= 1.0f) {
        k = (float)(int)k;
    }
    *dw = (uint32_t)((float)w * k);
    *dh = (uint32_t)((float)h * k);
    *x = (uint32_t)(((int)winW - (int)*dw) / 2);
    *y = (uint32_t)((int)winH - (int)*dh - ((int)winH - (int)*dh) / 2); /* from the top: the draw's centring rounds down from the bottom */
}

void menu_overlay_draw(const uint8_t* rgba, int w, int h, uint32_t winW, uint32_t winH) {
    GLint drawFb = 0, readFb = 0, tex = 0;
    GLboolean scissor = glIsEnabled(GL_SCISSOR_TEST);
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &drawFb);
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &readFb);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &tex);
    if (sTex == 0) {
        glGenTextures(1, &sTex);
        glBindTexture(GL_TEXTURE_2D, sTex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glGenFramebuffers(1, &sFbo);
        glBindFramebuffer(GL_READ_FRAMEBUFFER, sFbo);
        glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, sTex, 0);
    }
    glBindTexture(GL_TEXTURE_2D, sTex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    uint32_t ux, uy, uw, uh;
    menu_overlay_rect(w, h, winW, winH, &ux, &uy, &uw, &uh);
    const int dw = (int)uw, dh = (int)uh, dx = (int)ux;
    const int dy = (int)winH - (int)uy - dh; /* GL's rows run bottom-up */
    glBindFramebuffer(GL_READ_FRAMEBUFFER, sFbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    glDisable(GL_SCISSOR_TEST);
    /* the image's first row is its top: flip into GL's bottom-up window */
    glBlitFramebuffer(0, 0, w, h, dx, dy + dh, dx + dw, dy, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint)readFb);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)drawFb);
    glBindTexture(GL_TEXTURE_2D, (GLuint)tex);
    if (scissor) {
        glEnable(GL_SCISSOR_TEST);
    }
}
