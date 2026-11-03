//========================================================================
// GLFW 3.6 SDL - www.glfw.org
//------------------------------------------------------------------------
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

#include <stdio.h>
#include <assert.h>

static void makeContextCurrentSDL(_GLFWwindow * window) {
    if (window == NULL) {
        SDL_GL_MakeCurrent(SDL_GL_GetCurrentWindow(), NULL);
        return;
    }
    SDL_GL_MakeCurrent(window->sdl3.sdl_window, window->context.sdl3.context);
    _glfwPlatformSetTls(&_glfw.contextSlot, window);
}

static void swapBuffersSDL(_GLFWwindow * window) {
    if (window != _glfwPlatformGetTls(&_glfw.contextSlot))
    {
        _glfwInputError(GLFW_PLATFORM_ERROR,
                        "EGL: The context must be current on the calling thread when swapping buffers");
        return;
    }
    _glfwSdlCheckError(SDL_GL_SwapWindow(window->sdl3.sdl_window));
}

static void swapIntervalSDL(int interval) {
    SDL_GL_SetSwapInterval(interval);
}

static int extensionSupportedSDL(const char * extension) {
    return SDL_GL_ExtensionSupported(extension);
}

static GLFWglproc getProcAddressSDL(const char* procname) {
    return SDL_GL_GetProcAddress(procname);
}

static void destroyContextSDL(_GLFWwindow * window) {
    SDL_GL_DestroyContext(window->context.sdl3.context);
}

GLFWbool _glfwCreateGLWindowSDL(_GLFWwindow* window,
                               const _GLFWwndconfig* wndconfig,
                               const _GLFWctxconfig* ctxconfig,
                               const _GLFWfbconfig* fbconfig)
{
    // Handle ctxconfig
    int profile = 0;
    if (ctxconfig->client == GLFW_OPENGL_API) {
        if (ctxconfig->profile == GLFW_OPENGL_CORE_PROFILE)
            profile = SDL_GL_CONTEXT_PROFILE_CORE;
        else if (ctxconfig->profile == GLFW_OPENGL_COMPAT_PROFILE)
            profile = SDL_GL_CONTEXT_PROFILE_COMPATIBILITY;
    }
    else if (ctxconfig->client == GLFW_OPENGL_ES_API) {
        profile = SDL_GL_CONTEXT_PROFILE_ES;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, profile);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, ctxconfig->major);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, ctxconfig->minor);

    int flags = 0;
    if (ctxconfig->forward) flags |= SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG;

    if (ctxconfig->debug) flags |= SDL_GL_CONTEXT_DEBUG_FLAG;

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, flags);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_NO_ERROR, ctxconfig->noerror);

    if (ctxconfig->release == GLFW_RELEASE_BEHAVIOR_NONE) {
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_RELEASE_BEHAVIOR,SDL_GL_CONTEXT_RELEASE_BEHAVIOR_NONE);
    } else if (ctxconfig->release == GLFW_RELEASE_BEHAVIOR_FLUSH) {
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_RELEASE_BEHAVIOR,SDL_GL_CONTEXT_RELEASE_BEHAVIOR_FLUSH);
    }

    // Handle fbconfig
    SDL_GL_SetAttribute(SDL_GL_RED_SIZE, fbconfig->redBits);
    SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, fbconfig->greenBits);
    SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, fbconfig->blueBits);
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, fbconfig->alphaBits);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, fbconfig->depthBits);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, fbconfig->stencilBits);
    SDL_GL_SetAttribute(SDL_GL_ACCUM_RED_SIZE, fbconfig->accumRedBits);
    SDL_GL_SetAttribute(SDL_GL_ACCUM_GREEN_SIZE, fbconfig->accumGreenBits);
    SDL_GL_SetAttribute(SDL_GL_ACCUM_BLUE_SIZE, fbconfig->accumBlueBits);
    SDL_GL_SetAttribute(SDL_GL_ACCUM_ALPHA_SIZE, fbconfig->accumAlphaBits);
    SDL_GL_SetAttribute(SDL_GL_STEREO, fbconfig->stereo);
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, fbconfig->samples > 0 ? 1 : 0);
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, fbconfig->samples);
    SDL_GL_SetAttribute(SDL_GL_FRAMEBUFFER_SRGB_CAPABLE, fbconfig->sRGB);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, fbconfig->doublebuffer);

    if (fbconfig->auxBuffers) {
        _glfwInputError(GLFW_FEATURE_UNAVAILABLE,
            "SDL: GLFW_AUX_BUFFERS are unsupported.");
    }

    // Deferred OpenGL window creation
    window->sdl3.sdl_window = SDL_CreateWindow(window->title, wndconfig->width, wndconfig->height, window->sdl3.sdl_window_flags);
    if (!_glfwSdlCheckError(window->sdl3.sdl_window)) return GLFW_FALSE;

    // Create context
    window->context.sdl3.context = SDL_GL_CreateContext(window->sdl3.sdl_window);
    if (!_glfwSdlCheckError(window->context.sdl3.context))
        return GLFW_FALSE;

    // Needed by _glfwRefreshContextAttribs
    window->context.makeCurrent = makeContextCurrentSDL;
    window->context.swapBuffers = swapBuffersSDL;
    window->context.swapInterval = swapIntervalSDL;
    window->context.extensionSupported = extensionSupportedSDL;
    window->context.getProcAddress = getProcAddressSDL;
    window->context.destroy = destroyContextSDL;

    // Try to provide EGL if we loaded EGL.
    // If this returns null lets assume we aren't on EGL, so no error checking
    window->context.egl.surface = SDL_EGL_GetWindowSurface(window->sdl3.sdl_window);
    window->context.egl.config = SDL_EGL_GetCurrentConfig();
    // We need the context. We can't grab it at creation.
    const PFN_eglGetCurrentContext p_eglGetCurrentContext =
        (PFN_eglGetCurrentContext) SDL_EGL_GetProcAddress("eglGetCurrentContext");
    window->context.egl.handle = p_eglGetCurrentContext();
    // window->context.egl.client = egl dylib handle. We don't need this, it's used only by egl_context.c

    return GLFW_TRUE;
}
