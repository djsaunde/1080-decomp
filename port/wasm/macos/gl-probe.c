/* port/wasm/macos/gl-probe.c (plan 30, CI): does this Mac give the OpenGL context the macOS host asks for?
 * The same SDL2 attributes as live_window_sdl.cpp (4.1 core, forward-compatible, 24-bit depth, double buffer)
 * plus a 4x multisample framebuffer object (the MSAA extra); prints the driver's strings and exits 0 when the
 * context is 4.1 core and a 4x MSAA renderbuffer completes. Built universal next to the app; CI runs each slice
 * (the Intel runner natively, the arm64 runner's x86_64 slice under Rosetta) as far as the runner has a display.
 *   clang -arch arm64 -arch x86_64 gl-probe.c $(sdl2-config --cflags --static-libs) -framework OpenGL */
#define GL_SILENCE_DEPRECATION 1
#include <SDL.h>
#include <OpenGL/gl3.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv) {
    (void)argc; (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        printf("gl-probe: SDL_Init: %s\n", SDL_GetError());
        return 2;
    }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_Window *w = SDL_CreateWindow("gl-probe", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, 320, 240,
                                     SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (w == NULL) {
        printf("gl-probe: SDL_CreateWindow: %s\n", SDL_GetError());
        return 2;
    }
    SDL_GLContext c = SDL_GL_CreateContext(w);
    if (c == NULL) {
        printf("gl-probe: SDL_GL_CreateContext: %s\n", SDL_GetError());
        return 1;
    }
    GLint major = 0, minor = 0, samples = 0, profile = 0;
    glGetIntegerv(GL_MAJOR_VERSION, &major);
    glGetIntegerv(GL_MINOR_VERSION, &minor);
    glGetIntegerv(GL_MAX_SAMPLES, &samples);
    glGetIntegerv(GL_CONTEXT_PROFILE_MASK, &profile);
    printf("gl-probe: vendor   %s\n", (const char *)glGetString(GL_VENDOR));
    printf("gl-probe: renderer %s\n", (const char *)glGetString(GL_RENDERER));
    printf("gl-probe: version  %s (%d.%d, %s profile)\n", (const char *)glGetString(GL_VERSION), major, minor,
           (profile & GL_CONTEXT_CORE_PROFILE_BIT) ? "core" : "not core");
    printf("gl-probe: GLSL     %s\n", (const char *)glGetString(GL_SHADING_LANGUAGE_VERSION));
    printf("gl-probe: max samples %d\n", samples);

    /* the MSAA path: a 4x colour + depth renderbuffer pair, resolved by a blit */
    GLuint fb, rb[2];
    glGenFramebuffers(1, &fb);
    glBindFramebuffer(GL_FRAMEBUFFER, fb);
    glGenRenderbuffers(2, rb);
    glBindRenderbuffer(GL_RENDERBUFFER, rb[0]);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, 4, GL_RGBA8, 320, 240);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, rb[0]);
    glBindRenderbuffer(GL_RENDERBUFFER, rb[1]);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, 4, GL_DEPTH_COMPONENT24, 320, 240);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, rb[1]);
    GLenum st = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    glClearColor(0.25f, 0.5f, 0.75f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, fb);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    glBlitFramebuffer(0, 0, 320, 240, 0, 0, 320, 240, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    GLenum err = glGetError();
    printf("gl-probe: 4x MSAA framebuffer %s, glGetError 0x%x\n",
           st == GL_FRAMEBUFFER_COMPLETE ? "complete" : "INCOMPLETE", err);

    int ok = (major > 4 || (major == 4 && minor >= 1)) && (profile & GL_CONTEXT_CORE_PROFILE_BIT) &&
             st == GL_FRAMEBUFFER_COMPLETE && err == GL_NO_ERROR;
    printf("gl-probe: %s\n", ok ? "OK" : "FAILED");
    SDL_GL_DeleteContext(c);
    SDL_DestroyWindow(w);
    SDL_Quit();
    return ok ? 0 : 1;
}
