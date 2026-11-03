//========================================================================
// GLFW 3.6 SDL - www.glfw.org
//------------------------------------------------------------------------
// Copyright (c) 2006-2017 Camilla Löwy <elmindreda@glfw.org>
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
#define GLFW_SDL3_JOYSTICK_STATE _GLFWjoystickSDL3 sdl3js; // TODO: Remove if not needed, see platform.h sdl_platform.h and sdl_joystick.h for removal

// SDL3 backend-specific joystick data
//
typedef struct _GLFWjoystickSDL3
{

} _GLFWjoystickSDL3;

GLFWbool _glfwInitJoysticksSDL3(void);
void _glfwTerminateJoysticksSDL3(void);
GLFWbool _glfwPollJoystickSDL3(_GLFWjoystick* js, int mode);
const char* _glfwGetMappingNameSDL3(void);
void _glfwUpdateGamepadGUIDSDL3(char* guid);

