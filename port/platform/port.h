// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#ifndef PORT_PORT_H
#define PORT_PORT_H

#include <string>

// What the parts of the port have to tell each other.

// Stops the game after this many pictures, for tests. With 0 it goes on.
void PortSetFrameLimit(int count);

// Saves the last of those pictures in this file, a BMP.
void PortSetScreenshot(const std::string& path);

// Draws without a window and plays without being heard, for tests.
void PortHideWindow();

// Holds a key the whole race, by its name in SDL ("Up"), for tests. False when there is no such key.
bool PortHoldKey(const std::string& name);

// DirectDraw calls this when the game shows a picture. Gives the file to save this one in, or NULL.
const char* PortCountFrame();

// Pixels are red, green, blue and alpha, a byte each.
void PortSavePicture(const char* path, int width, int height, const unsigned char* pixels);

// Plays on without being heard, as DirectSound does when another window is in front.
void PortMuteSound(bool isMuted);

// Closes the window and the sound.
void PortCloseWindow();

// The keys for DirectInput: 256 bytes, by DIK code, 0x80 for a key that is down.
void PortGetKeys(unsigned char* keys);

// Gives the random numbers this start instead of the time, so that a race goes the same again.
void PortFixSeed(unsigned int seed);

// The time since the start, in millionths of a second.
long long PortGetMicroseconds();

// The time for the game. The page sets it for every picture (-1: the real time), so that all of one picture happens at
// one time and a pause takes none.
void PortSetGameTime(long long microseconds);
long long PortGetGameTime();

// The part of the world that is on the screen, in pixels of the game. Its own picture is 0, 0, 640, 480; a wider or
// higher screen shows more around it. The instruments go as far to the edges as the hud edges say.
struct PortView
{
    float m_left, m_top, m_width, m_height;
    float m_hudLeft, m_hudTop, m_hudRight, m_hudBottom;
};
extern PortView g_portView;

// Where the next instrument goes: -1 left or top, 0 in the middle, 1 right or bottom, and all between them. isWhole: it
// covers the whole screen.
struct PortHudPlace
{
    float m_x, m_y;
    bool m_isHud, m_isWhole;
};
extern PortHudPlace g_portHudPlace;

#endif
