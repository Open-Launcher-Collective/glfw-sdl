//========================================================================
// GLFW 3.6 - www.glfw.org
//------------------------------------------------------------------------
// Copyright (c) 2016 Google Inc.
// Copyright (c) 2016-2019 Camilla Löwy <elmindreda@glfw.org>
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

#include <stdlib.h>
#include <string.h>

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
    _glfwGetVideoModeSDL3(window->monitor, &mode);
    _glfwGetMonitorPosSDL3(window->monitor,
                           &window->null.xpos,
                           &window->null.ypos);
    window->null.width = mode.width;
    window->null.height = mode.height;
}

static void acquireMonitor(_GLFWwindow* window)
{
    _glfwInputMonitorWindow(window->monitor, window);
}

static void releaseMonitor(_GLFWwindow* window)
{
    if (window->monitor->window != window)
        return;

    _glfwInputMonitorWindow(window->monitor, NULL);
}

static int createNativeWindow(_GLFWwindow* window,
                              const _GLFWwndconfig* wndconfig,
                              const _GLFWfbconfig* fbconfig)
{

}

bool _glfwSdlCheckError(bool succeeded)
{
    if (!succeeded)
    {
        const char* error = SDL_GetError();
        if (error && *error)
            _glfwInputError(GLFW_PLATFORM_ERROR, "SDL: %s", error);
    }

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



SDL_Surface* glfwImageToSDLSurface(const GLFWimage* image)
{
    if (!image || !image->pixels || image->width <= 0 || image->height <= 0)
        return NULL;
    SDL_Surface* result = SDL_CreateSurfaceFrom(
        image->width,
        image->height,
        SDL_PIXELFORMAT_RGBA32,
        image->pixels,
        image->width * 4
    );
    _glfwSdlCheckError(result);
    return result;
}
static bool SDLCALL watch_events(void *userdata, SDL_Event *e)
{
    if (e->type == SDL_EVENT_WINDOW_MOUSE_ENTER) {
        const _GLFWwindow *GLFWwindow = userdata;
        if (e->window.windowID == SDL_GetWindowID(GLFWwindow->sdl3.sdl_window))
            _glfwSdlCheckError(SDL_SetCursor(GLFWwindow->cursor->sdl3.sdl3_cursor));
    }

    return true; // dont consume the event, just watch
}

void set_SDL_flag_from_GLFW_hint(bool glfwHint, Uint64 sdl_flag_to_add, Uint64* sdl_window_flags) {
    if (glfwHint) {
        *sdl_window_flags |= sdl_flag_to_add;
    }
}

//////////////////////////////////////////////////////////////////////////
//////                       GLFW platform API                      //////
//////////////////////////////////////////////////////////////////////////

GLFWbool _glfwCreateWindowSDL3(_GLFWwindow* window,
                               const _GLFWwndconfig* wndconfig,
                               const _GLFWctxconfig* ctxconfig,
                               const _GLFWfbconfig* fbconfig)
{

    // Convert SDL_Window creation flags
    Uint64 sdl_window_flags = SDL_UINT64_C(0x0000000000000000);

    if (window->monitor != NULL) {
        sdl_window_flags |= SDL_WINDOW_FULLSCREEN;
        // NOTE: After window creation, use SDL_SetWindowPosition to move to the correct display
        /*
            int count;
            SDL_DisplayID *displays = SDL_GetDisplays(&count);

            int target = 1; // display index you want
            if (target >= 0 && target < count) {
                SDL_Rect bounds;
                int w, h;

                SDL_GetDisplayBounds(displays[target], &bounds);
                SDL_GetWindowSize(window, &w, &h);

                SDL_SetWindowPosition(window,
                    bounds.x + (bounds.w - w) / 2,
                    bounds.y + (bounds.h - h) / 2);

                SDL_SetWindowFullscreen(window, true);
            }
        */
    }
    set_SDL_flag_from_GLFW_hint(window->resizable, SDL_WINDOW_RESIZABLE, &sdl_window_flags);


    switch (ctxconfig->client) {
        case GLFW_OPENGL_API:
        case GLFW_OPENGL_ES_API:
            sdl_window_flags |= SDL_WINDOW_OPENGL;
        case GLFW_NO_API:
            sdl_window_flags |= SDL_WINDOW_VULKAN;
            sdl_window_flags |= SDL_WINDOW_METAL;
    }



    // Do GLFW -> SDL hint/flag conversion here and save SDL_Window struct to _GLFWwindow platform-specific struct
    if (!createNativeWindow(window, wndconfig, fbconfig))
        return GLFW_FALSE;


    // We ignore whether this says GLFW_EGL_CONTEXT_API because SDL doesn't give you an option to pick. It's automatic.
    if (ctxconfig->source == GLFW_OSMESA_CONTEXT_API)
    {
        _glfwInputError(GLFW_FEATURE_UNAVAILABLE,
            "SDL: OSMesa is not supported. Mesa upstream has dropped support since 25.1.0.\n"
                    "See https://gitlab.freedesktop.org/mesa/mesa/-/commit/027ccd96.\n"
                    "Please use EGL surfaceless.");
    }

    if (wndconfig->mousePassthrough)
        _glfwSetWindowMousePassthroughSDL3(window, GLFW_TRUE);

    if (window->monitor)
    {
        _glfwShowWindowSDL3(window);
        _glfwFocusWindowSDL3(window);
        acquireMonitor(window);

        if (wndconfig->centerCursor)
            _glfwCenterCursorInContentArea(window);
    }
    else
    {
        if (wndconfig->visible)
        {
            _glfwShowWindowSDL3(window);
            if (wndconfig->focused)
                _glfwFocusWindowSDL3(window);
        }
    }

    return GLFW_TRUE;
}

void _glfwDestroyWindowSDL3(_GLFWwindow* window)
{
    if (window->monitor)
        releaseMonitor(window);

    if (_glfw.null.focusedWindow == window)
        _glfw.null.focusedWindow = NULL;

    if (window->context.destroy)
        window->context.destroy(window);
}

void _glfwSetWindowTitleSDL3(_GLFWwindow* window, const char* title)
{
}

void _glfwSetWindowIconSDL3(_GLFWwindow* window, int count, const GLFWimage* images)
{
}

void _glfwSetWindowMonitorSDL3(_GLFWwindow* window,
                               _GLFWmonitor* monitor,
                               int xpos, int ypos,
                               int width, int height,
                               int refreshRate)
{
    if (window->monitor == monitor)
    {
        if (!monitor)
        {
            _glfwSetWindowPosSDL3(window, xpos, ypos);
            _glfwSetWindowSizeSDL3(window, width, height);
        }

        return;
    }

    if (window->monitor)
        releaseMonitor(window);

    _glfwInputWindowMonitor(window, monitor);

    if (window->monitor)
    {
        window->null.visible = GLFW_TRUE;
        acquireMonitor(window);
        fitToMonitor(window);
    }
    else
    {
        _glfwSetWindowPosSDL3(window, xpos, ypos);
        _glfwSetWindowSizeSDL3(window, width, height);
    }
}

void _glfwGetWindowPosSDL3(_GLFWwindow* window, int* xpos, int* ypos)
{
    if (xpos)
        *xpos = window->null.xpos;
    if (ypos)
        *ypos = window->null.ypos;
}

void _glfwSetWindowPosSDL3(_GLFWwindow* window, int xpos, int ypos)
{
    if (window->monitor)
        return;

    if (window->null.xpos != xpos || window->null.ypos != ypos)
    {
        window->null.xpos = xpos;
        window->null.ypos = ypos;
        _glfwInputWindowPos(window, xpos, ypos);
    }
}

void _glfwGetWindowSizeSDL3(_GLFWwindow* window, int* width, int* height)
{
    if (width)
        *width = window->null.width;
    if (height)
        *height = window->null.height;
}

void _glfwSetWindowSizeSDL3(_GLFWwindow* window, int width, int height)
{
    if (window->monitor)
        return;

    if (window->null.width != width || window->null.height != height)
    {
        window->null.width = width;
        window->null.height = height;
        _glfwInputFramebufferSize(window, width, height);
        _glfwInputWindowDamage(window);
        _glfwInputWindowSize(window, width, height);
    }
}

void _glfwSetWindowSizeLimitsSDL3(_GLFWwindow* window,
                                  int minwidth, int minheight,
                                  int maxwidth, int maxheight)
{
    int width = window->null.width;
    int height = window->null.height;
    applySizeLimits(window, &width, &height);
    _glfwSetWindowSizeSDL3(window, width, height);
}

void _glfwSetWindowAspectRatioSDL3(_GLFWwindow* window, int n, int d)
{
    int width = window->null.width;
    int height = window->null.height;
    applySizeLimits(window, &width, &height);
    _glfwSetWindowSizeSDL3(window, width, height);
}

void _glfwGetFramebufferSizeSDL3(_GLFWwindow* window, int* width, int* height)
{
    if (width)
        *width = window->null.width;
    if (height)
        *height = window->null.height;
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
            releaseMonitor(window);
    }
}

void _glfwRestoreWindowSDL3(_GLFWwindow* window)
{
    if (window->null.iconified)
    {
        window->null.iconified = GLFW_FALSE;
        _glfwInputWindowIconify(window, GLFW_FALSE);

        if (window->monitor)
            acquireMonitor(window);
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
    window->null.visible = GLFW_TRUE;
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
    _GLFWwindow* previous;

    if (_glfw.null.focusedWindow == window)
        return;

    if (!window->null.visible)
        return;

    previous = _glfw.null.focusedWindow;
    _glfw.null.focusedWindow = window;

    if (previous)
    {
        _glfwInputWindowFocus(previous, GLFW_FALSE);
        if (previous->monitor && previous->autoIconify)
            _glfwIconifyWindowSDL3(previous);
    }

    _glfwInputWindowFocus(window, GLFW_TRUE);
}

GLFWbool _glfwWindowFocusedSDL3(_GLFWwindow* window)
{
    return _glfw.null.focusedWindow == window;
}

GLFWbool _glfwWindowIconifiedSDL3(_GLFWwindow* window)
{
    return window->null.iconified;
}

GLFWbool _glfwWindowVisibleSDL3(_GLFWwindow* window)
{
    return window->null.visible;
}

void _glfwPollEventsSDL3(void)
{
    SDL_Event event;
    while (SDL_PollEvent(&event))
    {
        // TODO: Implement all of the events...
        // SDL will produce the events based on its backend, we just have to process them into glfw calls for the app
        // The intenal APIs you need are in input.c, they trigger the callbacks for you too, dw about them
        // processSDLEvent(event)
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
    SDL_PushEvent(&event); // Note: This is subject to event filter, don't set it!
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
    cursor->sdl3.sdl3_cursor = SDL_CreateColorCursor(glfwImageToSDLSurface(image), xhot, yhot);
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
        SDL_RemoveEventWatch(watch_events, window);
        _glfwSdlCheckError(SDL_SetCursor(SDL_GetDefaultCursor()));
    }

    // There is no way to have the "per-window" behaviour cleanly, so use events to swap cursors
    _glfwSdlCheckError(SDL_AddEventWatch(watch_events, window));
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