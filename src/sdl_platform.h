//========================================================================
// GLFW 3.6 SDL - www.glfw.org
//------------------------------------------------------------------------
// Copyright (c) 2016 Google Inc.
// Copyright (c) 2016-2017 Camilla Löwy <elmindreda@glfw.org>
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
#define GLFW_SDL3_WINDOW_STATE          _GLFWwindowSDL3 sdl3;
#define GLFW_SDL3_LIBRARY_WINDOW_STATE  _GLFWlibrarySDL3 sdl3;

#define GLFW_SDL3_MONITOR_STATE         _GLFWmonitorSDL3 sdl3;
#define GLFW_SDL3_CURSOR_STATE          _GLFWcursorSDL3 sdl3;

#define GLFW_SDL_CONTEXT_STATE          _GLFWcontextSDL3 sdl3;

#define GLFW_SDL_WIN_PROP_NAME "GLFW_WINDOW"
#define GLFW_SDL_JOY_PROP_NAME "GLFW_JOYSTICK"
#define SDL_SUBSYSTEMS SDL_INIT_VIDEO | SDL_INIT_GAMEPAD
#define SDL_MAIN_HANDLED 1
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

// SDL3-specific per-window data
//
typedef struct _GLFWwindowSDL3
{
    SDL_Window *sdl_window;
    SDL_WindowFlags sdl_window_flags;
    // Incomplete copy, missing title.
    _GLFWwndconfig* glfw_wndconfig; // Needed cause we defer window creation for Vulkan and Metal support
    _GLFWcursor* window_cursor; // Needed cause SDL cursors are global rather than window specific
    bool was_minimized;
    bool was_maximized;
    struct dropped {
        char **file_paths;
        int file_path_count;
        int file_buffer_count;
    } dropped;
} _GLFWwindowSDL3;

// SDL3-specific per-monitor data
//
typedef struct _GLFWmonitorSDL3
{
    SDL_DisplayID sdl_display_id;
    // MUST BE SDL_FREE'ED AFTER USE. This is synced in count and order with normal GLFW modes list
    SDL_DisplayMode** sdl_display_modes;
    bool null_mode; // Whether the monitor is actually using dummy modes due to 0 modes being returned, presumed to be in XR environment.
} _GLFWmonitorSDL3;

// SDL3-specific per-cursor data
//
typedef struct _GLFWcursorSDL3
{
    SDL_Cursor *sdl3_cursor;
} _GLFWcursorSDL3;

// SDL3-specific global data
//
typedef struct _GLFWlibrarySDL3
{
    // SDL Scancode to GLFW key LUT
    short int        keycodes[SDL_SCANCODE_COUNT];
    // GLFW key to SDL Scancode LUT
    SDL_Scancode         scancodes[GLFW_KEY_LAST + 1];
} _GLFWlibrarySDL3;

// SDL-specific per-context data
//
typedef struct _GLFWcontextSDL3
{
    SDL_GLContext context;
} _GLFWcontextSDL3;

GLFWbool _glfwConnectSDL3(int platformID, _GLFWplatform* platform);
int _glfwInitSDL3(void);
void _glfwTerminateSDL3(void);

void _glfwFreeMonitorSDL3(_GLFWmonitor* monitor);
void _glfwGetMonitorPosSDL3(_GLFWmonitor* monitor, int* xpos, int* ypos);
void _glfwGetMonitorContentScaleSDL3(_GLFWmonitor* monitor, float* xscale, float* yscale);
void _glfwGetMonitorWorkareaSDL3(_GLFWmonitor* monitor, int* xpos, int* ypos, int* width, int* height);
GLFWvidmode* _glfwGetVideoModesSDL3(_GLFWmonitor* monitor, int* found);
GLFWbool _glfwGetVideoModeSDL3(_GLFWmonitor* monitor, GLFWvidmode* mode);
GLFWbool _glfwGetGammaRampSDL3(_GLFWmonitor* monitor, GLFWgammaramp* ramp);
void _glfwSetGammaRampSDL3(_GLFWmonitor* monitor, const GLFWgammaramp* ramp);

_GLFWmonitor* _glfwGetMonitorFromSDL(SDL_DisplayID sdl_display);
GLFWbool _glfwInitMonitorsSDL3(void);
GLFWbool _glfwRefreshMonitorsSDL3(void);

GLFWbool _glfwCreateWindowSDL3(_GLFWwindow* window, const _GLFWwndconfig* wndconfig, const _GLFWctxconfig* ctxconfig, const _GLFWfbconfig* fbconfig);
void _glfwDestroyWindowSDL3(_GLFWwindow* window);
void _glfwSetWindowTitleSDL3(_GLFWwindow* window, const char* title);
void _glfwSetWindowIconSDL3(_GLFWwindow* window, int count, const GLFWimage* images);
void _glfwSetWindowMonitorSDL3(_GLFWwindow* window, _GLFWmonitor* monitor, int xpos, int ypos, int width, int height, int refreshRate);
void _glfwGetWindowPosSDL3(_GLFWwindow* window, int* xpos, int* ypos);
void _glfwSetWindowPosSDL3(_GLFWwindow* window, int xpos, int ypos);
void _glfwGetWindowSizeSDL3(_GLFWwindow* window, int* width, int* height);
void _glfwSetWindowSizeSDL3(_GLFWwindow* window, int width, int height);
void _glfwSetWindowSizeLimitsSDL3(_GLFWwindow* window, int minwidth, int minheight, int maxwidth, int maxheight);
void _glfwSetWindowAspectRatioSDL3(_GLFWwindow* window, int numer, int denom);
void _glfwGetFramebufferSizeSDL3(_GLFWwindow* window, int* width, int* height);
void _glfwGetWindowFrameSizeSDL3(_GLFWwindow* window, int* left, int* top, int* right, int* bottom);
void _glfwGetWindowContentScaleSDL3(_GLFWwindow* window, float* xscale, float* yscale);
void _glfwIconifyWindowSDL3(_GLFWwindow* window);
void _glfwRestoreWindowSDL3(_GLFWwindow* window);
void _glfwMaximizeWindowSDL3(_GLFWwindow* window);
GLFWbool _glfwWindowMaximizedSDL3(_GLFWwindow* window);
GLFWbool _glfwWindowHoveredSDL3(_GLFWwindow* window);
GLFWbool _glfwFramebufferTransparentSDL3(_GLFWwindow* window);
void _glfwSetWindowResizableSDL3(_GLFWwindow* window, GLFWbool enabled);
void _glfwSetWindowDecoratedSDL3(_GLFWwindow* window, GLFWbool enabled);
void _glfwSetWindowFloatingSDL3(_GLFWwindow* window, GLFWbool enabled);
void _glfwSetWindowMousePassthroughSDL3(_GLFWwindow* window, GLFWbool enabled);
float _glfwGetWindowOpacitySDL3(_GLFWwindow* window);
void _glfwSetWindowOpacitySDL3(_GLFWwindow* window, float opacity);
void _glfwSetRawMouseMotionSDL3(_GLFWwindow *window, GLFWbool enabled);
GLFWbool _glfwRawMouseMotionSupportedSDL3(void);
void _glfwShowWindowSDL3(_GLFWwindow* window);
void _glfwRequestWindowAttentionSDL3(_GLFWwindow* window);
void _glfwHideWindowSDL3(_GLFWwindow* window);
void _glfwFocusWindowSDL3(_GLFWwindow* window);
GLFWbool _glfwWindowFocusedSDL3(_GLFWwindow* window);
GLFWbool _glfwWindowIconifiedSDL3(_GLFWwindow* window);
GLFWbool _glfwWindowVisibleSDL3(_GLFWwindow* window);
void _glfwPollEventsSDL3(void);
void _glfwWaitEventsSDL3(void);
void _glfwWaitEventsTimeoutSDL3(double timeout);
void _glfwPostEmptyEventSDL3(void);
void _glfwGetCursorPosSDL3(_GLFWwindow* window, double* xpos, double* ypos);
void _glfwSetCursorPosSDL3(_GLFWwindow* window, double x, double y);
void _glfwSetCursorModeSDL3(_GLFWwindow* window, int mode);
GLFWbool _glfwCreateCursorSDL3(_GLFWcursor* cursor, const GLFWimage* image, int xhot, int yhot);
GLFWbool _glfwCreateStandardCursorSDL3(_GLFWcursor* cursor, int shape);
void _glfwDestroyCursorSDL3(_GLFWcursor* cursor);
void _glfwSetCursorSDL3(_GLFWwindow* window, _GLFWcursor* cursor);
void _glfwSetClipboardStringSDL3(const char* string);
const char* _glfwGetClipboardStringSDL3(void);
const char* _glfwGetScancodeNameSDL3(int scancode);
int _glfwGetKeyScancodeSDL3(int key);

void _glfwUpdatePreeditCursorRectangleSDL3(_GLFWwindow* window);
void _glfwResetPreeditTextSDL3(_GLFWwindow* window);
void _glfwSetIMEStatusSDL3(_GLFWwindow* window, int active);
int _glfwGetIMEStatusSDL3(_GLFWwindow* window);

void _glfwGetRequiredInstanceExtensionsSDL3(char** extensions);
GLFWbool _glfwGetPhysicalDevicePresentationSupportSDL3(VkInstance instance, VkPhysicalDevice device, uint32_t queuefamily);
VkResult _glfwCreateWindowSurfaceSDL3(VkInstance instance, _GLFWwindow* window, const VkAllocationCallbacks* allocator, VkSurfaceKHR* surface);

#define _glfwSdlCheckError(expr) \
    _glfwSdlCheckErrorTraced((expr), #expr, __func__)

#define _glfwSdlCheckStringError(expr) \
    _glfwSdlCheckStringErrorTraced((expr), #expr, __func__)
bool _glfwSdlCheckErrorTraced(const bool succeeded, const char* expr_str, const char* func);
const char* _glfwSdlCheckStringErrorTraced(const char* value, const char* expr_str, const char* func);

