//========================================================================
// GLFW 3.6 SDL - www.glfw.org
//------------------------------------------------------------------------
// Copyright (c) 2016 Google Inc.
// Copyright (c) 2016-2019 Camilla Löwy <elmindreda@glfw.org>
// Copyright (c) 2026 Open Launcher Collective
// Copyright (c) 2026 alexytomi <alexytomi101@gmail.com>
//
// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.
//
// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:
//
// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would
//    be appreciated but is not required.
//
// 2. Altered source versions must be plainly marked as such, and must not
//    be misrepresented as being the original software.
//
// 3. This notice may not be removed or altered from any source
//    distribution.
//
//========================================================================

#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h> // Must come BEFORE internal.h as it defines #include <SDL3/SDL.h>

#include "internal.h"

#if defined(_GLFW_SDL3)

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Main-thread only
static _GLFWwindow* sdl_to_glfw_window(SDL_Window *sdl_window) {
    if (!sdl_window)
        return SDL_GetPointerProperty(
            SDL_GetWindowProperties(sdl_window),
            GLFW_SDL_WIN_PROP_NAME, NULL);
    return NULL;
}

static SDL_DisplayMode * sdl_to_glfw_displaymode(_GLFWwindow *window, const GLFWvidmode *best) {
    return window->monitor->sdl3.sdl_display_modes[best - window->monitor->modes];
}

// Main-thread only
static bool window_has_flags(_GLFWwindow* window, Uint64 has_flags) {
    const SDL_WindowFlags window_flags = SDL_GetWindowFlags(window->sdl3.sdl_window);
    return (window_flags & has_flags) != 0;
}

static void applySizeLimits(_GLFWwindow* window, int* width, int* height)
{
    if (window->numer != GLFW_DONT_CARE && window->denom != GLFW_DONT_CARE)
    {
        const float ratio = (float) window->numer / (float) window->denom;
        *height = (int) (*width / ratio);
    }

    if (window->minwidth != GLFW_DONT_CARE)
        *width = _glfw_max(*width, window->minwidth);
    else if (window->maxwidth != GLFW_DONT_CARE)
        *width = _glfw_min(*width, window->maxwidth);

    if (window->minheight != GLFW_DONT_CARE)
        *height = _glfw_min(*height, window->minheight);
    else if (window->maxheight != GLFW_DONT_CARE)
        *height = _glfw_max(*height, window->maxheight);
}

static void fitToMonitor(_GLFWwindow* window)
{
    GLFWvidmode mode;
    int xpos, ypos;
    _glfwGetVideoModeSDL3(window->monitor, &mode);
    _glfwGetMonitorPosSDL3(window->monitor, &xpos, &ypos);
    window->null.width = mode.width;
    window->null.height = mode.height;
}

// Make the specified window and its video mode active on specified monitor or current monitor window if monitor == NULL
//
static void setExclusiveFullscreen(_GLFWwindow* window, _GLFWmonitor *target_monitor)
{
    const SDL_DisplayMode* sdl_mode = NULL;
    if (!target_monitor) target_monitor = window->monitor;
    const GLFWvidmode* best = _glfwChooseVideoMode(target_monitor, &window->videoMode);
    if (!best)
        // In case we found 0 modes, fallback to current one.
        sdl_mode = SDL_GetCurrentDisplayMode(target_monitor->sdl3.sdl_display_id);
    else
        sdl_mode = sdl_to_glfw_displaymode(window, best);
    _glfwSdlCheckError(
        SDL_SetWindowFullscreenMode(window->sdl3.sdl_window, sdl_mode));
    _glfwInputMonitorWindow(target_monitor, window);

    // Apply the set mode.
    _glfwSdlCheckError(SDL_SetWindowFullscreen(window->sdl3.sdl_window, true));
}

static void setBorderlessFullscreen(_GLFWwindow* window) {
    _glfwSdlCheckError(
    SDL_SetWindowFullscreenMode(window->sdl3.sdl_window, NULL));
}

static void enableFullscreen(_GLFWwindow* window)
{
    if (!_glfwSdlCheckError(SDL_SetWindowFullscreen(window->sdl3.sdl_window, true)))
        return;

    _glfwInputMonitorWindow(window->monitor, NULL);
}

static void disableFullscreen(_GLFWwindow* window)
{
    if (!_glfwSdlCheckError(SDL_SetWindowFullscreen(window->sdl3.sdl_window, false)))
        return;

    _glfwInputMonitorWindow(window->monitor, NULL);
}

// Feel free to spam this everywhere, x11_init has a case where it sets error even on
// overall success. We will be taking that one single case and expanding it into how SDL
// handles SDL_GetError(), it may return an error even if overall success.
bool _glfwSdlCheckError(bool succeeded)
{
    const char* error = SDL_GetError();
    if (error && *error)
        _glfwInputError(GLFW_PLATFORM_ERROR, "SDL: %s", error);
    return succeeded;
}

const char* _glfwSdlCheckStringError(const char* value)
{
    if (!value || !*value)
    {
        const char* error = SDL_GetError();
        if (error && *error)
            _glfwInputError(GLFW_PLATFORM_ERROR, "SDL: %s", error);
    }

    return value;
}

SDL_Surface* glfwImageToSDLSurface(const GLFWimage* image, SDL_PixelFormat format)
{
    if (!image || !image->pixels || image->width <= 0 || image->height <= 0)
        return NULL;
    SDL_Surface* result = SDL_CreateSurfaceFrom(
        image->width,
        image->height,
        // While GLFW does always seem to use SDL_PIXELFORMAT_RGBA32, GLFWImage documentation
        // states that the format is function dependent. Therefore the function impl should pass format.
        format,
        image->pixels,
        image->width * 4
    );
    _glfwSdlCheckError(result);
    return result;
}
static bool SDLCALL cursor_event_watch(void *userdata, SDL_Event *e)
{
    if (e->type == SDL_EVENT_WINDOW_MOUSE_ENTER) {
        const _GLFWwindow *GLFWwindow = userdata;
        if (e->window.windowID == SDL_GetWindowID(GLFWwindow->sdl3.sdl_window))
            _glfwSdlCheckError(SDL_SetCursor(GLFWwindow->cursor->sdl3.sdl3_cursor));
    }

    return true; // dont consume the event, just watch
}

void set_SDL_flag(bool enabled, Uint64 sdl_flag_to_add, Uint64* sdl_window_flags) {
    if (enabled) {
        *sdl_window_flags |= sdl_flag_to_add;
    }
}

// Used to determine whether window is hidpi. Hints aren't reliable.
static bool window_has_hidpi(_GLFWwindow *w)
{
    int lw, lh, pw, ph;
    SDL_GetWindowSize(w->sdl3.sdl_window, &lw, &lh);
    SDL_GetWindowSizeInPixels(w->sdl3.sdl_window, &pw, &ph);
    return (lw != pw) || (lh != ph);
}

//////////////////////////////////////////////////////////////////////////
//////                       GLFW platform API                      //////
//////////////////////////////////////////////////////////////////////////


GLFWbool _glfwCreateWindowSDL3(_GLFWwindow* window,
                               const _GLFWwndconfig* wndconfig,
                               const _GLFWctxconfig* ctxconfig,
                               const _GLFWfbconfig* fbconfig) {
    // We ignore whether this says GLFW_EGL_CONTEXT_API because SDL doesn't give you an option to pick. It's automatic.
    // We can't use SDL_HINT_VIDEO_FORCE_EGL cause we have to SDL_Init(SDL_INIT_VIDEO) at glfwInit()
    // because of all the other APIs that are available, pre-window creation.
    if (ctxconfig->source == GLFW_OSMESA_CONTEXT_API) {
        _glfwInputError(GLFW_FEATURE_UNAVAILABLE,
            "SDL: OSMesa is not supported. Mesa upstream has dropped support since 25.1.0.\n"
                    "See https://gitlab.freedesktop.org/mesa/mesa/-/commit/027ccd96.\n"
                    "Please use EGL surfaceless.");
        return GLFW_FALSE;
    }

    /*
        GLFW Fullscreen handling is abysmal

        If window->monitor is defined BUT we DONT have to change video modes, do borderless fullscreen
        - SDL_SetWindowPosition to change monitors
        - cursed detection scheme

        If window->monitor is defined BUT we have to change video modes, do exclusive fullscreen
        - Make sure to honor GLFW_REFRESH_RATE with _glfwChooseVideoMode;
        - SDL_SetWindowFullscreen is borderless
        - SDL_SetWindowFullscreenMode has fallbacks that are better than borderless

        if window->monitor isn't defined
        - Yay we don't have to handle what monitor it goes in (xy pos is in stitched virtual desktop coords space)
        - Set XY pos post-window creation

        All have location manipulation post-window creation, which is the one conflict
    */

    Uint64 sdl_window_flags = SDL_UINT64_C(0x0000000000000000);

    // TESTME: Start with hidden, might possibly be weird on some platforms. Probably not, SDL3 bug if it is.
    // This is done so we can request exclusive fullscreen after window creation
    sdl_window_flags |= SDL_WINDOW_HIDDEN;
    // If monitor is not NULL, fullscreen. Whether exclusive or borderless is post-window creation
    if (window->monitor) sdl_window_flags |= SDL_WINDOW_FULLSCREEN;


    // Handle wndconfig (1/2)
    set_SDL_flag(wndconfig->resizable, SDL_WINDOW_RESIZABLE, &sdl_window_flags);
    // visible handled post-window creation
    set_SDL_flag(!wndconfig->decorated, SDL_WINDOW_BORDERLESS, &sdl_window_flags); // inverted
    // focus handled post-window creation
    // autoiconify must be handled as either watch or glfwpollevents or _glfwInputWindowFocus callback (trigger on keyboard focus)
    // floating aka always-on-top handled post-window creation
    set_SDL_flag(wndconfig->maximized, SDL_WINDOW_MAXIMIZED, &sdl_window_flags);
    // centerCursor handled post-creation via SDL_WarpMouseInWindow (requires sdl fork or at least hook for android)
    // focusOnShow must be handled as either watch or glfwpollevents
    // TODO: mousePassthrough must be handled post-creation via SDL_SetWindowMousePassthrough (https://github.com/libsdl-org/SDL/pull/14561/changes)
    // scaleToMonitor == false must be handled via event SDL_EVENT_WINDOW_DISPLAY_CHANGED, this is documented to be Win
    // and X11 only, not worth supporting, setting this to false is stupid, why is it the GLFW default anyway?
    set_SDL_flag(wndconfig->scaleFramebuffer, SDL_WINDOW_HIGH_PIXEL_DENSITY, &sdl_window_flags);
    // now to finish translation for the scaleFramebuffer, SDL_GetWindowSizeInPixels for _glfwGetFrameBufferSizeSDL3
    // and SDL_GetWindowSize for _glfwGetWindowSizeSDL3 (its 1:1 mapping omg)
    // then add handling for SDL_EVENT_WINDOW_RESIZED, SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED to finish
    // softFullscreen handled post-window creation as part of exclusive fullscreen code

    switch (ctxconfig->client) {
        case GLFW_OPENGL_API:
        case GLFW_OPENGL_ES_API:
            // Handle ctxconfig
            int profile = 0;

            if (ctxconfig->client == GLFW_OPENGL_API) {
                if (ctxconfig->profile == GLFW_OPENGL_CORE_PROFILE)
                    profile = SDL_GL_CONTEXT_PROFILE_CORE;
                else if (ctxconfig->profile == GLFW_OPENGL_COMPAT_PROFILE)
                    profile = SDL_GL_CONTEXT_PROFILE_COMPATIBILITY;
            }
            else if (ctxconfig->client == GLFW_OPENGL_ES_API) {
                profile = SDL_GL_CONTEXT_PROFILE_ES;
            }

            // ctxconfig->source handled at start of function as safeguard

            SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, profile);
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, ctxconfig->major);
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, ctxconfig->minor);

            int flags = 0;
            if (ctxconfig->forward) flags |= SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG;

            if (ctxconfig->debug) flags |= SDL_GL_CONTEXT_DEBUG_FLAG;

            SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, flags);
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_NO_ERROR, ctxconfig->noerror);

            if (ctxconfig->release == GLFW_RELEASE_BEHAVIOR_NONE) {
                SDL_GL_SetAttribute(SDL_GL_CONTEXT_RELEASE_BEHAVIOR,SDL_GL_CONTEXT_RELEASE_BEHAVIOR_NONE);
            } else if (ctxconfig->release == GLFW_RELEASE_BEHAVIOR_FLUSH) {
                SDL_GL_SetAttribute(SDL_GL_CONTEXT_RELEASE_BEHAVIOR,SDL_GL_CONTEXT_RELEASE_BEHAVIOR_FLUSH);
            }

            // Handle fbconfig
            SDL_GL_SetAttribute(SDL_GL_RED_SIZE, fbconfig->redBits);
            SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, fbconfig->greenBits);
            SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, fbconfig->blueBits);
            SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, fbconfig->alphaBits);
            SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, fbconfig->depthBits);
            SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, fbconfig->stencilBits);
            SDL_GL_SetAttribute(SDL_GL_ACCUM_RED_SIZE, fbconfig->accumRedBits);
            SDL_GL_SetAttribute(SDL_GL_ACCUM_GREEN_SIZE, fbconfig->accumGreenBits);
            SDL_GL_SetAttribute(SDL_GL_ACCUM_BLUE_SIZE, fbconfig->accumBlueBits);
            SDL_GL_SetAttribute(SDL_GL_ACCUM_ALPHA_SIZE, fbconfig->accumAlphaBits);
            SDL_GL_SetAttribute(SDL_GL_STEREO, fbconfig->stereo);
            SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, fbconfig->samples > 0 ? 1 : 0);
            SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, fbconfig->samples);
            SDL_GL_SetAttribute(SDL_GL_FRAMEBUFFER_SRGB_CAPABLE, fbconfig->sRGB);
            SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, fbconfig->doublebuffer);
            // This may look illegal but GLFW does not handle transparent buffer in any other case except OpenGL
            // so this just preserves that behaviour.
            if (fbconfig->transparent) sdl_window_flags |= SDL_WINDOW_TRANSPARENT;
            if (fbconfig->auxBuffers)
            {
                _glfwInputError(GLFW_FEATURE_UNAVAILABLE,
                    "SDL: GLFW_AUX_BUFFERS are unsupported.");
            }
            break;
        case GLFW_NO_API:
            break;
        default:;
    }

    window->sdl3.sdl_window = SDL_CreateWindow(window->title, wndconfig->width, wndconfig->height, sdl_window_flags);
    if (!_glfwSdlCheckError(window->sdl3.sdl_window)) return GLFW_FALSE;
    // Save the GLFWWindow for use elsewhere
    SDL_SetPointerProperty(SDL_GetWindowProperties(window->sdl3.sdl_window), GLFW_SDL_WIN_PROP_NAME, window);

    // Handle wndconfig (2/2)
    if (wndconfig->visible)
    {
        // This is the verbatim method to do borderless windows as said in the docs, very cursed
        // The docs didn't compare width and height so am not either
        GLFWvidmode mode;
        bool isBorderless = false;
        if (window->monitor && _glfwGetVideoModeSDL3(window->monitor, &mode)) {
            isBorderless = wndconfig->softFullscreen ||
                    (mode.redBits == fbconfig->redBits &&
                    mode.greenBits == fbconfig->greenBits &&
                    mode.blueBits == fbconfig->blueBits &&
                    mode.refreshRate == _glfw.hints.refreshRate);
        }
        // if fullscreen
        if (window->monitor) {
            // if borderless fullscreen (priority)
            if (isBorderless) {
                // This sets what monitor it goes in. Name isn't very intuitive, read its docs.
                SDL_SetWindowPosition(window->sdl3.sdl_window, wndconfig->xpos, wndconfig->ypos);
            }
            // if exclusive fullscreen
            else
            {
                setExclusiveFullscreen(window, window->monitor);
                enableFullscreen(window);

                if (wndconfig->centerCursor)
                    _glfwCenterCursorInContentArea(window);
            }
        }

        // nothing to do for windowed

        _glfwShowWindowSDL3(window);
        if (wndconfig->focused)
            _glfwFocusWindowSDL3(window);
        _glfwSetWindowFloatingSDL3(window, wndconfig->floating);
    }

    // mousePassthrough remains a PR https://github.com/libsdl-org/SDL/pull/14561
    if (wndconfig->mousePassthrough)
        _glfwSetWindowMousePassthroughSDL3(window, GLFW_TRUE);

    return GLFW_TRUE;
}

void _glfwDestroyWindowSDL3(_GLFWwindow* window)
{
    if (window->monitor)
        disableFullscreen(window);

    SDL_DestroyWindow(window->sdl3.sdl_window);

    if (window->context.destroy)
        window->context.destroy(window);
}

void _glfwSetWindowTitleSDL3(_GLFWwindow* window, const char* title)
{
    SDL_SetWindowTitle(window->sdl3.sdl_window, title);
}

void _glfwSetWindowIconSDL3(_GLFWwindow* window, int count, const GLFWimage* images)
{
    SDL_SetWindowIcon(window->sdl3.sdl_window, glfwImageToSDLSurface(images, SDL_PIXELFORMAT_RGBA32));
}

void _glfwSetWindowMonitorSDL3(_GLFWwindow* window,
                               _GLFWmonitor* monitor,
                               int xpos, int ypos,
                               int width, int height,
                               int refreshRate)
{
    // While not in the func docs, this is documented to have the same borderless fullscreen
    // behaviour as glfwCreateWindow in window guide

    // if fullscreen
    if (monitor) {
        GLFWvidmode current_mode;
        _glfwGetVideoModeSDL3(window->monitor, &current_mode);
        bool isBorderless = _glfw.hints.window.softFullscreen ||
                (current_mode.redBits == _glfw.hints.framebuffer.redBits &&
                 current_mode.greenBits == _glfw.hints.framebuffer.greenBits &&
                 current_mode.blueBits == _glfw.hints.framebuffer.blueBits &&
                 current_mode.refreshRate == _glfw.hints.refreshRate);
        // if borderless fullscreen
        if (isBorderless) {
            _glfwSetWindowPosSDL3(window, xpos, ypos);
            setBorderlessFullscreen(window);
            enableFullscreen(window);
        }
        // if exclusive fullscreen
        else {
            // The other platforms kinda ignore refreshRate? Am following the docs description though.
            if (!window->videoMode.refreshRate || window->videoMode.refreshRate == GLFW_DONT_CARE) {
                int old_refresh = window->videoMode.refreshRate;
                window->videoMode.refreshRate = refreshRate;
                setExclusiveFullscreen(window, monitor);
                enableFullscreen(window);
                window->videoMode.refreshRate = old_refresh;
            }
            // The other platforms use window->monitor instead of user provided one too?? Am still following docs?
            setExclusiveFullscreen(window, monitor);
            enableFullscreen(window);
        }
    }
    // windowed
    else
    {
        _glfwSetWindowPosSDL3(window, xpos, ypos);
        _glfwSetWindowSizeSDL3(window, width, height);
    }
}

void _glfwGetWindowPosSDL3(_GLFWwindow* window, int* xpos, int* ypos)
{
    SDL_GetWindowPosition(window->sdl3.sdl_window, xpos, ypos);
}

void _glfwSetWindowPosSDL3(_GLFWwindow* window, int xpos, int ypos)
{
    SDL_SetWindowPosition(window->sdl3.sdl_window, xpos, ypos);
}

void _glfwGetWindowSizeSDL3(_GLFWwindow* window, int* width, int* height)
{
    SDL_GetWindowSize(window->sdl3.sdl_window, width, height);
}

void _glfwSetWindowSizeSDL3(_GLFWwindow* window, int width, int height)
{
    SDL_SetWindowSize(window->sdl3.sdl_window, width, height);
}

void _glfwSetWindowSizeLimitsSDL3(_GLFWwindow* window,
                                  int minwidth, int minheight,
                                  int maxwidth, int maxheight)
{
    SDL_SetWindowMinimumSize(window->sdl3.sdl_window, minwidth, minheight);
    SDL_SetWindowMaximumSize(window->sdl3.sdl_window, maxwidth, maxheight);
}

void _glfwSetWindowAspectRatioSDL3(_GLFWwindow* window, int n, int d)
{

    SDL_SetWindowAspectRatio(window->sdl3.sdl_window, (float) n/d, (float) n/d);
}

void _glfwGetFramebufferSizeSDL3(_GLFWwindow* window, int* width, int* height)
{
    SDL_GetWindowSizeInPixels(window->sdl3.sdl_window, width, height);
}

void _glfwGetWindowFrameSizeSDL3(_GLFWwindow* window,
                                 int* left, int* top,
                                 int* right, int* bottom)
{
    if (window->null.decorated && !window->monitor)
    {
        if (left)
            *left = 1;
        if (top)
            *top = 10;
        if (right)
            *right = 1;
        if (bottom)
            *bottom = 1;
    }
    else
    {
        if (left)
            *left = 0;
        if (top)
            *top = 0;
        if (right)
            *right = 0;
        if (bottom)
            *bottom = 0;
    }
}

void _glfwGetWindowContentScaleSDL3(_GLFWwindow* window, float* xscale, float* yscale)
{
    if (xscale)
        *xscale = 1.f;
    if (yscale)
        *yscale = 1.f;
}

void _glfwIconifyWindowSDL3(_GLFWwindow* window)
{
    if (_glfw.null.focusedWindow == window)
    {
        _glfw.null.focusedWindow = NULL;
        _glfwInputWindowFocus(window, GLFW_FALSE);
    }

    if (!window->null.iconified)
    {
        window->null.iconified = GLFW_TRUE;
        _glfwInputWindowIconify(window, GLFW_TRUE);

        if (window->monitor)
            disableFullscreen(window);
    }
}

void _glfwRestoreWindowSDL3(_GLFWwindow* window)
{
    if (window->null.iconified)
    {
        window->null.iconified = GLFW_FALSE;
        _glfwInputWindowIconify(window, GLFW_FALSE);

        if (window->monitor)
            setExclusiveFullscreen(window, window->monitor);
    }
    else if (window->null.maximized)
    {
        window->null.maximized = GLFW_FALSE;
        _glfwInputWindowMaximize(window, GLFW_FALSE);
    }
}

void _glfwMaximizeWindowSDL3(_GLFWwindow* window)
{
    if (!window->null.maximized)
    {
        window->null.maximized = GLFW_TRUE;
        _glfwInputWindowMaximize(window, GLFW_TRUE);
    }
}

GLFWbool _glfwWindowMaximizedSDL3(_GLFWwindow* window)
{
    return window->null.maximized;
}

GLFWbool _glfwWindowHoveredSDL3(_GLFWwindow* window)
{
    return _glfw.null.xcursor >= window->null.xpos &&
           _glfw.null.ycursor >= window->null.ypos &&
           _glfw.null.xcursor <= window->null.xpos + window->null.width - 1 &&
           _glfw.null.ycursor <= window->null.ypos + window->null.height - 1;
}

GLFWbool _glfwFramebufferTransparentSDL3(_GLFWwindow* window)
{
    return window->null.transparent;
}

void _glfwSetWindowResizableSDL3(_GLFWwindow* window, GLFWbool enabled)
{
    window->null.resizable = enabled;
}

void _glfwSetWindowDecoratedSDL3(_GLFWwindow* window, GLFWbool enabled)
{
    window->null.decorated = enabled;
}

void _glfwSetWindowFloatingSDL3(_GLFWwindow* window, GLFWbool enabled)
{
    window->null.floating = enabled;
}

void _glfwSetWindowMousePassthroughSDL3(_GLFWwindow* window, GLFWbool enabled)
{
    _glfwInputError(GLFW_FEATURE_UNIMPLEMENTED,
    "SDL: This GLFW binary was not compiled with an SDL version supporting mouse passthrough, track this PR https://github.com/libsdl-org/SDL/pull/14561.");
}

float _glfwGetWindowOpacitySDL3(_GLFWwindow* window)
{
    return window->null.opacity;
}

void _glfwSetWindowOpacitySDL3(_GLFWwindow* window, float opacity)
{
    window->null.opacity = opacity;
}

// SDL has no "raw" API
void _glfwSetRawMouseMotionSDL3(_GLFWwindow *window, GLFWbool enabled)
{
}

GLFWbool _glfwRawMouseMotionSupportedSDL3(void)
{
    return GLFW_FALSE;
}

void _glfwShowWindowSDL3(_GLFWwindow* window)
{
    SDL_ShowWindow(window->sdl3.sdl_window);
}

void _glfwRequestWindowAttentionSDL3(_GLFWwindow* window)
{
}

void _glfwHideWindowSDL3(_GLFWwindow* window)
{
    if (_glfw.null.focusedWindow == window)
    {
        _glfw.null.focusedWindow = NULL;
        _glfwInputWindowFocus(window, GLFW_FALSE);
    }

    window->null.visible = GLFW_FALSE;
}

void _glfwFocusWindowSDL3(_GLFWwindow* window)
{
    const SDL_WindowFlags flags = SDL_GetWindowFlags(window->sdl3.sdl_window);

    if (flags & SDL_WINDOW_INPUT_FOCUS)
        return;

    if (!(flags & SDL_WINDOW_HIDDEN))
        return;

    SDL_SetWindowFocusable(window->sdl3.sdl_window, true);

    _glfwInputWindowFocus(window,
        _glfwSdlCheckError(
            SDL_RaiseWindow(window->sdl3.sdl_window)));
}

GLFWbool _glfwWindowFocusedSDL3(_GLFWwindow* window)
{
    *window = *sdl_to_glfw_window(SDL_GetKeyboardFocus());
    return GLFW_TRUE;
}

GLFWbool _glfwWindowIconifiedSDL3(_GLFWwindow* window)
{
    return window_has_flags(window, SDL_WINDOW_MINIMIZED);
}

GLFWbool _glfwWindowVisibleSDL3(_GLFWwindow* window)
{
    return !window_has_flags(window, SDL_WINDOW_HIDDEN);
}

void _glfwPollEventsSDL3(void)
{
    SDL_Event event;
    while (SDL_PollEvent(&event))
    {
        SDL_Window *sdl_window = SDL_GetWindowFromID(event.window.windowID);
        _GLFWwindow *glfw_window = sdl_to_glfw_window(sdl_window);
        // TODO: Implement all of the events...
        // SDL will produce the events based on its backend, we just have to process them into glfw calls for the app
        // The intenal APIs you need are in input.c, they trigger the callbacks for you too, dw about them
        // processSDLEvent(event)
        switch (event.type) {
            // If window is not highdpi, window resized and pixel size are the same
            // If window is highdpi, resized carries logical res, pixel size carries physical pixel res
            case SDL_EVENT_WINDOW_RESIZED:
                if (!glfw_window) break;
                _glfwInputWindowSize(glfw_window, event.window.data1, event.window.data2);
                // If window is not hidpi, framebuffer and window sizes map 1:1, so send window size
                // OS does the blurry scaling if this is actually a highdpi display.
                if (!window_has_hidpi(glfw_window))
                    _glfwInputFramebufferSize(glfw_window, event.window.data1, event.window.data2);
                break;

            case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
                if (!glfw_window) break;
                // If its hidpi, set the raw physical pixels for framebuffer size
                if (window_has_hidpi(glfw_window))
                    _glfwInputFramebufferSize(glfw_window, event.window.data1, event.window.data2);
                break;

            default:
                char buffer[1024];
                SDL_GetEventDescription(&event, buffer, sizeof(buffer));
                _glfwInputError(GLFW_FEATURE_UNIMPLEMENTED, "SDL: Event is unimplemented: %s ", buffer);
        }
    }
}

void _glfwWaitEventsSDL3(void)
{
    _glfwSdlCheckError(SDL_WaitEvent(NULL)); // Wait. Passing NULL means it won't take from the event queue
    _glfwPollEventsSDL3(); // Consume all events, as needed by GLFW spec
}

void _glfwWaitEventsTimeoutSDL3(double timeout)
{
    if (!SDL_WaitEventTimeout(NULL, timeout)) return; // False means timeout. There are no events queued in this case.
    _glfwPollEventsSDL3(); // Consume all events, as needed by GLFW spec
}

void _glfwPostEmptyEventSDL3(void)
{
    SDL_Event event;
    SDL_PushEvent(&event); // Note: This is subject to event filter, don't set it! Maybe swap to SDL_PeekEvent.
}

void _glfwGetCursorPosSDL3(_GLFWwindow* window, double* xpos, double* ypos)
{
    float x, y;
    // GLFW and SDL have the same thread safety rules here, main thread only.
    // Documentation does not mention SDL_GetError() so don't check it.
    SDL_GetMouseState(&x, &y);

    if (xpos)
        *xpos = (double) x;
    if (ypos)
        *ypos = (double) y;
}

void _glfwSetCursorPosSDL3(_GLFWwindow* window, double x, double y)
{
    /* TODO: Fix SDL3 side, it does not implement mouse->MoveCursor|WarpMouse for SDL_androidmouse.c,
     * this function will do nothing on android. See SDL_PerformWarpMouseInWindow.

     * Furthermore, SDLActivity implementation uses native system mouse, which cannot be moved around without adb.
     * This issue can be mitigated by modifying SDLActivity to instead create its own emulated cursor.
     * Perhaps make this configurable, to swap between system and emulated cursor, because some devices act weird
     * and system cursor would be the workaround for those devices.
    */
    // GLFW and SDL have the same thread safety rules here, main thread only.
    // Documentation does not mention SDL_GetError() so don't check it.
    SDL_WarpMouseInWindow(window->sdl3.sdl_window, x, y);
}

void _glfwSetCursorModeSDL3(_GLFWwindow* window, int mode)
{
    SDL_Window* sdlWindow = window->sdl3.sdl_window;

    // Clear past state. A bit inefficient but probably not a big deal.
    _glfwSdlCheckError(SDL_SetWindowRelativeMouseMode(sdlWindow, false));
    _glfwSdlCheckError(SDL_SetWindowMouseGrab(sdlWindow, false));

    switch (mode)
    {
        case GLFW_CURSOR_NORMAL:
            _glfwSdlCheckError(SDL_ShowCursor());
            break;

        case GLFW_CURSOR_HIDDEN:
            _glfwSdlCheckError(SDL_HideCursor());
            break;

        case GLFW_CURSOR_CAPTURED:
            _glfwSdlCheckError(SDL_ShowCursor());
            _glfwSdlCheckError(SDL_SetWindowMouseGrab(sdlWindow, true));
            break;

        case GLFW_CURSOR_DISABLED:
            _glfwSdlCheckError(SDL_SetWindowRelativeMouseMode(sdlWindow, true));
            break;
        default:; // mode is guaranteed to be valid
    }
}

GLFWbool _glfwCreateCursorSDL3(_GLFWcursor* cursor,
                               const GLFWimage* image,
                               int xhot, int yhot)
{
    cursor->sdl3.sdl3_cursor = SDL_CreateColorCursor(glfwImageToSDLSurface(image, SDL_PIXELFORMAT_RGBA32), xhot, yhot);
    return _glfwSdlCheckError(cursor->sdl3.sdl3_cursor);
}

GLFWbool _glfwCreateStandardCursorSDL3(_GLFWcursor* cursor, int shape)
{
    switch (shape) {
        case GLFW_ARROW_CURSOR:
            shape = SDL_SYSTEM_CURSOR_DEFAULT;
        case GLFW_IBEAM_CURSOR:
            shape = SDL_SYSTEM_CURSOR_TEXT;
        case GLFW_CROSSHAIR_CURSOR:
            shape = SDL_SYSTEM_CURSOR_CROSSHAIR;
        case GLFW_POINTING_HAND_CURSOR:
            shape = SDL_SYSTEM_CURSOR_POINTER;
        case GLFW_RESIZE_EW_CURSOR:
            shape = SDL_SYSTEM_CURSOR_EW_RESIZE;
        case GLFW_RESIZE_NS_CURSOR:
            shape = SDL_SYSTEM_CURSOR_NS_RESIZE;
        case GLFW_RESIZE_NWSE_CURSOR:
            shape = SDL_SYSTEM_CURSOR_NWSE_RESIZE;
        case GLFW_RESIZE_NESW_CURSOR:
            shape = SDL_SYSTEM_CURSOR_NESW_RESIZE;
        case GLFW_RESIZE_ALL_CURSOR:
            shape = SDL_SYSTEM_CURSOR_MOVE;
        case GLFW_NOT_ALLOWED_CURSOR:
            shape = SDL_SYSTEM_CURSOR_NOT_ALLOWED;
        default:; // shape guaranteed to be valid
    }
    cursor->sdl3.sdl3_cursor = SDL_CreateSystemCursor(shape);
    return _glfwSdlCheckError(cursor->sdl3.sdl3_cursor);
}

void _glfwDestroyCursorSDL3(_GLFWcursor* cursor)
{
    // GLFW runs glfwSetCursor(window, NULL) for every window that had it set as the cursor before calling us
    // SDL transfers to default cursor upon destruction of in-use cursor
    // This has been fully handled, we can safely destroy it now

    // GLFW and SDL have the same thread safety rules here, main thread only.
    // Documentation does not mention SDL_GetError() so don't check it.
    SDL_DestroyCursor(cursor->sdl3.sdl3_cursor);
}

void _glfwSetCursorSDL3(_GLFWwindow* window, _GLFWcursor* cursor)
{
    // window->cursor == cursor. The 2nd argument is redundant yeah.

    if (!cursor) { // If NULL, unset the cursor.
        SDL_RemoveEventWatch(cursor_event_watch, window);
        _glfwSdlCheckError(SDL_SetCursor(SDL_GetDefaultCursor()));
    }

    // There is no way to have the "per-window" behaviour cleanly, so use events to swap cursors
    _glfwSdlCheckError(SDL_AddEventWatch(cursor_event_watch, window));
}

void _glfwSetClipboardStringSDL3(const char* string)
{
    _glfwSdlCheckError(SDL_SetClipboardText(string));
}

const char* _glfwGetClipboardStringSDL3(void)
{
    return _glfwSdlCheckStringError(SDL_GetClipboardText());
}

void _glfwUpdatePreeditCursorRectangleSDL3(_GLFWwindow* window)
{
}

void _glfwResetPreeditTextSDL3(_GLFWwindow* window)
{
}

void _glfwSetIMEStatusSDL3(_GLFWwindow* window, int active)
{
}

int _glfwGetIMEStatusSDL3(_GLFWwindow* window)
{
    return GLFW_FALSE;
}

const char* _glfwGetScancodeNameSDL3(int scancode)
{
    if (scancode < GLFW_NULL_SC_FIRST || scancode > GLFW_NULL_SC_LAST)
    {
        _glfwInputError(GLFW_INVALID_VALUE, "Invalid scancode %i", scancode);
        return NULL;
    }
    const char* name = SDL_GetScancodeName(scancode);
    return name[0] != '\0' ? name : NULL;
}

int _glfwGetKeyScancodeSDL3(int key)
{
    return _glfw.sdl3.scancodes[key];
}

void _glfwGetRequiredInstanceExtensionsSDL3(char** extensions)
{
    Uint32 count = 0;
    char const * const * ext = SDL_Vulkan_GetInstanceExtensions(&count);
    _glfwSdlCheckError(ext);
    // GLFW hardcodes 2 everywhere and its usually 2.
    if (count != 2) {
        _glfwInputError(GLFW_PLATFORM_ERROR, "SDL: Found SDL_Vulkan_GetInstanceExtensions count higher than 2, this is unexpected, report this as a bug for glfw-sdl.");
    }
    // Still try with just the first two.
    SDL_memcpy(extensions, ext, 2 * sizeof(*ext));
}

GLFWbool _glfwGetPhysicalDevicePresentationSupportSDL3(VkInstance instance,
                                                       VkPhysicalDevice device,
                                                       uint32_t queuefamily)
{
    return SDL_Vulkan_GetPresentationSupport(instance, device, queuefamily);
}

VkResult _glfwCreateWindowSurfaceSDL3(VkInstance instance,
                                      _GLFWwindow* window,
                                      const VkAllocationCallbacks* allocator,
                                      VkSurfaceKHR* surface)
{
    // Due to limitations in SDL API, we have to do this jank. SDL_GetError() will contain the details
    // We can't make this work non-jankily, we will have to break documentation/spec and just print error to stdout
    VkResult result = _glfwSdlCheckError(SDL_Vulkan_CreateSurface(window->sdl3.sdl_window, instance, allocator, surface))
    ? VK_SUCCESS
    : VK_ERROR_INITIALIZATION_FAILED;
    // stdout because I don't trust people to know stderr exists.
    if (result == VK_ERROR_INITIALIZATION_FAILED) printf("glfwCreateWindowSurface -> SDL_Vulkan_CreateSurface failed: %s\n", SDL_GetError());
    return result;
}

#endif // _GLFW_SDL3