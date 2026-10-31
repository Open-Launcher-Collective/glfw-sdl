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

#include "internal.h"

#include <stdlib.h>

static GLFWvidmode sdl_to_glfw_vidmode(const SDL_DisplayMode* sdl_mode)
{
    GLFWvidmode mode;
    mode.width = sdl_mode->w;
    mode.height = sdl_mode->h;
    mode.refreshRate = (int)(sdl_mode->refresh_rate + 0.5f); // Round
    const SDL_PixelFormatDetails* pixel_format_details = SDL_GetPixelFormatDetails(sdl_mode->format);
    if (pixel_format_details == NULL) {
        _glfwInputError(GLFW_PLATFORM_ERROR, "SDL: Failed to grab monitor pixel format details. Guessing RGB888.");
        mode.redBits = 8;
        mode.greenBits = 8;
        mode.blueBits = 8;
    } else {
        mode.redBits = pixel_format_details->Rbits;
        mode.greenBits = pixel_format_details->Gbits;
        mode.blueBits = pixel_format_details->Bbits;
    }
    return mode;
}

// Might be candidate for internal API
static _GLFWmonitor* sdl_to_glfw_display(const SDL_DisplayID sdl_display) {
    int mode_count = 0;

    const char *sdl_display_name = SDL_GetDisplayName(sdl_display);
    if (!_glfwSdlCheckError(sdl_display_name)) return NULL;

    const SDL_DisplayMode *sdl_current_mode = SDL_GetCurrentDisplayMode(sdl_display);
    if (!_glfwSdlCheckError(sdl_current_mode)) return NULL;
    const GLFWvidmode current_mode = sdl_to_glfw_vidmode(sdl_current_mode);

    // We cannot distinguish between failure and 0 modes without using errors.
    // This is fine, we can roll with 0 modes. Windows does.
    SDL_DisplayMode** sdl_modes = SDL_GetFullscreenDisplayModes(sdl_display, &mode_count);

    const int dpi = 96; // Assume 96 DPI to guesstimate size. It does not have to be accurate.
    _GLFWmonitor* monitor = _glfwAllocMonitor(sdl_display_name,
                                              (int) (current_mode.width * 25.4f / dpi),
                                              (int) (current_mode.height * 25.4f / dpi));

    monitor->modeCount = mode_count;
    monitor->modes = _glfw_realloc(monitor->modes, mode_count * sizeof(GLFWvidmode));
    monitor->sdl3.sdl_display_modes = sdl_modes; // Keep this in sync with order and count with GLFW modes for translation
    for (int i2 = 0; i2 < mode_count; i2++) {
        monitor->modes[i2] = sdl_to_glfw_vidmode(sdl_modes[i2]);
    }
    monitor->currentMode = current_mode;

    // GLFW sorts the modes for us in the common API impl, we don't need to sort it.

    SDL_free(sdl_modes);
    return monitor;
}

//////////////////////////////////////////////////////////////////////////
//////                       GLFW internal API                      //////
//////////////////////////////////////////////////////////////////////////

// We need to do this state conversion because of how monitor.c uses GLFW state for public API.
bool _glfwInitMonitorsSDL3(void)
{
    int display_count = 0;
    // This can fail, we don't care. Other platforms don't care if there's no designated "primary".
    const SDL_DisplayID sdl_primary_display = SDL_GetPrimaryDisplay();
    SDL_DisplayID* sdl_displays = SDL_GetDisplays(&display_count);

    if (!_glfwSdlCheckError(sdl_displays)) return GLFW_FALSE;
    for (int i1 = 0; i1 < display_count; i1++) {
        _GLFWmonitor *monitor = sdl_to_glfw_display(sdl_displays[i1]);
        if (!monitor) {
            continue;
        }
        monitor->sdl3.sdl_display_id = sdl_displays[i1];
        _glfwInputMonitor(monitor, GLFW_CONNECTED, (sdl_primary_display == sdl_displays[i1]) ? _GLFW_INSERT_FIRST : _GLFW_INSERT_LAST);
    }
    SDL_free(sdl_displays);
    return GLFW_TRUE;
}

//////////////////////////////////////////////////////////////////////////
//////                       GLFW platform API                      //////
//////////////////////////////////////////////////////////////////////////

void _glfwFreeMonitorSDL3(_GLFWmonitor* monitor)
{
}

void _glfwGetMonitorPosSDL3(_GLFWmonitor* monitor, int* xpos, int* ypos)
{
    SDL_Rect bounds;
    if (!_glfwSdlCheckError(SDL_GetDisplayBounds(monitor->sdl3.sdl_display_id, &bounds))) return;

    if (xpos)
        *xpos = bounds.x;
    if (ypos)
        *ypos = bounds.y;
}

void _glfwGetMonitorContentScaleSDL3(_GLFWmonitor* monitor,
                                     float* xscale, float* yscale)
{
    const float scale = SDL_GetDisplayContentScale(monitor->sdl3.sdl_display_id);
    if (!_glfwSdlCheckError(scale)) return;
    if (xscale)
        *xscale = scale;
    if (yscale)
        *yscale = scale;
}

void _glfwGetMonitorWorkareaSDL3(_GLFWmonitor* monitor,
                                 int* xpos, int* ypos,
                                 int* width, int* height)
{
    SDL_Rect bounds;
    if (!_glfwSdlCheckError(SDL_GetDisplayUsableBounds(monitor->sdl3.sdl_display_id, &bounds))) return;

    if (xpos)
        *xpos = bounds.x;
    if (ypos)
        *ypos = bounds.y;
    if (width)
        *width = bounds.w;
    if (height)
        *height = bounds.h;
}

GLFWvidmode* _glfwGetVideoModesSDL3(_GLFWmonitor* monitor, int* found)
{
    if (!monitor->modes) {
        *found = 0;
        return GLFW_FALSE;
    }
    *found = monitor->modeCount;
    return monitor->modes;
}

GLFWbool _glfwGetVideoModeSDL3(_GLFWmonitor* monitor, GLFWvidmode* mode)
{
    const SDL_DisplayMode *sdl_current_mode = SDL_GetCurrentDisplayMode(monitor->sdl3.sdl_display_id);
    if (!_glfwSdlCheckError(sdl_current_mode)) return GLFW_FALSE;
    *mode = sdl_to_glfw_vidmode(sdl_current_mode);
    return GLFW_TRUE;
}

GLFWbool _glfwGetGammaRampSDL3(_GLFWmonitor* monitor, GLFWgammaramp* ramp)
{
    _glfwInputError(GLFW_FEATURE_UNAVAILABLE,
                    "SDL: Gamma ramp access is not available");
    return GLFW_FALSE;
}

void _glfwSetGammaRampSDL3(_GLFWmonitor* monitor, const GLFWgammaramp* ramp) {
    _glfwInputError(GLFW_FEATURE_UNAVAILABLE,
                    "SDL: Gamma ramp access is not available");
}

