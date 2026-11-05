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

#include "internal.h"

//////////////////////////////////////////////////////////////////////////
//////                       GLFW platform API                      //////
//////////////////////////////////////////////////////////////////////////

GLFWbool _glfwConnectSDL3(int platformID, _GLFWplatform* platform)
{
    const _GLFWplatform sdl3 =
    {
        .platformID = GLFW_PLATFORM_SDL3,
        .init = _glfwInitSDL3,
        .terminate = _glfwTerminateSDL3,
        .getCursorPos = _glfwGetCursorPosSDL3,
        .setCursorPos = _glfwSetCursorPosSDL3,
        .setCursorMode = _glfwSetCursorModeSDL3,
        .setRawMouseMotion = _glfwSetRawMouseMotionSDL3,
        .rawMouseMotionSupported = _glfwRawMouseMotionSupportedSDL3,
        .createCursor = _glfwCreateCursorSDL3,
        .createStandardCursor = _glfwCreateStandardCursorSDL3,
        .destroyCursor = _glfwDestroyCursorSDL3,
        .setCursor = _glfwSetCursorSDL3,
        .getScancodeName = _glfwGetScancodeNameSDL3,
        .getKeyScancode = _glfwGetKeyScancodeSDL3,
        .setClipboardString = _glfwSetClipboardStringSDL3,
        .getClipboardString = _glfwGetClipboardStringSDL3,
        // IME
        .updatePreeditCursorRectangle = _glfwUpdatePreeditCursorRectangleSDL3,
        .resetPreeditText = _glfwResetPreeditTextSDL3,
        .setIMEStatus = _glfwSetIMEStatusSDL3,
        .getIMEStatus = _glfwGetIMEStatusSDL3,

        .initJoysticks = _glfwInitJoysticksSDL3,
        .terminateJoysticks = _glfwTerminateJoysticksSDL3,
        .pollJoystick = _glfwPollJoystickSDL3,
        .getMappingName = _glfwGetMappingNameSDL3,
        .updateGamepadGUID = _glfwUpdateGamepadGUIDSDL3,

        .freeMonitor = _glfwFreeMonitorSDL3,
        .getMonitorPos = _glfwGetMonitorPosSDL3,
        .getMonitorContentScale = _glfwGetMonitorContentScaleSDL3,
        .getMonitorWorkarea = _glfwGetMonitorWorkareaSDL3,
        .getVideoModes = _glfwGetVideoModesSDL3,
        .getVideoMode = _glfwGetVideoModeSDL3,
        .getGammaRamp = _glfwGetGammaRampSDL3,
        .setGammaRamp = _glfwSetGammaRampSDL3,
        .createWindow = _glfwCreateWindowSDL3,
        .destroyWindow = _glfwDestroyWindowSDL3,
        .setWindowTitle = _glfwSetWindowTitleSDL3,
        .setWindowIcon = _glfwSetWindowIconSDL3,
        .getWindowPos = _glfwGetWindowPosSDL3,
        .setWindowPos = _glfwSetWindowPosSDL3,
        .getWindowSize = _glfwGetWindowSizeSDL3,
        .setWindowSize = _glfwSetWindowSizeSDL3,
        .setWindowSizeLimits = _glfwSetWindowSizeLimitsSDL3,
        .setWindowAspectRatio = _glfwSetWindowAspectRatioSDL3,
        .getFramebufferSize = _glfwGetFramebufferSizeSDL3,
        .getWindowFrameSize = _glfwGetWindowFrameSizeSDL3,
        .getWindowContentScale = _glfwGetWindowContentScaleSDL3,
        .iconifyWindow = _glfwIconifyWindowSDL3,
        .restoreWindow = _glfwRestoreWindowSDL3,
        .maximizeWindow = _glfwMaximizeWindowSDL3,
        .showWindow = _glfwShowWindowSDL3,
        .hideWindow = _glfwHideWindowSDL3,
        .requestWindowAttention = _glfwRequestWindowAttentionSDL3,
        .focusWindow = _glfwFocusWindowSDL3,
        .setWindowMonitor = _glfwSetWindowMonitorSDL3,
        .windowFocused = _glfwWindowFocusedSDL3,
        .windowIconified = _glfwWindowIconifiedSDL3,
        .windowVisible = _glfwWindowVisibleSDL3,
        .windowMaximized = _glfwWindowMaximizedSDL3,
        .windowHovered = _glfwWindowHoveredSDL3,
        .framebufferTransparent = _glfwFramebufferTransparentSDL3,
        .getWindowOpacity = _glfwGetWindowOpacitySDL3,
        .setWindowResizable = _glfwSetWindowResizableSDL3,
        .setWindowDecorated = _glfwSetWindowDecoratedSDL3,
        .setWindowFloating = _glfwSetWindowFloatingSDL3,
        .setWindowOpacity = _glfwSetWindowOpacitySDL3,
        .setWindowMousePassthrough = _glfwSetWindowMousePassthroughSDL3,
        .pollEvents = _glfwPollEventsSDL3,
        .waitEvents = _glfwWaitEventsSDL3,
        .waitEventsTimeout = _glfwWaitEventsTimeoutSDL3,
        .postEmptyEvent = _glfwPostEmptyEventSDL3,
        //// Used by _glfwInitEGL(), which we don't use because SDL does it for us.
        // .getEGLPlatform = _glfwGetEGLPlatformSDL3,
        // .getEGLNativeDisplay = _glfwGetEGLNativeDisplaySDL3,
        // .getEGLNativeWindow = _glfwGetEGLNativeWindowSDL3,
        .getRequiredInstanceExtensions = _glfwGetRequiredInstanceExtensionsSDL3,
        .getPhysicalDevicePresentationSupport = _glfwGetPhysicalDevicePresentationSupportSDL3,
        .createWindowSurface = _glfwCreateWindowSurfaceSDL3
    };

    *platform = sdl3;
    return GLFW_TRUE;
}


static const struct
{
    int key;
    SDL_Scancode scancode;
} keymap[] = {
    /* Printable keys */
    { GLFW_KEY_SPACE,         SDL_SCANCODE_SPACE },
    { GLFW_KEY_APOSTROPHE,    SDL_SCANCODE_APOSTROPHE },
    { GLFW_KEY_COMMA,         SDL_SCANCODE_COMMA },
    { GLFW_KEY_MINUS,         SDL_SCANCODE_MINUS },
    { GLFW_KEY_PERIOD,        SDL_SCANCODE_PERIOD },
    { GLFW_KEY_SLASH,         SDL_SCANCODE_SLASH },

    { GLFW_KEY_0,             SDL_SCANCODE_0 },
    { GLFW_KEY_1,             SDL_SCANCODE_1 },
    { GLFW_KEY_2,             SDL_SCANCODE_2 },
    { GLFW_KEY_3,             SDL_SCANCODE_3 },
    { GLFW_KEY_4,             SDL_SCANCODE_4 },
    { GLFW_KEY_5,             SDL_SCANCODE_5 },
    { GLFW_KEY_6,             SDL_SCANCODE_6 },
    { GLFW_KEY_7,             SDL_SCANCODE_7 },
    { GLFW_KEY_8,             SDL_SCANCODE_8 },
    { GLFW_KEY_9,             SDL_SCANCODE_9 },

    { GLFW_KEY_SEMICOLON,     SDL_SCANCODE_SEMICOLON },
    { GLFW_KEY_EQUAL,         SDL_SCANCODE_EQUALS },

    { GLFW_KEY_A,             SDL_SCANCODE_A },
    { GLFW_KEY_B,             SDL_SCANCODE_B },
    { GLFW_KEY_C,             SDL_SCANCODE_C },
    { GLFW_KEY_D,             SDL_SCANCODE_D },
    { GLFW_KEY_E,             SDL_SCANCODE_E },
    { GLFW_KEY_F,             SDL_SCANCODE_F },
    { GLFW_KEY_G,             SDL_SCANCODE_G },
    { GLFW_KEY_H,             SDL_SCANCODE_H },
    { GLFW_KEY_I,             SDL_SCANCODE_I },
    { GLFW_KEY_J,             SDL_SCANCODE_J },
    { GLFW_KEY_K,             SDL_SCANCODE_K },
    { GLFW_KEY_L,             SDL_SCANCODE_L },
    { GLFW_KEY_M,             SDL_SCANCODE_M },
    { GLFW_KEY_N,             SDL_SCANCODE_N },
    { GLFW_KEY_O,             SDL_SCANCODE_O },
    { GLFW_KEY_P,             SDL_SCANCODE_P },
    { GLFW_KEY_Q,             SDL_SCANCODE_Q },
    { GLFW_KEY_R,             SDL_SCANCODE_R },
    { GLFW_KEY_S,             SDL_SCANCODE_S },
    { GLFW_KEY_T,             SDL_SCANCODE_T },
    { GLFW_KEY_U,             SDL_SCANCODE_U },
    { GLFW_KEY_V,             SDL_SCANCODE_V },
    { GLFW_KEY_W,             SDL_SCANCODE_W },
    { GLFW_KEY_X,             SDL_SCANCODE_X },
    { GLFW_KEY_Y,             SDL_SCANCODE_Y },
    { GLFW_KEY_Z,             SDL_SCANCODE_Z },

    { GLFW_KEY_LEFT_BRACKET,  SDL_SCANCODE_LEFTBRACKET },
    { GLFW_KEY_BACKSLASH,     SDL_SCANCODE_BACKSLASH },
    { GLFW_KEY_RIGHT_BRACKET, SDL_SCANCODE_RIGHTBRACKET },
    { GLFW_KEY_GRAVE_ACCENT,  SDL_SCANCODE_GRAVE },

    /* Non-US keys; verify these choices for your target platforms. */
    { GLFW_KEY_WORLD_1,       SDL_SCANCODE_NONUSBACKSLASH },
    { GLFW_KEY_WORLD_2,       SDL_SCANCODE_NONUSHASH },

    /* Function and navigation keys */
    { GLFW_KEY_ESCAPE,        SDL_SCANCODE_ESCAPE },
    { GLFW_KEY_ENTER,         SDL_SCANCODE_RETURN },
    { GLFW_KEY_TAB,           SDL_SCANCODE_TAB },
    { GLFW_KEY_BACKSPACE,     SDL_SCANCODE_BACKSPACE },
    { GLFW_KEY_INSERT,        SDL_SCANCODE_INSERT },
    { GLFW_KEY_DELETE,        SDL_SCANCODE_DELETE },
    { GLFW_KEY_RIGHT,         SDL_SCANCODE_RIGHT },
    { GLFW_KEY_LEFT,          SDL_SCANCODE_LEFT },
    { GLFW_KEY_DOWN,          SDL_SCANCODE_DOWN },
    { GLFW_KEY_UP,            SDL_SCANCODE_UP },
    { GLFW_KEY_PAGE_UP,       SDL_SCANCODE_PAGEUP },
    { GLFW_KEY_PAGE_DOWN,     SDL_SCANCODE_PAGEDOWN },
    { GLFW_KEY_HOME,          SDL_SCANCODE_HOME },
    { GLFW_KEY_END,           SDL_SCANCODE_END },

    { GLFW_KEY_CAPS_LOCK,     SDL_SCANCODE_CAPSLOCK },
    { GLFW_KEY_SCROLL_LOCK,   SDL_SCANCODE_SCROLLLOCK },
    { GLFW_KEY_NUM_LOCK,      SDL_SCANCODE_NUMLOCKCLEAR },
    { GLFW_KEY_PRINT_SCREEN,  SDL_SCANCODE_PRINTSCREEN },
    { GLFW_KEY_PAUSE,         SDL_SCANCODE_PAUSE },

    { GLFW_KEY_F1,            SDL_SCANCODE_F1 },
    { GLFW_KEY_F2,            SDL_SCANCODE_F2 },
    { GLFW_KEY_F3,            SDL_SCANCODE_F3 },
    { GLFW_KEY_F4,            SDL_SCANCODE_F4 },
    { GLFW_KEY_F5,            SDL_SCANCODE_F5 },
    { GLFW_KEY_F6,            SDL_SCANCODE_F6 },
    { GLFW_KEY_F7,            SDL_SCANCODE_F7 },
    { GLFW_KEY_F8,            SDL_SCANCODE_F8 },
    { GLFW_KEY_F9,            SDL_SCANCODE_F9 },
    { GLFW_KEY_F10,           SDL_SCANCODE_F10 },
    { GLFW_KEY_F11,           SDL_SCANCODE_F11 },
    { GLFW_KEY_F12,           SDL_SCANCODE_F12 },
    { GLFW_KEY_F13,           SDL_SCANCODE_F13 },
    { GLFW_KEY_F14,           SDL_SCANCODE_F14 },
    { GLFW_KEY_F15,           SDL_SCANCODE_F15 },
    { GLFW_KEY_F16,           SDL_SCANCODE_F16 },
    { GLFW_KEY_F17,           SDL_SCANCODE_F17 },
    { GLFW_KEY_F18,           SDL_SCANCODE_F18 },
    { GLFW_KEY_F19,           SDL_SCANCODE_F19 },
    { GLFW_KEY_F20,           SDL_SCANCODE_F20 },
    { GLFW_KEY_F21,           SDL_SCANCODE_F21 },
    { GLFW_KEY_F22,           SDL_SCANCODE_F22 },
    { GLFW_KEY_F23,           SDL_SCANCODE_F23 },
    { GLFW_KEY_F24,           SDL_SCANCODE_F24 },
    { GLFW_KEY_F25,           SDL_SCANCODE_UNKNOWN }, // SDL has no F25

    /* Keypad */
    { GLFW_KEY_KP_0,          SDL_SCANCODE_KP_0 },
    { GLFW_KEY_KP_1,          SDL_SCANCODE_KP_1 },
    { GLFW_KEY_KP_2,          SDL_SCANCODE_KP_2 },
    { GLFW_KEY_KP_3,          SDL_SCANCODE_KP_3 },
    { GLFW_KEY_KP_4,          SDL_SCANCODE_KP_4 },
    { GLFW_KEY_KP_5,          SDL_SCANCODE_KP_5 },
    { GLFW_KEY_KP_6,          SDL_SCANCODE_KP_6 },
    { GLFW_KEY_KP_7,          SDL_SCANCODE_KP_7 },
    { GLFW_KEY_KP_8,          SDL_SCANCODE_KP_8 },
    { GLFW_KEY_KP_9,          SDL_SCANCODE_KP_9 },
    { GLFW_KEY_KP_DECIMAL,    SDL_SCANCODE_KP_DECIMAL },
    { GLFW_KEY_KP_DIVIDE,     SDL_SCANCODE_KP_DIVIDE },
    { GLFW_KEY_KP_MULTIPLY,   SDL_SCANCODE_KP_MULTIPLY },
    { GLFW_KEY_KP_SUBTRACT,   SDL_SCANCODE_KP_MINUS },
    { GLFW_KEY_KP_ADD,        SDL_SCANCODE_KP_PLUS },
    { GLFW_KEY_KP_ENTER,      SDL_SCANCODE_KP_ENTER },
    { GLFW_KEY_KP_EQUAL,      SDL_SCANCODE_KP_EQUALS },

    /* Modifiers and menu */
    { GLFW_KEY_LEFT_SHIFT,    SDL_SCANCODE_LSHIFT },
    { GLFW_KEY_LEFT_CONTROL,  SDL_SCANCODE_LCTRL },
    { GLFW_KEY_LEFT_ALT,      SDL_SCANCODE_LALT },
    { GLFW_KEY_LEFT_SUPER,    SDL_SCANCODE_LGUI },
    { GLFW_KEY_RIGHT_SHIFT,   SDL_SCANCODE_RSHIFT },
    { GLFW_KEY_RIGHT_CONTROL, SDL_SCANCODE_RCTRL },
    { GLFW_KEY_RIGHT_ALT,     SDL_SCANCODE_RALT },
    { GLFW_KEY_RIGHT_SUPER,   SDL_SCANCODE_RGUI },
    { GLFW_KEY_MENU,          SDL_SCANCODE_APPLICATION },
};

int _glfwInitSDL3(void)
{
    memset(_glfw.sdl3.keycodes, -1, sizeof(_glfw.sdl3.keycodes));
    memset(_glfw.sdl3.scancodes, -1, sizeof(_glfw.sdl3.scancodes));

    for (size_t i = 0; i <= GLFW_KEY_LAST; ++i)
        _glfw.sdl3.scancodes[i] = SDL_SCANCODE_UNKNOWN;
    // TESTME
    // Find the SDL key code -> GLFW key code mapping
    for (int i = 0; i < sizeof(keymap) / sizeof(keymap[0]); i++)
    {
        const int keycode = keymap[i].key;
        const SDL_Scancode scancode = keymap[i].scancode;

        if (scancode == SDL_SCANCODE_UNKNOWN)
            continue;

        _glfw.sdl3.keycodes[scancode] = keycode;
        _glfw.sdl3.scancodes[keycode] = scancode;
    }
    SDL_SetHint(SDL_HINT_IME_IMPLEMENTED_UI, "candidates, composition");
    SDL_SetMainReady();
    _glfwSdlCheckError(SDL_Init(SDL_SUBSYSTEMS));

    _glfwInitMonitorsSDL3();

    return GLFW_TRUE;
}

void _glfwTerminateSDL3(void)
{
    SDL_QuitSubSystem(SDL_SUBSYSTEMS);
    SDL_Quit();
}

