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
    SDL_Gamepad* gamepad = SDL_OpenGamepad(*js->sdl3.id);
    if (!_glfwSdlCheckError(gamepad)) return GLFW_FALSE;

}

const char* _glfwGetMappingNameSDL3(void)
{
    return "SDL3";
}

void _glfwUpdateGamepadGUIDSDL3(char* guid)
{
}

