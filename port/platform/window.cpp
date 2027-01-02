// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
// The window, its messages and the keys, with SDL. There is one window, and the game always thinks that it is in front.
#include <SDL3/SDL.h>
#include <chrono>
#include <deque>
#include <dinput.h>
#include <stdio.h>
#include <windows.h>

#include "mixer.h"
#include "port.h"
#include "renderer.h"

static const HWND THE_WINDOW = (HWND) 1;

static WNDPROC g_handler;
static std::deque<MSG>& g_messages = *new std::deque<MSG>; // never deleted, like the folders in files.cpp
static LONG g_windowWidth;
static LONG g_windowHeight;
static int g_frameLimit;
static int g_frameCount;
static std::string g_screenshot;
static bool g_isHidden;
static SDL_Window* g_window;
static SDL_Scancode g_heldKey = SDL_SCANCODE_UNKNOWN;
static bool g_isClosing; // the player wants to stop

void PortSetFrameLimit(int count)
{
    g_frameLimit = count;
}

void PortSetScreenshot(const std::string& path)
{
    g_screenshot = path;
}

void PortHideWindow()
{
    g_isHidden = true;
}

const char* PortCountFrame()
{
    g_frameCount++;
    if (!g_frameLimit || g_frameCount < g_frameLimit)
        return NULL;
    PostQuitMessage(0);
    return g_frameCount == g_frameLimit && !g_screenshot.empty() ? g_screenshot.c_str() : NULL;
}

void PortSavePicture(const char* path, int width, int height, const unsigned char* pixels)
{
    SDL_Surface* picture = SDL_CreateSurfaceFrom(width, height, SDL_PIXELFORMAT_RGBA32, (void*) pixels, width * 4);
    if (!picture || !SDL_SaveBMP(picture, path))
        fprintf(stderr, "Can't save %s: %s\n", path, SDL_GetError());
    SDL_DestroySurface(picture);
}

long long PortGetMicroseconds()
{
    static const auto start = std::chrono::steady_clock::now();
    return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count();
}

static long long g_gameTime = -1;

void PortSetGameTime(long long microseconds)
{
    g_gameTime = microseconds;
}

long long PortGetGameTime()
{
    return g_gameTime >= 0 ? g_gameTime : PortGetMicroseconds();
}

DWORD GetTickCount()
{
    return PortGetGameTime() / 1000;
}

DWORD timeGetTime()
{
    return GetTickCount();
}

BOOL QueryPerformanceCounter(LARGE_INTEGER* count)
{
    count->QuadPart = PortGetGameTime();
    return TRUE;
}

BOOL QueryPerformanceFrequency(LARGE_INTEGER* frequency)
{
    frequency->QuadPart = 1000000;
    return TRUE;
}

ATOM RegisterClass(const WNDCLASS* windowClass)
{
    g_handler = windowClass->lpfnWndProc;
    return 1;
}

// The game goes on without a picture when there is no graphics card that SDL can use: the tests of the log need none.
static void OpenWindow()
{
    if (g_isHidden)
    {
        SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen");
        SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
    }
    SDL_SetAppMetadata("Vakantie Racer", NULL, NULL);
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        fprintf(stderr, "No picture: %s\n", SDL_GetError());
        return;
    }
    if (!g_isHidden)
        g_window = SDL_CreateWindow("Vakantie Racer", 960, 720, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if ((!g_window && !g_isHidden) || !PortStartRenderer(g_window))
        fprintf(stderr, "No picture: %s\n", SDL_GetError());
}

void PortCloseWindow()
{
    PortStopSound();
    PortStopRenderer();
    SDL_DestroyWindow(g_window);
    g_window = NULL;
    SDL_Quit();
}

HWND CreateWindowEx(DWORD, LPCSTR, LPCSTR, DWORD, int, int, int width, int height, HWND, HMENU, HINSTANCE, LPVOID)
{
    if (!SDL_WasInit(SDL_INIT_VIDEO))
        OpenWindow();
    g_windowWidth = width;
    g_windowHeight = height;
    return THE_WINDOW;
}

BOOL ShowWindow(HWND window, int command)
{
    if (command != SW_MINIMIZE)
    {
        g_handler(window, WM_ACTIVATEAPP, TRUE, 0);
        g_handler(window, WM_ACTIVATE, 1, 0);
        g_handler(window, WM_SETFOCUS, 0, 0);
    }
    return TRUE;
}

BOOL MoveWindow(HWND, int, int, int width, int height, BOOL)
{
    g_windowWidth = width;
    g_windowHeight = height;
    return TRUE;
}

BOOL GetClientRect(HWND, RECT* area)
{
    return SetRect(area, 0, 0, g_windowWidth, g_windowHeight);
}

BOOL SetRect(RECT* area, int left, int top, int right, int bottom)
{
    *area = {left, top, right, bottom};
    return TRUE;
}

BOOL PostMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    MSG posted = {};
    posted.hwnd = window;
    posted.message = message;
    posted.wParam = wParam;
    posted.lParam = lParam;
    posted.time = GetTickCount();
    g_messages.push_back(posted);
    return TRUE;
}

void PostQuitMessage(int code)
{
    PostMessage(NULL, WM_QUIT, code, 0);
}

// A key for SDL, for DirectInput and for the rest of Windows. The letters and numbers are by their place on the keyboard
// for DirectInput, and by what they type for Windows.
struct Key
{
    SDL_Scancode m_place;
    unsigned char m_code;     // DIK
    unsigned char m_virtual;  // VK
};

static const Key g_keys[] = {
    {SDL_SCANCODE_ESCAPE, DIK_ESCAPE, VK_ESCAPE},
    {SDL_SCANCODE_1, DIK_1, '1'},
    {SDL_SCANCODE_2, DIK_2, '2'},
    {SDL_SCANCODE_3, DIK_3, '3'},
    {SDL_SCANCODE_4, DIK_4, '4'},
    {SDL_SCANCODE_5, DIK_5, '5'},
    {SDL_SCANCODE_6, DIK_6, '6'},
    {SDL_SCANCODE_7, DIK_7, '7'},
    {SDL_SCANCODE_8, DIK_8, '8'},
    {SDL_SCANCODE_9, DIK_9, '9'},
    {SDL_SCANCODE_0, DIK_0, '0'},
    {SDL_SCANCODE_MINUS, DIK_MINUS, 0},
    {SDL_SCANCODE_EQUALS, DIK_EQUALS, 0},
    {SDL_SCANCODE_BACKSPACE, DIK_BACK, VK_BACK},
    {SDL_SCANCODE_TAB, DIK_TAB, VK_TAB},
    {SDL_SCANCODE_Q, DIK_Q, 'Q'},
    {SDL_SCANCODE_W, DIK_W, 'W'},
    {SDL_SCANCODE_E, DIK_E, 'E'},
    {SDL_SCANCODE_R, DIK_R, 'R'},
    {SDL_SCANCODE_T, DIK_T, 'T'},
    {SDL_SCANCODE_Y, DIK_Y, 'Y'},
    {SDL_SCANCODE_U, DIK_U, 'U'},
    {SDL_SCANCODE_I, DIK_I, 'I'},
    {SDL_SCANCODE_O, DIK_O, 'O'},
    {SDL_SCANCODE_P, DIK_P, 'P'},
    {SDL_SCANCODE_LEFTBRACKET, DIK_LBRACKET, 0},
    {SDL_SCANCODE_RIGHTBRACKET, DIK_RBRACKET, 0},
    {SDL_SCANCODE_RETURN, DIK_RETURN, VK_RETURN},
    {SDL_SCANCODE_LCTRL, DIK_LCONTROL, VK_CONTROL},
    {SDL_SCANCODE_A, DIK_A, 'A'},
    {SDL_SCANCODE_S, DIK_S, 'S'},
    {SDL_SCANCODE_D, DIK_D, 'D'},
    {SDL_SCANCODE_F, DIK_F, 'F'},
    {SDL_SCANCODE_G, DIK_G, 'G'},
    {SDL_SCANCODE_H, DIK_H, 'H'},
    {SDL_SCANCODE_J, DIK_J, 'J'},
    {SDL_SCANCODE_K, DIK_K, 'K'},
    {SDL_SCANCODE_L, DIK_L, 'L'},
    {SDL_SCANCODE_SEMICOLON, DIK_SEMICOLON, 0},
    {SDL_SCANCODE_APOSTROPHE, DIK_APOSTROPHE, 0},
    {SDL_SCANCODE_GRAVE, DIK_GRAVE, 0},
    {SDL_SCANCODE_LSHIFT, DIK_LSHIFT, VK_SHIFT},
    {SDL_SCANCODE_BACKSLASH, DIK_BACKSLASH, 0},
    {SDL_SCANCODE_Z, DIK_Z, 'Z'},
    {SDL_SCANCODE_X, DIK_X, 'X'},
    {SDL_SCANCODE_C, DIK_C, 'C'},
    {SDL_SCANCODE_V, DIK_V, 'V'},
    {SDL_SCANCODE_B, DIK_B, 'B'},
    {SDL_SCANCODE_N, DIK_N, 'N'},
    {SDL_SCANCODE_M, DIK_M, 'M'},
    {SDL_SCANCODE_COMMA, DIK_COMMA, 0},
    {SDL_SCANCODE_PERIOD, DIK_PERIOD, 0},
    {SDL_SCANCODE_SLASH, DIK_SLASH, 0},
    {SDL_SCANCODE_RSHIFT, DIK_RSHIFT, VK_SHIFT},
    {SDL_SCANCODE_KP_MULTIPLY, DIK_MULTIPLY, VK_MULTIPLY},
    {SDL_SCANCODE_LALT, DIK_LMENU, VK_MENU},
    {SDL_SCANCODE_SPACE, DIK_SPACE, VK_SPACE},
    {SDL_SCANCODE_CAPSLOCK, DIK_CAPITAL, VK_CAPITAL},
    {SDL_SCANCODE_F1, DIK_F1, VK_F1},
    {SDL_SCANCODE_F2, DIK_F2, VK_F2},
    {SDL_SCANCODE_F3, DIK_F3, VK_F3},
    {SDL_SCANCODE_F4, DIK_F4, VK_F4},
    {SDL_SCANCODE_F5, DIK_F5, VK_F5},
    {SDL_SCANCODE_F6, DIK_F6, VK_F6},
    {SDL_SCANCODE_F7, DIK_F7, VK_F7},
    {SDL_SCANCODE_F8, DIK_F8, VK_F8},
    {SDL_SCANCODE_F9, DIK_F9, VK_F9},
    {SDL_SCANCODE_F10, DIK_F10, VK_F10},
    {SDL_SCANCODE_NUMLOCKCLEAR, DIK_NUMLOCK, VK_NUMLOCK},
    {SDL_SCANCODE_SCROLLLOCK, DIK_SCROLL, VK_SCROLL},
    {SDL_SCANCODE_KP_7, DIK_NUMPAD7, VK_NUMPAD7},
    {SDL_SCANCODE_KP_8, DIK_NUMPAD8, VK_NUMPAD8},
    {SDL_SCANCODE_KP_9, DIK_NUMPAD9, VK_NUMPAD9},
    {SDL_SCANCODE_KP_MINUS, DIK_SUBTRACT, VK_SUBTRACT},
    {SDL_SCANCODE_KP_4, DIK_NUMPAD4, VK_NUMPAD4},
    {SDL_SCANCODE_KP_5, DIK_NUMPAD5, VK_NUMPAD5},
    {SDL_SCANCODE_KP_6, DIK_NUMPAD6, VK_NUMPAD6},
    {SDL_SCANCODE_KP_PLUS, DIK_ADD, VK_ADD},
    {SDL_SCANCODE_KP_1, DIK_NUMPAD1, VK_NUMPAD1},
    {SDL_SCANCODE_KP_2, DIK_NUMPAD2, VK_NUMPAD2},
    {SDL_SCANCODE_KP_3, DIK_NUMPAD3, VK_NUMPAD3},
    {SDL_SCANCODE_KP_0, DIK_NUMPAD0, VK_NUMPAD0},
    {SDL_SCANCODE_KP_PERIOD, DIK_DECIMAL, VK_DECIMAL},
    {SDL_SCANCODE_F11, DIK_F11, VK_F11},
    {SDL_SCANCODE_F12, DIK_F12, VK_F12},
    {SDL_SCANCODE_F13, DIK_F13, VK_F13},
    {SDL_SCANCODE_F14, DIK_F14, VK_F14},
    {SDL_SCANCODE_F15, DIK_F15, VK_F15},
    {SDL_SCANCODE_KP_ENTER, DIK_NUMPADENTER, VK_RETURN},
    {SDL_SCANCODE_RCTRL, DIK_RCONTROL, VK_CONTROL},
    {SDL_SCANCODE_KP_DIVIDE, DIK_DIVIDE, VK_DIVIDE},
    {SDL_SCANCODE_PRINTSCREEN, DIK_SYSRQ, VK_SNAPSHOT},
    {SDL_SCANCODE_RALT, DIK_RMENU, VK_MENU},
    {SDL_SCANCODE_PAUSE, 0, VK_PAUSE},
    {SDL_SCANCODE_HOME, DIK_HOME, VK_HOME},
    {SDL_SCANCODE_UP, DIK_UP, VK_UP},
    {SDL_SCANCODE_PAGEUP, DIK_PRIOR, VK_PRIOR},
    {SDL_SCANCODE_LEFT, DIK_LEFT, VK_LEFT},
    {SDL_SCANCODE_RIGHT, DIK_RIGHT, VK_RIGHT},
    {SDL_SCANCODE_END, DIK_END, VK_END},
    {SDL_SCANCODE_DOWN, DIK_DOWN, VK_DOWN},
    {SDL_SCANCODE_PAGEDOWN, DIK_NEXT, VK_NEXT},
    {SDL_SCANCODE_INSERT, DIK_INSERT, VK_INSERT},
    {SDL_SCANCODE_DELETE, DIK_DELETE, VK_DELETE},
    {SDL_SCANCODE_LGUI, DIK_LWIN, VK_LWIN},
    {SDL_SCANCODE_RGUI, DIK_RWIN, VK_RWIN},
    {SDL_SCANCODE_APPLICATION, DIK_APPS, VK_APPS},
};

static bool IsPlaceDown(SDL_Scancode place)
{
    return place != SDL_SCANCODE_UNKNOWN && (place == g_heldKey || SDL_GetKeyboardState(NULL)[place]);
}

bool PortHoldKey(const std::string& name)
{
    g_heldKey = SDL_GetScancodeFromName(name.c_str());
    return g_heldKey != SDL_SCANCODE_UNKNOWN;
}

// Takes what happened to the window from SDL. Alt and Enter change between the window and the whole screen.
static void HandleEvents()
{
    if (!SDL_WasInit(SDL_INIT_VIDEO))
        return;
    SDL_Event event;
    while (SDL_PollEvent(&event))
    {
        if (event.type == SDL_EVENT_QUIT && !g_isClosing)
        {
            g_isClosing = true;
            PostMessage(THE_WINDOW, WM_CLOSE, 0, 0);
        }
        else if (event.type == SDL_EVENT_WINDOW_FOCUS_LOST || event.type == SDL_EVENT_WINDOW_FOCUS_GAINED)
            PortMuteSound(event.type == SDL_EVENT_WINDOW_FOCUS_LOST);
        else if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat)
        {
            if (event.key.scancode == SDL_SCANCODE_RETURN && event.key.mod & SDL_KMOD_ALT)
                SDL_SetWindowFullscreen(g_window, !(SDL_GetWindowFlags(g_window) & SDL_WINDOW_FULLSCREEN));
        }
    }
}

void PortGetKeys(unsigned char* keys)
{
    HandleEvents();
    for (const Key& key : g_keys)
        if (key.m_code && IsPlaceDown(key.m_place))
            keys[key.m_code] = 0x80;
}

// The game asks for some keys again and again until one is down or up, without looking at its messages.
short GetAsyncKeyState(int key)
{
    static long long last = 0;
    long long now = PortGetMicroseconds();
    if (now - last > 5000)
    {
        HandleEvents();
        last = now;
    }
    if (g_isClosing)
    {
        // So that it also stops waiting when the player closes the window: every key goes down and up.
        static bool isDown = false;
        if (key == VK_SHIFT)
            return 0;
        isDown = !isDown;
        return isDown ? -0x8000 : 0;
    }
    bool isLetter = (key >= 'A' && key <= 'Z') || (key >= '0' && key <= '9');
    if (isLetter)
    {
        SDL_Keycode typed = key >= 'A' ? SDLK_A + (key - 'A') : SDLK_0 + (key - '0');
        return IsPlaceDown(SDL_GetScancodeFromKey(typed, NULL)) ? -0x8000 : 0;
    }
    for (const Key& known : g_keys)
        if (known.m_virtual == key && key && IsPlaceDown(known.m_place))
            return -0x8000;
    return 0;
}

BOOL PeekMessage(MSG* message, HWND, UINT, UINT, UINT)
{
    HandleEvents();
    if (g_messages.empty())
        return FALSE;
    *message = g_messages.front();
    g_messages.pop_front();
    return TRUE;
}

LRESULT DispatchMessage(const MSG* message)
{
    return message->hwnd && g_handler ? g_handler(message->hwnd, message->message, message->wParam, message->lParam) : 0;
}

LRESULT DefWindowProc(HWND window, UINT message, WPARAM, LPARAM)
{
    if (message == WM_CLOSE)
        g_handler(window, WM_DESTROY, 0, 0);
    return 0;
}

BOOL TranslateMessage(const MSG*)
{
    return FALSE;
}

BOOL WaitMessage()
{
    return TRUE;
}

BOOL UpdateWindow(HWND)
{
    return TRUE;
}

BOOL GetUpdateRect(HWND, RECT*, BOOL)
{
    return FALSE;
}

HDC BeginPaint(HWND, PAINTSTRUCT* paint)
{
    *paint = {};
    return NULL;
}

BOOL EndPaint(HWND, const PAINTSTRUCT*)
{
    return TRUE;
}

BOOL ClientToScreen(HWND, POINT*)
{
    return TRUE;
}

BOOL ScreenToClient(HWND, POINT*)
{
    return TRUE;
}

BOOL GetCursorPos(POINT* point)
{
    *point = {0, 0};
    return TRUE;
}

HCURSOR SetCursor(HCURSOR)
{
    return NULL;
}

HCURSOR LoadCursor(HINSTANCE, LPCSTR)
{
    return NULL;
}

HICON LoadIcon(HINSTANCE, LPCSTR)
{
    return NULL;
}

BOOL KillTimer(HWND, UINT)
{
    return TRUE;
}

BOOL MessageBeep(UINT)
{
    return TRUE;
}

int MessageBox(HWND, LPCSTR text, LPCSTR title, UINT)
{
    fprintf(stderr, "%s: %s\n", title, text);
    if (g_window)
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, title, text, g_window);
    return 1;
}

int MessageBoxEx(HWND window, LPCSTR text, LPCSTR title, UINT type, WORD)
{
    return MessageBox(window, text, title, type);
}

// Text that Windows draws. Surface::GetDC gives nothing to draw on, so the game doesn't get here.
BOOL DeleteObject(HGDIOBJ)
{
    return TRUE;
}

HGDIOBJ SelectObject(HDC, HGDIOBJ)
{
    return NULL;
}

COLORREF SetBkColor(HDC, COLORREF)
{
    return 0;
}

int SetBkMode(HDC, int)
{
    return OPAQUE;
}

COLORREF SetTextColor(HDC, COLORREF)
{
    return 0;
}

BOOL ExtTextOut(HDC, int, int, UINT, const RECT*, LPCSTR, UINT, const int*)
{
    return FALSE;
}

BOOL GetTextExtentPoint32(HDC, LPCSTR, int, SIZE* size)
{
    *size = {0, 0};
    return FALSE;
}

BOOL TextOut(HDC, int, int, LPCSTR, int)
{
    return FALSE;
}
