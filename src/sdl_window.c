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
#include <math.h>

// Main-thread only
static _GLFWwindow* sdl_event_to_glfw_window(SDL_Event *event) {
    SDL_Window *sdl_window = 0;
    if (event->type >= SDL_EVENT_WINDOW_FIRST && event->type <= SDL_EVENT_WINDOW_LAST) {
        sdl_window = SDL_GetWindowFromID(event->window.windowID);
    }
    if (event->type >= SDL_EVENT_KEY_DOWN && event->type <= SDL_EVENT_KEY_UP) {
        sdl_window = SDL_GetWindowFromID(event->key.windowID);
    }
    if (event->type == SDL_EVENT_TEXT_EDITING) {
        sdl_window = SDL_GetWindowFromID(event->edit.windowID);
    }
    if (event->type == SDL_EVENT_TEXT_INPUT) {
        sdl_window = SDL_GetWindowFromID(event->text.windowID);
    }
    if (event->type == SDL_EVENT_MOUSE_MOTION) {
        sdl_window = SDL_GetWindowFromID(event->motion.windowID);
    }
    if (event->type >= SDL_EVENT_MOUSE_BUTTON_DOWN && event->type <= SDL_EVENT_MOUSE_BUTTON_UP) {
        sdl_window = SDL_GetWindowFromID(event->button.windowID);
    }
    if (event->type == SDL_EVENT_MOUSE_WHEEL) {
        sdl_window = SDL_GetWindowFromID(event->wheel.windowID);
    }
    // TODO: Update this to *FIRST/*LAST when SDL3.6 releases with the fixed headers
    if (event->type >= SDL_EVENT_FINGER_DOWN && event->type <= SDL_EVENT_FINGER_CANCELED) {
        sdl_window = SDL_GetWindowFromID(event->tfinger.windowID);
    }
    if (event->type >= SDL_EVENT_PINCH_BEGIN && event->type <= SDL_EVENT_PINCH_END) {
        sdl_window = SDL_GetWindowFromID(event->pinch.windowID);
    }
    if (event->type >= SDL_EVENT_DROP_FILE && event->type <= SDL_EVENT_DROP_POSITION) {
        sdl_window = SDL_GetWindowFromID(event->drop.windowID);
    }
    if (event->type >= SDL_EVENT_RENDER_TARGETS_RESET && event->type <= SDL_EVENT_RENDER_DEVICE_LOST) {
        sdl_window = SDL_GetWindowFromID(event->drop.windowID);
    }
    if (_glfwSdlCheckError(sdl_window)) {
        Uint32 props = SDL_GetWindowProperties(sdl_window);
        _glfwSdlCheckError(props);
        if (props) {
            void* result = SDL_GetPointerProperty(props, GLFW_SDL_WIN_PROP_NAME, NULL);
            _glfwSdlCheckError(result);
            return result;
        }
    }
    return NULL;
}

static SDL_Surface* glfwImageToSDLSurface(const GLFWimage* image, SDL_PixelFormat format)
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

static SDL_DisplayMode * sdl_to_glfw_displaymode(_GLFWwindow *window, const GLFWvidmode *best) {
    return window->monitor->sdl3.sdl_display_modes[best - window->monitor->modes];
}

// Main-thread only
static bool window_has_flags(_GLFWwindow* window, Uint64 has_flags) {
    const SDL_WindowFlags window_flags = SDL_GetWindowFlags(window->sdl3.sdl_window);
    return (window_flags & has_flags) != 0;
}

// Make the specified window and its video mode active on specified monitor or current monitor window if monitor == NULL
// Main-thread only
static void setExclusiveFullscreen(_GLFWwindow* window, _GLFWmonitor *target_monitor)
{
    const SDL_DisplayMode* sdl_mode = NULL;
    if (!target_monitor) target_monitor = window->monitor;
    const GLFWvidmode* best = _glfwChooseVideoMode(target_monitor, &window->videoMode);
    if (!best) {
        // In case we found 0 modes, fallback to current one.
        sdl_mode = SDL_GetCurrentDisplayMode(target_monitor->sdl3.sdl_display_id);
        _glfwSdlCheckError(sdl_mode);
    }
    else
        sdl_mode = sdl_to_glfw_displaymode(window, best);
    // NOTE: If sdl_mode is still NULL aka we can't find it, this turns into borderless
    // so this function is actually just a hint to turn fullscreen.
    _glfwSdlCheckError(
        SDL_SetWindowFullscreenMode(window->sdl3.sdl_window, sdl_mode));
    _glfwInputMonitorWindow(target_monitor, window);

    // Apply the set mode.
    _glfwSdlCheckError(SDL_SetWindowFullscreen(window->sdl3.sdl_window, true));
}

// Main-thread only
static void setBorderlessFullscreen(_GLFWwindow* window) {
    _glfwSdlCheckError(
    SDL_SetWindowFullscreenMode(window->sdl3.sdl_window, NULL));
}

// Main-thread only
static void enableFullscreen(_GLFWwindow* window)
{
    !_glfwSdlCheckError(SDL_SetWindowFullscreen(window->sdl3.sdl_window, true));
}

// Main-thread only
static void disableFullscreen(_GLFWwindow* window)
{
    !_glfwSdlCheckError(SDL_SetWindowFullscreen(window->sdl3.sdl_window, false));
}

static int sdl_to_glfw_keymod(SDL_Keymod mod)
{
    int glfwMods = 0;

    if (mod & SDL_KMOD_SHIFT) glfwMods |= GLFW_MOD_SHIFT;
    if (mod & SDL_KMOD_CTRL)  glfwMods |= GLFW_MOD_CONTROL;
    if (mod & SDL_KMOD_ALT)   glfwMods |= GLFW_MOD_ALT;
    if (mod & SDL_KMOD_GUI)   glfwMods |= GLFW_MOD_SUPER;

    if (mod & SDL_KMOD_CAPS)  glfwMods |= GLFW_MOD_CAPS_LOCK;
    if (mod & SDL_KMOD_NUM)   glfwMods |= GLFW_MOD_NUM_LOCK;

    return glfwMods;
}

static int sdl_to_glfw_button(Uint8 sdl_button) {
    switch (sdl_button) {
        case SDL_BUTTON_LEFT:   return GLFW_MOUSE_BUTTON_LEFT;    // 0
        case SDL_BUTTON_RIGHT:  return GLFW_MOUSE_BUTTON_RIGHT;   // 1
        case SDL_BUTTON_MIDDLE: return GLFW_MOUSE_BUTTON_MIDDLE;  // 2
        case SDL_BUTTON_X1:     return GLFW_MOUSE_BUTTON_4;       // 3
        case SDL_BUTTON_X2:     return GLFW_MOUSE_BUTTON_5;       // 4
        default:                return -1;
    }
}

static void string_to_glfw_textstruct(const char *utf8_string, unsigned int** text, int* textCount, int* textBufferCount) {
    *textCount = 0;
    if (!utf8_string || !*utf8_string) {
        return;
    }
    const char *cur = utf8_string;
    while (cur && *cur) {
        const uint32_t codepoint = _glfwDecodeUTF8(&cur);
        (*textCount)++;
        // +1 for the null termination
        if (*textBufferCount < *textCount + 1) {
            // Double the buffer till we have enough
            int buffer_count = *textBufferCount;
            while (*textBufferCount < *textCount + 1) {
                buffer_count = (buffer_count == 0) ? 1 : buffer_count * 2;
            }
            *text = _glfw_realloc(*text,
                                          sizeof(unsigned int) * buffer_count);
            *textBufferCount = buffer_count;
        }
        if (!*text) break;
        (*text)[*textCount - 1] = codepoint;
    }
    if (*text) {
        (*text)[*textCount] = 0;
    }
}

static void set_SDL_flag(bool enabled, Uint64 sdl_flag_to_add, _GLFWwindow* window) {
    if (enabled) {
        window->sdl3.sdl_window_flags |= sdl_flag_to_add;
    } else {
        window->sdl3.sdl_window_flags &= ~sdl_flag_to_add;
    }
}

// Used to determine whether window is hidpi. Hints aren't reliable.
static bool window_has_hidpi(_GLFWwindow *w)
{
    int lw = 0, lh = 0, pw = 0, ph = 0;
    _glfwSdlCheckError(SDL_GetWindowSize(w->sdl3.sdl_window, &lw, &lh));
    _glfwSdlCheckError(SDL_GetWindowSizeInPixels(w->sdl3.sdl_window, &pw, &ph));
    return (lw != pw) || (lh != ph);
}

//////////////////////////////////////////////////////////////////////////
//////                       GLFW internal API                      //////
//////////////////////////////////////////////////////////////////////////

// Feel free to spam this everywhere, x11_init has a case where it sets error even on
// overall success. We will be taking that one single case and expanding it into how SDL
// handles SDL_GetError(), it may return an error even if overall success.
bool _glfwSdlCheckErrorTraced(const bool succeeded, const char* expr_str, const char* func)
{
    const char* error = SDL_GetError();
    if (error && *error)
        _glfwInputError(GLFW_PLATFORM_ERROR, "glfw-sdl platform error at function %s %s: %s", func, expr_str, error);
    SDL_ClearError();
    return succeeded;
}

const char* _glfwSdlCheckStringErrorTraced(const char* value,
                                           const char* expr_str,
                                           const char* func)
{
    if (!value || !*value) {
        const char* error = SDL_GetError();
        if (error && *error)
            _glfwInputError(GLFW_PLATFORM_ERROR,
                            "glfw-sdl platform error at function %s running %s: %s", func, expr_str, error);
    }
    return value;
}

//////////////////////////////////////////////////////////////////////////
//////                       GLFW platform API                      //////
//////////////////////////////////////////////////////////////////////////

GLFWbool _glfwCreateWindowSDL3(_GLFWwindow* window,
                               const _GLFWwndconfig* wndconfig,
                               const _GLFWctxconfig* ctxconfig,
                               const _GLFWfbconfig* fbconfig) {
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

    window->sdl3.sdl_window_flags = SDL_UINT64_C(0x0000000000000000);

    // TESTME: Start with hidden, might possibly be weird on some platforms. Probably not, SDL3 bug if it is.
    // This is done so we can request exclusive fullscreen after window creation
    set_SDL_flag(true, SDL_WINDOW_HIDDEN, window);
    // If monitor is not NULL, fullscreen. Whether exclusive or borderless is post-window creation
    set_SDL_flag(window->monitor, SDL_WINDOW_FULLSCREEN, window);

    // Handle fbconfig (1/2) the rest is in _glfwCreateContextSDL
    // This may look illegal but GLFW does not handle transparent buffer in any other case except OpenGL
    // so this just preserves that behaviour.

    set_SDL_flag(
        ctxconfig->client == GLFW_OPENGL_ES_API && fbconfig->transparent,
        SDL_WINDOW_TRANSPARENT,
        window);

    // Handle wndconfig (1/2)
    set_SDL_flag(wndconfig->resizable, SDL_WINDOW_RESIZABLE, window);
    // visible handled post-window creation
    set_SDL_flag(!wndconfig->decorated, SDL_WINDOW_BORDERLESS, window); // inverted
    // focus handled post-window creation
    // autoIconify handled in glfwPollEvents() as SDL's SDL_HINT_VIDEO_MINIMIZE_ON_FOCUS_LOSS is global, not per-window
    SDL_SetHint(SDL_HINT_VIDEO_MINIMIZE_ON_FOCUS_LOSS, "0"); // Disable as we manually handle it
    // floating aka always-on-top handled post-window creation
    set_SDL_flag(wndconfig->maximized, SDL_WINDOW_MAXIMIZED, window);
    // centerCursor handled post-creation
    // focusOnShow handled by GLFW calling _glfwFocusWindowSDL3 on glfwShowWindow(), no work needed here
    // TODO: mousePassthrough must be handled post-creation via SDL_SetWindowMousePassthrough (https://github.com/libsdl-org/SDL/pull/14561/changes)
    if (!wndconfig->scaleToMonitor) {
        _glfwInputError(GLFW_FEATURE_UNAVAILABLE,
            "SDL: GLFW_SCALE_TO_MONITOR = false not supported. "
            "Assume this is enabled (SDL3 default behaviour).");
    }
    set_SDL_flag(wndconfig->scaleFramebuffer, SDL_WINDOW_HIGH_PIXEL_DENSITY, window);  // Further handled by glfwPollEvents using window_has_hidpi.

    // Needed for deferred window creation. fbconfig is provided via videoMode.
    window->sdl3.glfw_wndconfig = _glfw_calloc(1, sizeof(_GLFWwndconfig));
    if (!window->sdl3.glfw_wndconfig) {
        _glfwInputError(GLFW_OUT_OF_MEMORY, NULL);
        return GLFW_FALSE;
    }
    memcpy(window->sdl3.glfw_wndconfig, wndconfig, sizeof(_GLFWwndconfig));

    if (ctxconfig->client != GLFW_NO_API)
    {
        set_SDL_flag(true, SDL_WINDOW_OPENGL, window);
        set_SDL_flag(false, SDL_WINDOW_VULKAN, window);
        set_SDL_flag(false, SDL_WINDOW_METAL, window);
        if (ctxconfig->source == GLFW_NATIVE_CONTEXT_API)
        {
          // Already SDL's default behaviour
        }
        else if (ctxconfig->source == GLFW_EGL_CONTEXT_API)
        {
            // A bit shady, should work tho
            SDL_QuitSubSystem(SDL_INIT_VIDEO);
            SDL_SetHint(SDL_HINT_VIDEO_FORCE_EGL, "1");
            SDL_Init(SDL_INIT_VIDEO);
            // Resync monitor state
            _glfwRefreshMonitorsSDL3();
        }
        else if (ctxconfig->source == GLFW_OSMESA_CONTEXT_API)
        {
            // This is a GLFW specific feature, I don't see why it shouldn't work here.
            if (!_glfwInitOSMesa())
                return GLFW_FALSE;
            if (!_glfwCreateContextOSMesa(window, ctxconfig, fbconfig))
                return GLFW_FALSE;
        }
        // Window creation. SDL needs you to define GL at boot for OpenGL specifically.
        if (!_glfwCreateWindowAndContextSDL(window, wndconfig, ctxconfig, fbconfig))
            return GLFW_FALSE;
        if (!_glfwRefreshContextAttribs(window, ctxconfig))
            return GLFW_FALSE;
    } else {
        // Also window creation. Should work for Vulkan/Metal.
        window->sdl3.sdl_window = SDL_CreateWindow(window->title, wndconfig->width, wndconfig->height, window->sdl3.sdl_window_flags);
        if (!_glfwSdlCheckError(window->sdl3.sdl_window)) return GLFW_FALSE;
    }

    // Save the GLFWWindow for use elsewhere
    _glfwSdlCheckError(SDL_SetPointerProperty(SDL_GetWindowProperties(window->sdl3.sdl_window), GLFW_SDL_WIN_PROP_NAME, window));

    // Handle wndconfig (2/2)
    if (window->sdl3.glfw_wndconfig->visible)
    {
        // This is the verbatim method to do borderless windows as said in the docs, very cursed
        // The docs didn't compare width and height so am not either
        GLFWvidmode current_mode;
        bool isBorderless = false;
        if (window->monitor && _glfwGetVideoModeSDL3(window->monitor, &current_mode)) {
            isBorderless = window->sdl3.glfw_wndconfig->softFullscreen ||
                           (current_mode.redBits == window->videoMode.redBits &&
                            current_mode.greenBits == window->videoMode.greenBits &&
                            current_mode.blueBits == window->videoMode.blueBits &&
                            (current_mode.refreshRate == _glfw.hints.refreshRate ||
                             _glfw.hints.refreshRate == GLFW_DONT_CARE));
        }
        // if fullscreen
        if (window->monitor) {
            // if borderless fullscreen (priority)
            if (isBorderless) {
                // This sets what monitor it goes in. Name isn't very intuitive, read its docs.
                _glfwSdlCheckError(SDL_SetWindowPosition(window->sdl3.sdl_window, window->sdl3.glfw_wndconfig->xpos, window->sdl3.glfw_wndconfig->ypos));
            }
            // if exclusive fullscreen
            else
            {
                setExclusiveFullscreen(window, window->monitor);
                enableFullscreen(window);

                if (window->sdl3.glfw_wndconfig->centerCursor)
                    _glfwCenterCursorInContentArea(window);
            }

            // nothing to do for windowed

        }

        _glfwShowWindowSDL3(window);
        if (window->sdl3.glfw_wndconfig->focused)
            _glfwFocusWindowSDL3(window);
        _glfwSetWindowFloatingSDL3(window, window->sdl3.glfw_wndconfig->floating);
    }
    // mousePassthrough remains a PR https://github.com/libsdl-org/SDL/pull/14561
    if (window->sdl3.glfw_wndconfig->mousePassthrough)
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
// FIXME: Possible on android to edit task icon via Activity.setTaskDescription, remove ifndef when multwindow support is added
#ifndef __ANDROID__
    _glfwSdlCheckError(SDL_SetWindowTitle(window->sdl3.sdl_window, title));
#endif
}

void _glfwSetWindowIconSDL3(_GLFWwindow* window, int count, const GLFWimage* images)
{
// FIXME: Possible on android to edit task icon via Activity.setTaskDescription, remove ifndef when multwindow support is added
#ifndef __ANDROID__
    SDL_Surface* icon = glfwImageToSDLSurface(images, SDL_PIXELFORMAT_RGBA32);
    _glfwSdlCheckError(SDL_SetWindowIcon(window->sdl3.sdl_window, icon));
    SDL_free(icon);
#endif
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
        _glfwInputWindowMonitor(window, monitor);
        GLFWvidmode current_mode;
        _glfwGetVideoModeSDL3(monitor, &current_mode);
        bool isBorderless = _glfw.hints.window.softFullscreen ||
                (current_mode.redBits == _glfw.hints.framebuffer.redBits &&
                 current_mode.greenBits == _glfw.hints.framebuffer.greenBits &&
                 current_mode.blueBits == _glfw.hints.framebuffer.blueBits &&
                 (current_mode.refreshRate == _glfw.hints.refreshRate ||
                 refreshRate == GLFW_DONT_CARE || _glfw.hints.refreshRate == GLFW_DONT_CARE));
        // if borderless fullscreen
        if (isBorderless) {
            int monitor_xpos;
            int monitor_ypos;
            _glfwGetMonitorPosSDL3(window->monitor, &monitor_xpos, &monitor_ypos);
            _glfwSetWindowPosSDL3(window, monitor_xpos, monitor_ypos);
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
                return;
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
    _glfwSdlCheckError(SDL_GetWindowPosition(window->sdl3.sdl_window, xpos, ypos));
}

void _glfwSetWindowPosSDL3(_GLFWwindow* window, int xpos, int ypos)
{
// TODO: Might be doable by using HiddenApiBypass to reflect into ActivityManager.resizeTask
#ifndef __ANDROID__
    _glfwSdlCheckError(SDL_SetWindowPosition(window->sdl3.sdl_window, xpos, ypos));
#endif
}

void _glfwGetWindowSizeSDL3(_GLFWwindow* window, int* width, int* height)
{
    _glfwSdlCheckError(SDL_GetWindowSize(window->sdl3.sdl_window, width, height));
}

void _glfwSetWindowSizeSDL3(_GLFWwindow* window, int width, int height)
{
// TODO: Might be doable by using HiddenApiBypass to reflect into ActivityManager.resizeTask
#ifndef __ANDROID__
    _glfwSdlCheckError(SDL_SetWindowSize(window->sdl3.sdl_window, width, height));
#endif
}

void _glfwSetWindowSizeLimitsSDL3(_GLFWwindow* window,
                                  int minwidth, int minheight,
                                  int maxwidth, int maxheight)
{
// TODO: Might be doable by using HiddenApiBypass to reflect into ActivityManager.resizeTask
#ifndef __ANDROID__
    int minW = minwidth == GLFW_DONT_CARE ? 0 : minwidth;
    int minH = minheight == GLFW_DONT_CARE ? 0 : minwidth;
    int maxW = maxwidth == GLFW_DONT_CARE ? 0 : maxwidth;
    int maxH = maxheight == GLFW_DONT_CARE ? 0 : maxwidth;
    _glfwSdlCheckError(SDL_SetWindowMinimumSize(window->sdl3.sdl_window, minW, minH));
    _glfwSdlCheckError(SDL_SetWindowMaximumSize(window->sdl3.sdl_window, maxW, maxH));
#endif
}

void _glfwSetWindowAspectRatioSDL3(_GLFWwindow* window, int numer, int denom)
{
// TODO: Might be doable by using HiddenApiBypass to reflect into ActivityManager.resizeTask
#ifndef __ANDROID__
    int n = numer == GLFW_DONT_CARE ? 0 : numer;
    int d = denom == GLFW_DONT_CARE ? 0 : denom;
    _glfwSdlCheckError(SDL_SetWindowAspectRatio(window->sdl3.sdl_window, (float) n/d, (float) n/d));
#endif
}

void _glfwGetFramebufferSizeSDL3(_GLFWwindow* window, int* width, int* height)
{
    _glfwSdlCheckError(SDL_GetWindowSizeInPixels(window->sdl3.sdl_window, width, height));
}

void _glfwGetWindowFrameSizeSDL3(_GLFWwindow* window,
                                 int* left, int* top,
                                 int* right, int* bottom)
{
    _glfwSdlCheckError(SDL_GetWindowBordersSize(window->sdl3.sdl_window, top, left, bottom, right));
}

void _glfwGetWindowContentScaleSDL3(_GLFWwindow* window, float* xscale, float* yscale)
{
    float scale = SDL_GetWindowDisplayScale(window->sdl3.sdl_window);
    _glfwSdlCheckError(scale <= 0);
    if (scale) {
        *xscale = scale;
        *yscale = scale;
    }
}

void _glfwIconifyWindowSDL3(_GLFWwindow* window)
{
// Not allowed by android freeform windows
#ifndef __ANDROID__
    _glfwSdlCheckError(SDL_MinimizeWindow(window->sdl3.sdl_window));
#endif
}

void _glfwRestoreWindowSDL3(_GLFWwindow* window)
{
// Not allowed by android freeform windows
#ifndef __ANDROID__
    _glfwSdlCheckError(SDL_RestoreWindow(window->sdl3.sdl_window));
#endif
}

void _glfwMaximizeWindowSDL3(_GLFWwindow* window)
{
// TODO: Might be doable by using requestFullscreenMode(), not reliable. Maybe swapping out activities could work?
#ifndef __ANDROID__
    _glfwSdlCheckError(SDL_MaximizeWindow(window->sdl3.sdl_window));
#endif
}

GLFWbool _glfwWindowMaximizedSDL3(_GLFWwindow* window)
{
    return window_has_flags(window, SDL_WINDOW_MAXIMIZED);
}

GLFWbool _glfwWindowHoveredSDL3(_GLFWwindow* window)
{
    return window_has_flags(window, SDL_WINDOW_MOUSE_FOCUS);
}

GLFWbool _glfwFramebufferTransparentSDL3(_GLFWwindow* window)
{
    return window_has_flags(window, SDL_WINDOW_TRANSPARENT);
}

void _glfwSetWindowResizableSDL3(_GLFWwindow* window, GLFWbool enabled)
{
// Not allowed by android freeform windows
#ifndef __ANDROID__
    _glfwSdlCheckError(SDL_SetWindowResizable(window->sdl3.sdl_window, enabled));
#endif
}

void _glfwSetWindowDecoratedSDL3(_GLFWwindow* window, GLFWbool enabled)
{
// Not allowed by android freeform windows
#ifndef __ANDROID__
    _glfwSdlCheckError(SDL_SetWindowBordered(window->sdl3.sdl_window, enabled));
#endif
}

void _glfwSetWindowFloatingSDL3(_GLFWwindow* window, GLFWbool enabled)
{
// FIXME: Doable with WINDOWING_LAYER_NORMAL_APP. Remove ifdef when multiwindow support is added.
#ifndef __ANDROID__
    _glfwSdlCheckError(SDL_SetWindowAlwaysOnTop(window->sdl3.sdl_window, enabled));
#endif
}

void _glfwSetWindowMousePassthroughSDL3(_GLFWwindow* window, GLFWbool enabled)
{
    _glfwInputError(GLFW_FEATURE_UNIMPLEMENTED,
    "SDL: This GLFW binary was not compiled with an SDL version supporting mouse passthrough, track this PR https://github.com/libsdl-org/SDL/pull/14561.");
}

float _glfwGetWindowOpacitySDL3(_GLFWwindow* window)
{
    float result = SDL_GetWindowOpacity(window->sdl3.sdl_window);
    _glfwSdlCheckError(result == -1.0f);
    return result;
}

void _glfwSetWindowOpacitySDL3(_GLFWwindow* window, float opacity)
{
// TODO: Might be possible on surfaceview
#ifndef __ANDROID__
    _glfwSdlCheckError(SDL_SetWindowOpacity(window->sdl3.sdl_window, opacity));
#endif
}

void _glfwSetRawMouseMotionSDL3(_GLFWwindow *window, GLFWbool enabled)
{
    _glfwSdlCheckError(SDL_SetWindowRelativeMouseMode(window->sdl3.sdl_window, enabled));
}

GLFWbool _glfwRawMouseMotionSupportedSDL3(void)
{
    return GLFW_TRUE; // SDL has a bunch of fallbacks, handle broken things upstream.
}

void _glfwShowWindowSDL3(_GLFWwindow* window)
{
// Not allowed by android freeform windows
#ifndef __ANDROID__
    _glfwSdlCheckError(SDL_ShowWindow(window->sdl3.sdl_window));
#endif
}

void _glfwRequestWindowAttentionSDL3(_GLFWwindow* window)
{
// Not allowed by android freeform windows
#ifndef __ANDROID__
    _glfwSdlCheckError(SDL_FlashWindow(window->sdl3.sdl_window, SDL_FLASH_UNTIL_FOCUSED));
#endif
}

void _glfwHideWindowSDL3(_GLFWwindow* window) {
// Not allowed by android freeform windows
#ifndef __ANDROID__
    _glfwSdlCheckError(SDL_HideWindow(window->sdl3.sdl_window));
#endif
}
void _glfwFocusWindowSDL3(_GLFWwindow* window)
{
// Not allowed by android freeform windows
#ifndef __ANDROID__
    _glfwSdlCheckError(SDL_SetWindowFocusable(window->sdl3.sdl_window, true));
    _glfwInputWindowFocus(window,
            _glfwSdlCheckError(SDL_RaiseWindow(window->sdl3.sdl_window)));
#endif
}

GLFWbool _glfwWindowFocusedSDL3(_GLFWwindow* window)
{
    return window_has_flags(window, SDL_WINDOW_INPUT_FOCUS);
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
        _GLFWwindow *glfw_window = sdl_event_to_glfw_window(&event);

        switch (event.type) {
            // Window notifications
            case SDL_EVENT_WINDOW_FOCUS_GAINED:
                _glfwInputWindowFocus(glfw_window, GLFW_TRUE);
                break;
            case SDL_EVENT_WINDOW_FOCUS_LOST:
                if (glfw_window->autoIconify && window_has_flags(glfw_window, SDL_WINDOW_FULLSCREEN)) _glfwIconifyWindowSDL3(glfw_window);
                _glfwInputWindowFocus(glfw_window, GLFW_FALSE);
                break;
            case SDL_EVENT_WINDOW_MOVED:
                _glfwInputWindowPos(glfw_window, event.window.data1, event.window.data2);
                break;
            // If window is not highdpi, window resized and pixel size are the same
            // If window is highdpi, resized carries logical res, pixel size carries physical pixel res
            case SDL_EVENT_WINDOW_RESIZED:
                _glfwInputWindowSize(glfw_window, event.window.data1, event.window.data2);
                // If window is not hidpi, framebuffer and window sizes map 1:1, so send window size
                // OS does the blurry scaling if this is actually a highdpi display.
                if (!window_has_hidpi(glfw_window))
                    _glfwInputFramebufferSize(glfw_window, event.window.data1, event.window.data2);
                break;
            case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
                // If its hidpi, set the raw physical pixels for framebuffer size
                if (window_has_hidpi(glfw_window))
                    _glfwInputFramebufferSize(glfw_window, event.window.data1, event.window.data2);
                break;
            case SDL_EVENT_WINDOW_MINIMIZED:
                _glfwInputWindowIconify(glfw_window, GLFW_TRUE);
                glfw_window->sdl3.was_minimized = true;
                break;
            case SDL_EVENT_WINDOW_MAXIMIZED:
                _glfwInputWindowMaximize(glfw_window, GLFW_TRUE);
                glfw_window->sdl3.was_maximized = true;
                break;
            case SDL_EVENT_WINDOW_RESTORED:
                if (glfw_window->sdl3.was_minimized) {
                    _glfwInputWindowIconify(glfw_window, GLFW_FALSE);
                    glfw_window->sdl3.was_minimized = false;
                }
                if (glfw_window->sdl3.was_maximized) {
                    _glfwInputWindowMaximize(glfw_window, GLFW_FALSE);
                    glfw_window->sdl3.was_maximized = false;
                }
                break;
            case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED:
            {
                float scale = SDL_GetWindowDisplayScale(glfw_window->sdl3.sdl_window);
                if (scale > 0.0f)
                    _glfwInputWindowContentScale(glfw_window, scale, scale);
                break;
            }
            case SDL_EVENT_WINDOW_EXPOSED: // Maybe swap this to an event watcher
                _glfwInputWindowDamage(glfw_window);
                break;
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
                _glfwInputWindowCloseRequest(glfw_window);
                break;
            case SDL_EVENT_WINDOW_ENTER_FULLSCREEN:
                _glfwSetWindowMonitorSDL3(glfw_window,
                    _glfwGetMonitorFromSDL(
                        SDL_GetDisplayForWindow(
                        glfw_window->sdl3.sdl_window)
                    ),
                    0, 0, 0, 0, GLFW_DONT_CARE
                );
                break;
            case SDL_EVENT_WINDOW_LEAVE_FULLSCREEN:
                _glfwInputWindowMonitor(glfw_window, NULL);
                break;

            // Input notifications
            case SDL_EVENT_KEY_UP:
            case SDL_EVENT_KEY_DOWN: {
                const bool press = (event.type == SDL_EVENT_KEY_UP) ? GLFW_RELEASE : GLFW_PRESS;
                const int mods = sdl_to_glfw_keymod(event.key.mod);
                // This is based off of the prexisting backends
                // For context, this is for _glfwInputChar, which expects you to tell it whenever there is a
                // modifier being pressed that's supposed to block normal input. This way it can stop the char
                // callback but continue in charmods. This is intended for diacritics and stuff.
#if defined(_WIN32)
                const bool plain = !(mods & GLFW_MOD_ALT);
#elif defined(__APPLE__)
                const bool plain = !(mods & GLFW_MOD_SUPER);
#elif defined(_GLFW_X11) || defined(_GLFW_WAYLAND)
                const bool plain = !(mods & (GLFW_MOD_CONTROL | GLFW_MOD_ALT));
#else
                // This is a bit shady but it stops duplicate text?
                const bool plain = !SDL_TextInputActive(SDL_GetWindowFromID(event.key.windowID));
#endif

                // NOTE: FOR EMOJI SUPPORT READ THIS.
                // This only supports ASCII (and plusminus sign) because SDL won't give us more unicode.
                // To get full UTF support, we need additional GLFW public API to allow platforms to inject
                // callback events themselves. This means exposing this current event handling as a public API.

                // SDL will not run KEY_* events for anything that doesn't have matching SDL_SCANCODE_*.
                // SDL only provides full UTF8 via the IME handling. Invoking that stops us from receiving
                // KEY_* events.
                _glfwInputKey(glfw_window,
                    _glfw.sdl3.keycodes[event.key.scancode], // May swap to event.key.raw
                    event.key.scancode,
                    press,
                    mods);
                if (!press && (event.key.key & (SDLK_SCANCODE_MASK | SDLK_EXTENDED_MASK)) == 0) {
                    _glfwInputChar(glfw_window,
                        event.key.key, // Works because SDL_Keycode is pretty much just unicode
                        mods,
                        plain);
                }
                break;
            }
            case SDL_EVENT_TEXT_EDITING: {
                // TESTME
                // I can't figure out how to test this
                _GLFWpreedit* preedit = &glfw_window->preedit;
                preedit->textCount = 0;
                preedit->text = NULL;
                preedit->blockSizesCount  = 0;
                // We max only have 3 blocks and repeatedly reallocating is pretty dumb
                if (!preedit->blockSizes) {
                    int bufSize = 3;
                    preedit->blockSizesBufferCount = bufSize;
                    preedit->blockSizes = _glfw_calloc(sizeof(int), bufSize);
                }
                preedit->focusedBlockIndex = 0;
                preedit->caretIndex       = event.edit.start;
                string_to_glfw_textstruct(event.edit.text,
                    &preedit->text,
                    &preedit->textCount,
                    &preedit->textBufferCount);

                if (!preedit->text) break;
                // Null termination for text
                if (preedit->text && preedit->textCount < preedit->textBufferCount)
                    preedit->text[preedit->textCount] = 0;

                // Set blocks. Only used for IME composition (when CJK chars are typed via latin char)

                // A "block" is a contiguous run of codepoints, split at the IME's
                // selection boundaries. Up to three: before / selection / after.
                //
                // Example: "A quick |brown| fox"   (selection = "brown")
                //   blockSizes[0] = 8   ("A quick ")   before
                //   blockSizes[1] = 5   ("brown")      selection — focusedBlockIndex = 1
                //   blockSizes[2] = 4   (" fox")       after
                //   blockSizesCount = 3
                //
                // No text            → 0 blocks (callback with count 0)
                // No selection       → 1 block  (whole string, focusedBlockIndex = 0)
                // Selection at edge  → 2 blocks (selection reaches start or end)
                //
                // blockSizes[] holds the length of the block. You can derive the block from the text.
                // Blocks are typically multi-block for CJK IMEs (they select during conversion), but
                // the split fires for any IME that reports a non-empty selection range.

                if (preedit->textCount > 0) {
                    // Remove possible -1 value from event
                    int start  = (event.edit.start  < 0) ? 0 : event.edit.start;
                    int length = (event.edit.length < 0) ? 0 : event.edit.length;

                    if (start > 0 && length > 0) {
                        preedit->blockSizes[preedit->blockSizesCount++] = start;
                    }

                    preedit->focusedBlockIndex = preedit->blockSizesCount;
                    preedit->blockSizes[preedit->blockSizesCount++] = length ? length : preedit->textCount;

                    const int selectionLength = start + length;

                    if (length && selectionLength != preedit->textCount)
                        preedit->blockSizes[preedit->blockSizesCount++] = preedit->textCount - selectionLength;
                }
                _glfwInputPreedit(glfw_window);
                break;
            }
            case SDL_EVENT_TEXT_INPUT: {
                // Used for most text
                const char *utf8_string = event.edit.text;
                while (utf8_string && *utf8_string) {
                    _glfwInputChar(glfw_window, _glfwDecodeUTF8(&utf8_string), 0, true);
                }
                break;
            }
            case SDL_EVENT_TEXT_EDITING_CANDIDATES: {
                _GLFWpreedit* preedit = &glfw_window->preedit;
                preedit->candidateCount     = event.edit_candidates.num_candidates;
                preedit->candidateSelection = event.edit_candidates.selected_candidate;
                preedit->candidatePageStart = 0;
                preedit->candidatePageSize  = event.edit_candidates.num_candidates;
                preedit->candidates = _glfw_realloc(preedit->candidates,
                    sizeof(_GLFWpreeditcandidate) * preedit->candidateCount);
                for (int i = 0; i < preedit->candidateCount; i++) {
                    _GLFWpreeditcandidate *candidate = &preedit->candidates[i];
                    string_to_glfw_textstruct(event.edit_candidates.candidates[i],
                        &candidate->text,
                        &candidate->textCount,
                        &candidate->textBufferCount);
                }
                _glfwInputPreeditCandidate(glfw_window);
            }
            case SDL_EVENT_MOUSE_WHEEL:
                _glfwInputScroll(glfw_window, event.wheel.x, event.wheel.y);
                break;
            case SDL_EVENT_MOUSE_BUTTON_UP:
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
                _glfwInputMouseClick(glfw_window,
                    sdl_to_glfw_button(event.button.button),
                    event.button.down,
                    sdl_to_glfw_keymod(SDL_GetModState()));
                break;
            case SDL_EVENT_MOUSE_MOTION: {
                double x = event.motion.x;
                double y = event.motion.y;
                // Imitate Windows/X11 limitations, this is for anti-cheats (like Hypixel Watchdog in the past)
                // expecting ints incorrectly (macs have proper precision for example)
                if (getenv("GLFWSDL_FLOOR_CURSOR_POSITION_ON_CURSORPOS_CALLBACK_LIKE_WINDOWS_DOES_JOHN_HYPIXEL")) {
                    x = floor(x);
                    y = floor(y);
                }
                _glfwInputCursorPos(glfw_window, x, y);
                break;
            }
            case SDL_EVENT_WINDOW_MOUSE_ENTER:
                _glfwInputCursorEnter(glfw_window, true);
                if (glfw_window->sdl3.window_cursor) SDL_SetCursor(glfw_window->sdl3.window_cursor->sdl3.sdl3_cursor);
                break;
            case SDL_EVENT_WINDOW_MOUSE_LEAVE:
                _glfwInputCursorEnter(glfw_window, false);
                SDL_SetCursor(SDL_GetDefaultCursor());
                break;
            case SDL_EVENT_DROP_BEGIN:
                glfw_window->sdl3.dropped.file_path_count = 0;
                glfw_window->sdl3.dropped.file_buffer_count = 0;
                break;
            case SDL_EVENT_DROP_FILE: {
                char **paths = glfw_window->sdl3.dropped.file_paths;
                int path_count = glfw_window->sdl3.dropped.file_path_count;
                int buffer_count = glfw_window->sdl3.dropped.file_buffer_count;

                if (buffer_count < path_count + 1) {
                    // Double the buffer till we have enough
                    while (buffer_count < path_count + 1) {
                        buffer_count = (buffer_count == 0) ? 1 : buffer_count * 2;
                    }
                    paths = _glfw_realloc(paths, sizeof(char*) * buffer_count);
                }
                paths[path_count++] = _glfw_strdup(event.drop.data);

                glfw_window->sdl3.dropped.file_paths = paths;
                glfw_window->sdl3.dropped.file_path_count = path_count;
                glfw_window->sdl3.dropped.file_buffer_count = buffer_count;
                break;
            }
            case SDL_EVENT_DROP_COMPLETE:
                if (glfw_window->sdl3.dropped.file_paths && glfw_window->sdl3.dropped.file_paths)
                    _glfwInputDrop(glfw_window,
                        glfw_window->sdl3.dropped.file_path_count,
                        (const char**) glfw_window->sdl3.dropped.file_paths);
                break;
            case SDL_EVENT_DROP_POSITION:
                break;

            case SDL_EVENT_JOYSTICK_ADDED: {
                _glfwSdlCheckError(SDL_OpenJoystick(event.jdevice.which));
                SDL_Joystick* joystick = SDL_GetJoystickFromID(event.jdevice.which);
                if (joystick) {
                    SDL_GUID sdl_guide = SDL_GetJoystickGUID(joystick);
                    char guid[33]; // This magic number 33 is from _GLFWjoystick.guid[33]
                    SDL_GUIDToString(sdl_guide, guid, 33);
                    _GLFWjoystick* js = _glfwAllocJoystick(
                        SDL_GetJoystickName(joystick),
                        guid,
                        SDL_GetNumJoystickAxes(joystick),
                        SDL_GetNumJoystickButtons(joystick),
                        SDL_GetNumJoystickHats(joystick));
                    SDL_SetPointerProperty(SDL_GetJoystickProperties(joystick), GLFW_SDL_JOY_PROP_NAME, js);
                    js->sdl3.joy = joystick;
                    _glfwInputJoystick(js, GLFW_CONNECTED);
                }
                break;
            }
            case SDL_EVENT_JOYSTICK_REMOVED: {
                SDL_Joystick* joystick = SDL_GetJoystickFromID(event.jdevice.which);
                if (joystick) {
                    _GLFWjoystick* js = SDL_GetPointerProperty(
                        SDL_GetJoystickProperties(joystick),
                        GLFW_SDL_JOY_PROP_NAME,
                        NULL
                    );
                    if (js) {
                        _glfwFreeJoystick(js);
                        js->sdl3.joy = NULL;
                    }
                    SDL_CloseJoystick(joystick);
                }
                break;
            }
            // Monitor notifications, pre 3.4.20, these could be sent on startup
            case SDL_EVENT_DISPLAY_ADDED:
            case SDL_EVENT_DISPLAY_REMOVED:
            case SDL_EVENT_DISPLAY_MOVED:
            case SDL_EVENT_DISPLAY_DESKTOP_MODE_CHANGED:
            case SDL_EVENT_DISPLAY_CURRENT_MODE_CHANGED:
            case SDL_EVENT_DISPLAY_CONTENT_SCALE_CHANGED:
            case SDL_EVENT_DISPLAY_USABLE_BOUNDS_CHANGED: {
                // How exhilarating. This handles duplicates and everything, don't worry.
                _glfwRefreshMonitorsSDL3();
            }

            default: {
//                // Debugging
//                char buffer[1024];
//                SDL_GetEventDescription(&event, buffer, sizeof(buffer));
//                _glfwInputError(GLFW_FEATURE_UNIMPLEMENTED, "SDL: Event is unimplemented: %s ", buffer);
            }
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
    // NOTE: Inconsistent behaviour with X11/Wayland backends. Not sure why.
    // Possibly related https://github.com/libsdl-org/SDL/issues/14811

    // GLFW timeout is in seconds; SDL expects milliseconds.
    Sint32 timeout_ms = (Sint32)(timeout * 1000.0);
    if (timeout_ms < 0) timeout_ms = 0;

    SDL_WaitEventTimeout(NULL, timeout); // Blocking till event found or timeout.
    _glfwPollEventsSDL3(); // Consume all events, as needed by GLFW spec
}

void _glfwPostEmptyEventSDL3(void)
{
    SDL_Event event = { 0 };
    event.type = SDL_EVENT_USER;
    _glfwSdlCheckError(SDL_PushEvent(&event)); // Note: This is subject to event filter, don't set it! Maybe swap to SDL_PeekEvent.
}

void _glfwGetCursorPosSDL3(_GLFWwindow* window, double* xpos, double* ypos)
{
    // If outside of our window don't return anything
    if (_glfwSdlCheckError(SDL_GetMouseFocus() != window->sdl3.sdl_window)) return;
    float x, y;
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

    if (shape == GLFW_ARROW_CURSOR) {
        shape = SDL_SYSTEM_CURSOR_DEFAULT;
    } else if (shape == GLFW_IBEAM_CURSOR) {
        shape = SDL_SYSTEM_CURSOR_TEXT;
    } else if (shape == GLFW_CROSSHAIR_CURSOR) {
        shape = SDL_SYSTEM_CURSOR_CROSSHAIR;
    } else if (shape == GLFW_POINTING_HAND_CURSOR) {
        shape = SDL_SYSTEM_CURSOR_POINTER;
    } else if (shape == GLFW_RESIZE_EW_CURSOR) {
        shape = SDL_SYSTEM_CURSOR_EW_RESIZE;
    } else if (shape == GLFW_RESIZE_NS_CURSOR) {
        shape = SDL_SYSTEM_CURSOR_NS_RESIZE;
    } else if (shape == GLFW_RESIZE_NWSE_CURSOR) {
        shape = SDL_SYSTEM_CURSOR_NWSE_RESIZE;
    } else if (shape == GLFW_RESIZE_NESW_CURSOR) {
        shape = SDL_SYSTEM_CURSOR_NESW_RESIZE;
    } else if (shape == GLFW_RESIZE_ALL_CURSOR) {
        shape = SDL_SYSTEM_CURSOR_MOVE;
    } else if (shape == GLFW_NOT_ALLOWED_CURSOR) {
        shape = SDL_SYSTEM_CURSOR_NOT_ALLOWED;
    }
    cursor->sdl3.sdl3_cursor = SDL_CreateSystemCursor(shape);
    return _glfwSdlCheckError(cursor->sdl3.sdl3_cursor);
}

void _glfwDestroyCursorSDL3(_GLFWcursor* cursor)
{
    // GLFW runs glfwSetCursor(window, NULL) for every window that had it set as the cursor before calling us
    // SDL transfers to default cursor upon destruction of in-use cursor
    // This has been fully handled, we can safely destroy it now

    SDL_DestroyCursor(cursor->sdl3.sdl3_cursor);
}

void _glfwSetCursorSDL3(_GLFWwindow* window, _GLFWcursor* cursor)
{
    // The rest is handled in MOUSE_ENTER/MOUSE_LEAVE events
    SDL_DestroyCursor(window->sdl3.window_cursor->sdl3.sdl3_cursor);
    window->sdl3.window_cursor = cursor;
    SDL_SetCursor(cursor->sdl3.sdl3_cursor);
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
    SDL_Rect area;
    area.h = window->preedit.cursorHeight;
    area.w = window->preedit.cursorWidth;
    area.x = window->preedit.cursorPosX;
    area.y = window->preedit.cursorPosY;

    _glfwSdlCheckError(SDL_SetTextInputArea(window->sdl3.sdl_window, &area, 0));
}

void _glfwResetPreeditTextSDL3(_GLFWwindow* window)
{
    _glfwSdlCheckError(SDL_ClearComposition(window->sdl3.sdl_window));
}

void _glfwSetIMEStatusSDL3(_GLFWwindow* window, int active)
{
    // No way to easily get _glfwInputIMEStatus cause the state of IME
    // is abstracted away. Just report the state of it as SDL does.
    // SDL_TextInputActive() returns the state of SDL IME, not platform.
    if (active) {
        _glfwSdlCheckError(SDL_StartTextInput(window->sdl3.sdl_window));
        _glfwInputIMEStatus(window);
    } else {
        _glfwSdlCheckError(SDL_StopTextInput(window->sdl3.sdl_window));
        _glfwInputIMEStatus(window);
    }
}

int _glfwGetIMEStatusSDL3(_GLFWwindow* window)
{
    return _glfwSdlCheckError(SDL_TextInputActive(window->sdl3.sdl_window));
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

//////////////////////////////////////////////////////////////////////////
//////                        GLFW public API                       //////
//////////////////////////////////////////////////////////////////////////


/*! @brief Runs the GLFW character callbacks.
 *
 *  This function runs the character callback of the specified window.
 *
 *  See [glfwSetCharCallback](@ref glfwSetCharCallback) and
 *  [glfwSetCharModsCallback](@ref glfwSetCharModsCallback) for more information.
 *
 *  The callback accepts only one character at a time. If a string with multiple characters
 *  are sent. It will invoke the callback multiple times.
 *
 *
 *  @param[in] window The window whose callback to set. Uses currently focused window if NULL.
 *  @param[in] string UTF-8 encoded string to send to the callback. Must be null terminated.
 *  @param[in] key_mods Bit field describing which [modifier keys](@ref mods) were.
 *  @param[in] characterEvent Whether to also run the [charMods](@ref GLFWcharmodsfun) callback.
 *
 *  @sa @ref input_char
 *
 *  @since Added since OLC-3.5.1
 *
 *  @ingroup input
 */
GLFWAPI void invokeGlfwCharCallback(_GLFWwindow* window, const char* string, int key_mods, GLFWbool characterEvent) {
    if (string && *string) {
        _glfwInputChar(window,
                       _glfwDecodeUTF8(&string),
                       key_mods,
                       characterEvent);
    }
}


//////////////////////////////////////////////////////////////////////////
//////                        GLFW native API                       //////
//////////////////////////////////////////////////////////////////////////

// Untested, please test
#ifdef __APPLE__
#include "cocoa_platform.h"
#include "assert.h"
#include <objc/message.h>
#include <objc/runtime.h>
GLFWAPI id glfwGetCocoaWindow(GLFWwindow* handle)
{
    _GLFW_REQUIRE_INIT_OR_RETURN(NULL);

    if (_glfw.platform.platformID != GLFW_PLATFORM_SDL3)
    {
        _glfwInputError(GLFW_PLATFORM_UNAVAILABLE,
                        "SDL: Platform not initialized");
        return NULL;
    }

    _GLFWwindow* window = (_GLFWwindow*) handle;
    assert(window != NULL);

    return SDL_GetPointerProperty(
        SDL_GetWindowProperties(window->sdl3.sdl_window),
        SDL_PROP_WINDOW_COCOA_WINDOW_POINTER,
        NULL
    );
}

GLFWAPI id glfwGetCocoaView(GLFWwindow* handle)
{
    _GLFW_REQUIRE_INIT_OR_RETURN(NULL);

    if (_glfw.platform.platformID != GLFW_PLATFORM_SDL3)
    {
        _glfwInputError(GLFW_PLATFORM_UNAVAILABLE,
                        "SDL: Platform not initialized");
        return NULL;
    }

    _GLFWwindow* window = (_GLFWwindow*) handle;
    assert(window != NULL);

    id cocoa_window = glfwGetCocoaWindow(handle);
    if (cocoa_window) {
        // Deepseek wrote this, someone test it please
        id (*msgSend)(id, SEL) = (void*)objc_msgSend;
        SEL sel = sel_registerName("contentView");

        return msgSend(cocoa_window, sel);
    }
    return NULL;
}
#endif // __APPLE__

#endif // _GLFW_SDL3