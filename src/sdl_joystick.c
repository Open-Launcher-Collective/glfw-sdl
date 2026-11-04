//========================================================================
// GLFW 3.6 SDL - www.glfw.org
//------------------------------------------------------------------------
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

GLFWbool _glfwInitJoysticksSDL3(void)
{
    return SDL_Init(SDL_INIT_GAMEPAD);
}

void _glfwTerminateJoysticksSDL3(void)
{
    SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
}

GLFWbool _glfwPollJoystickSDL3(_GLFWjoystick* js, int mode)
{
    SDL_Joystick* joystick = SDL_OpenJoystick(*js->sdl3.id);
    if (!_glfwSdlCheckError(joystick)) return GLFW_FALSE;
    if (mode == _GLFW_POLL_PRESENCE) {
        return GLFW_TRUE;
    }
    if (mode & _GLFW_POLL_AXES) {
        for (int i = 0; i < js->axisCount; i++) {
            Sint16 value = SDL_GetJoystickAxis(joystick, i);
            // Normalize Sint16 (-32768 to 32767) to GLFW float (-1.0f to 1.0f)
            js->axes[i] = (value < 0) ? (value / 32768.0f) : (value / 32767.0f);
        }
    }
    if (mode & _GLFW_POLL_BUTTONS) {
        for (int i = 0; i < js->buttonCount; i++) {
            js->buttons[i] = SDL_GetJoystickButton(joystick, i) ? GLFW_PRESS : GLFW_RELEASE;
        }

        for (int i = 0; i < js->hatCount; i++) {
            // SDL and GLFW use the exact same bitmask values for hats
            js->hats[i] = (unsigned char)SDL_GetJoystickHat(joystick, i);
        }
    }
    return GLFW_TRUE;
}

const char* _glfwGetMappingNameSDL3(void)
{
    return "SDL3";
}

// Not sure what this is supposed to do
void _glfwUpdateGamepadGUIDSDL3(char* guid)
{
}

