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

#include "internal.h"

#include <SDL3/SDL_video.h>
#include <assert.h>

static GLFWbool sdl_to_glfw_vidmode(const SDL_DisplayMode* sdl_mode, GLFWvidmode* mode)
{
    if (!sdl_mode || !mode) return GLFW_FALSE;
    mode->width = sdl_mode->w;
    mode->height = sdl_mode->h;
    mode->refreshRate = (int)(sdl_mode->refresh_rate + 0.5f); // Round
    const SDL_PixelFormatDetails* pixel_format_details = SDL_GetPixelFormatDetails(sdl_mode->format);
    if (pixel_format_details == NULL) {
        _glfwInputError(GLFW_PLATFORM_ERROR, "SDL: Failed to grab monitor pixel format details. Guessing RGB888.");
        mode->redBits = 8;
        mode->greenBits = 8;
        mode->blueBits = 8;
    } else {
        mode->redBits = pixel_format_details->Rbits;
        mode->greenBits = pixel_format_details->Gbits;
        mode->blueBits = pixel_format_details->Bbits;
    }
    return GLFW_TRUE;
}

static void refresh_modes(_GLFWmonitor *monitor) {
    int mode_count = 0;

    // If error, skip setting modes, keep the old stuff.
    SDL_DisplayMode** sdl_modes = SDL_GetFullscreenDisplayModes(monitor->sdl3.sdl_display_id, &mode_count);
    if (_glfwSdlCheckError(sdl_modes)) {
        // We are allowed to have 0 modes yet have a current mode according to windows backend behaviour.
        monitor->modes = _glfw_realloc(monitor->modes, mode_count * sizeof(GLFWvidmode));
        monitor->modeCount = mode_count;
        // GLFW sorts the modes for us in the common API impl, we don't need to sort it.
        for (int i2 = 0; i2 < mode_count; i2++) {
            monitor->modes[i2] = (GLFWvidmode){0}; // We may have stale data, zero it out
            sdl_to_glfw_vidmode(sdl_modes[i2], &monitor->modes[i2]);
        }
        if (monitor->sdl3.sdl_display_modes) SDL_free(monitor->sdl3.sdl_display_modes);
        monitor->sdl3.sdl_display_modes = sdl_modes;
    } else if (!monitor->modes) {
        // No modes is indistinguishable from an error return. So programs may crash if we send 0 modes.
        // This workaround exists primarily for XR environments which return 0 modes.
        GLFWvidmode* res = _glfw_calloc(1, sizeof(GLFWvidmode));
        res->width = 1;
        res->height = 1;
        res->redBits = 8;
        res->greenBits = 8;
        res->blueBits = 8;
        res->refreshRate = 60;

        monitor->modeCount = 1;
        monitor->modes = res;
        monitor->sdl3.null_mode = true;
    }
}

static void refresh_current_mode(_GLFWmonitor *monitor) {
    if (!monitor) return;
    // Makes sure the logic for deciding when to go "fullscreen" is still honored
    if (monitor->sdl3.null_mode) {
        monitor->currentMode = monitor->modes[0];
    }
    const SDL_DisplayMode* current_sdl_mode = SDL_GetCurrentDisplayMode(monitor->sdl3.sdl_display_id);
    sdl_to_glfw_vidmode(current_sdl_mode, &monitor->currentMode);
}

static bool check_if_duplicate_display(SDL_DisplayID sdl_display_id) {
    for (int i = 0; i < _glfw.monitorCount; i++) {
        if (_glfw.monitors[i]->sdl3.sdl_display_id == sdl_display_id) {
            return true;
        }
    }
    return false;
}

static bool check_if_display_present(_GLFWmonitor* monitor, SDL_DisplayID* sdl_displays, int sdl_display_count) {
    for (int i = 0; i < sdl_display_count; i++) {
        if (monitor->sdl3.sdl_display_id == sdl_displays[i]) 
            return true;
    }
    return false;
}

// Returns converted sdl to glfw display/monitor and puts any unstored SDL monitors into GLFW state.
//
static _GLFWmonitor* sdl_to_glfw_display(const SDL_DisplayID sdl_display) {
    const char *sdl_display_name = SDL_GetDisplayName(sdl_display);
    if (!_glfwSdlCheckError(sdl_display_name)) sdl_display_name = "(missing)";

    _GLFWmonitor* monitor = _glfwAllocMonitor(sdl_display_name,0, 0);
    monitor->sdl3.sdl_display_id = sdl_display;
    refresh_current_mode(monitor);

    const float dpi = 96.0f; // Assume 96 DPI to guesstimate size. It does not have to be accurate (also what wayland does)
    float scale = SDL_GetDisplayContentScale(sdl_display); // Use scale to get better guess
    if (!(scale > 0.0f)) {
        _glfwSdlCheckError(false);   // report the SDL error
        scale = 1.0f;
    }
    monitor->widthMM  = (int)((monitor->currentMode.width  / scale) * 25.4f / dpi);
    monitor->heightMM = (int)((monitor->currentMode.height / scale) * 25.4f / dpi);

    return monitor;
}

//////////////////////////////////////////////////////////////////////////
//////                       GLFW internal API                      //////
//////////////////////////////////////////////////////////////////////////

_GLFWmonitor * _glfwGetMonitorFromSDL(SDL_DisplayID sdl_display) {
    // Check state
    for (int i = 0; i < _glfw.monitorCount; i++) {
        if (_glfw.monitors[i]->sdl3.sdl_display_id == sdl_display) {
            return _glfw.monitors[i];
        }
    }
    // If not stored, we are stale
    if (!_glfwRefreshMonitorsSDL3())
        return NULL;
    for (int i = 0; i < _glfw.monitorCount; i++)
    {
        if (_glfw.monitors[i]->sdl3.sdl_display_id == sdl_display)
            return _glfw.monitors[i];
    }
    return NULL;
}

GLFWbool _glfwRefreshMonitorsSDL3(void) {
    int display_count = 0;
    SDL_DisplayID* sdl_displays = SDL_GetDisplays(&display_count);
    if (!_glfwSdlCheckError(sdl_displays)) return GLFW_FALSE;
    // Check for new monitors
    for (int i1 = 0; i1 < display_count; i1++) {
        if (check_if_duplicate_display(sdl_displays[i1])) continue;
        _GLFWmonitor* monitor = sdl_to_glfw_display(sdl_displays[i1]);
        // This can fail, we don't care. Other platforms don't care if there's no designated "primary
        // Only requirement here is to keep the designated (if any) primary monitor in index 0."
        const SDL_DisplayID sdl_primary_display = SDL_GetPrimaryDisplay();
        _glfwInputMonitor(monitor,
                          GLFW_CONNECTED,
                          (sdl_primary_display == monitor->sdl3.sdl_display_id) ? _GLFW_INSERT_FIRST : _GLFW_INSERT_LAST);
    }
    // Refresh current monitor state
    // In reverse because removing monitors modifies the count
    for (int i1 = _glfw.monitorCount - 1; i1 >= 0; i1--) {
        // Check for any possible stale monitors
        if (check_if_display_present(_glfw.monitors[i1], sdl_displays, display_count)) {
            refresh_modes(_glfw.monitors[i1]);
            refresh_current_mode(_glfw.monitors[i1]);
            continue;
        }
        _glfwInputMonitor(_glfw.monitors[i1],
                        GLFW_DISCONNECTED,
                        0);
    }
    assert(_glfw.monitorCount == display_count);
    SDL_free(sdl_displays);
    return GLFW_TRUE;
}

// We need to do this state conversion because of how monitor.c uses GLFW state for public API.
// We can't fully offload state to SDL without a loot of breaking changes with the other backends.
// Event handling has to properly populate this and keep in sync with SDL.
GLFWbool _glfwInitMonitorsSDL3(void)
{
    return _glfwRefreshMonitorsSDL3();
}

//////////////////////////////////////////////////////////////////////////
//////                       GLFW platform API                      //////
//////////////////////////////////////////////////////////////////////////

void _glfwFreeMonitorSDL3(_GLFWmonitor* monitor)
{
    // GLFW frees the modes and ramps
    if (monitor->sdl3.sdl_display_modes) SDL_free(monitor->sdl3.sdl_display_modes);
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
    if (_glfwSdlCheckError(!(scale > 0.0f))) return;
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
    refresh_modes(monitor);
    *found = monitor->modeCount;
    return monitor->modes;
}

GLFWbool _glfwGetVideoModeSDL3(_GLFWmonitor* monitor, GLFWvidmode* mode)
{
    refresh_current_mode(monitor);
    *mode = monitor->currentMode;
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

