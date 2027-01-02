// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 NostalgiaRealm
// Additional attribution term under GPL section 7(b): see NOTICE.md
// The few functions of SDL that platform/window.cpp and platform/mixer.cpp use, for a browser: the page gives the keys
// and asks for the sound. SDL itself is not in the program.
#include <SDL3/SDL.h>
#include <string.h>

#include "host.h"

static bool g_keys[SDL_SCANCODE_COUNT];
static SDL_Window* const THE_WINDOW = (SDL_Window*) 1;

void HostSetKey(int place, bool isDown)
{
    if (place > 0 && place < SDL_SCANCODE_COUNT)
        g_keys[place] = isDown;
}

// The original waits in a loop until a key is up again. A page can't wait, so the key counts as up at once; it counts
// again when it is pressed again.
void PortReleaseKeys()
{
    memset(g_keys, 0, sizeof(g_keys));
}

const bool* SDL_GetKeyboardState(int* count)
{
    if (count)
        *count = SDL_SCANCODE_COUNT;
    return g_keys;
}

// The page sends the letter that is typed as the place of that letter on an American keyboard.
SDL_Scancode SDL_GetScancodeFromKey(SDL_Keycode key, SDL_Keymod*)
{
    if (key >= SDLK_A && key <= SDLK_Z)
        return (SDL_Scancode) (SDL_SCANCODE_A + (key - SDLK_A));
    if (key == SDLK_0)
        return SDL_SCANCODE_0;
    if (key >= SDLK_1 && key <= SDLK_9)
        return (SDL_Scancode) (SDL_SCANCODE_1 + (key - SDLK_1));
    return SDL_SCANCODE_UNKNOWN;
}

bool SDL_Init(SDL_InitFlags) { return true; }
bool SDL_InitSubSystem(SDL_InitFlags) { return true; }
SDL_InitFlags SDL_WasInit(SDL_InitFlags flags)
{
    static bool wasAsked = false; // the first time the window has to be opened
    bool result = wasAsked;
    wasAsked = true;
    return result ? flags : 0;
}
void SDL_Quit() {}
bool SDL_SetAppMetadata(const char*, const char*, const char*) { return true; }
bool SDL_SetHint(const char*, const char*) { return true; }
const char* SDL_GetError() { return "see the page"; }
bool SDL_PollEvent(SDL_Event*) { return false; }
SDL_Scancode SDL_GetScancodeFromName(const char*) { return SDL_SCANCODE_UNKNOWN; }

SDL_Window* SDL_CreateWindow(const char*, int, int, SDL_WindowFlags) { return THE_WINDOW; }
void SDL_DestroyWindow(SDL_Window*) {}
SDL_WindowFlags SDL_GetWindowFlags(SDL_Window*) { return 0; }
bool SDL_SetWindowFullscreen(SDL_Window*, bool) { return false; }
bool SDL_ShowSimpleMessageBox(SDL_MessageBoxFlags, const char*, const char*, SDL_Window*) { return true; } // it is in the log

SDL_Surface* SDL_CreateSurfaceFrom(int, int, SDL_PixelFormat, void*, int) { return NULL; }
bool SDL_SaveBMP(SDL_Surface*, const char*) { return false; }
void SDL_DestroySurface(SDL_Surface*) {}

// The page calls PortMixSound itself (host.cpp).
SDL_AudioStream* SDL_OpenAudioDeviceStream(SDL_AudioDeviceID, const SDL_AudioSpec*, SDL_AudioStreamCallback, void*)
{
    return (SDL_AudioStream*) 1;
}
bool SDL_ResumeAudioStreamDevice(SDL_AudioStream*) { return true; }
bool SDL_PutAudioStreamData(SDL_AudioStream*, const void*, int) { return true; }
void SDL_DestroyAudioStream(SDL_AudioStream*) {}
