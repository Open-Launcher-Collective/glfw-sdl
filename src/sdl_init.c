//========================================================================
// GLFW 3.6 - www.glfw.org
//------------------------------------------------------------------------
// Copyright (c) 2016 Google Inc.
// Copyright (c) 2016-2017 Camilla Löwy <elmindreda@glfw.org>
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

#include <SDL3/SDL_scancode.h>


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
        .getEGLPlatform = _glfwGetEGLPlatformSDL3,
        .getEGLNativeDisplay = _glfwGetEGLNativeDisplaySDL3,
        .getEGLNativeWindow = _glfwGetEGLNativeWindowSDL3,
        .getRequiredInstanceExtensions = _glfwGetRequiredInstanceExtensionsSDL3,
        .getPhysicalDevicePresentationSupport = _glfwGetPhysicalDevicePresentationSupportSDL3,
        .createWindowSurface = _glfwCreateWindowSurfaceSDL3
    };

    *platform = sdl3;
    return GLFW_TRUE;
}

int _glfwInitSDL3(void) {
    return GLFW_TRUE;
}

void _glfwTerminateSDL3(void)
{

}

