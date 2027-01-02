// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 NostalgiaRealm
// Additional attribution term under GPL section 7(b): see NOTICE.md
// What the page calls. It is WinMain of src/spel/game/main.cpp in pieces, because a page can't wait in a loop: vr_start
// is what comes before the loop, vr_frame goes round once, and vr_end is what comes after it.
#include <emscripten.h>
#include <stdio.h>
#include <sys/stat.h>
#include <windows.h>

#include "../platform/files.h"
#include "../platform/mixer.h"
#include "../platform/port.h"
#include "host.h"
#include "picture.h"
#include "game/ai_radio.h"
#include "game/gm_config.h"

void init_main(HINSTANCE instance, int show);
void exit_main();
void StartRace();
void handle_game();
void UpdateBonusEffects();
void CountFrame();
int HandleGameMessages();
int IsKeyDown(int key);
void PortEndPause();
void PortReleaseKeys();
void SetGameState(int state);
extern int g_isRunning;
extern int g_pauseMode;

static bool g_isStarted;
static bool g_isPauseShown;
static float g_sound[2048 * 2];

// What HandlePause waits for, once for every picture.
static void WaitInPause()
{
    bool isOver = false;
    if (!g_isPauseShown)
    {
        g_isPauseShown = true;
        PortReleaseKeys();
        return;
    }
    if (g_pauseMode == 2)
    {
        if (IsKeyDown('J') || IsKeyDown('Y'))
        {
            SetGameState(4);
            isOver = true;
        }
        else if (IsKeyDown(VK_ESCAPE) || IsKeyDown('N'))
            isOver = true;
    }
    else
        for (int key = 0; key < 256 && !isOver; key++)
            isOver = IsKeyDown(key);
    if (!isOver)
        return;
    PortReleaseKeys();
    PortEndPause();
    g_isPauseShown = false;
    g_pauseMode = 0;
}

extern "C" {

EMSCRIPTEN_KEEPALIVE void vr_picture(float scaleX, float scaleY, int width, int height, int samples)
{
    PortSetPicture({scaleX, scaleY, width, height, samples});
}
EMSCRIPTEN_KEEPALIVE int vr_most_samples() { return PortGetMostSamples(); }
EMSCRIPTEN_KEEPALIVE int vr_largest_picture() { return PortGetLargestPicture(); }

EMSCRIPTEN_KEEPALIVE void vr_key(int place, int isDown) { HostSetKey(place, isDown); }

// 0 when it didn't start; the reason is in the log.
EMSCRIPTEN_KEEPALIVE int vr_start(const char* game, const char* save, int seed)
{
    mkdir(save, 0777);
    PortSetGameFolder(game);
    PortSetCdFolder(game);
    PortSetSaveFolder(save);
    if (seed)
        PortFixSeed(seed);
    try
    {
        g_configFiles.RegisterSettings(1);
        init_main(NULL, 1);
        StartRace();
    }
    catch (...)
    {
        fprintf(stderr, "ERROR: the race didn't start\n");
        return 0;
    }
    g_isStarted = true;
    return 1;
}

// 0 when the race is over.
EMSCRIPTEN_KEEPALIVE int vr_frame()
{
    if (!g_isStarted)
        return 0;
    if (g_pauseMode)
        WaitInPause();
    else
    {
        handle_game();
        UpdateBonusEffects();
        CountFrame();
        if (HandleGameMessages())
            g_isRunning = 0;
        else
            g_copRadio.Update();
    }
    if (g_isRunning)
        return 1;
    exit_main();
    g_isStarted = false;
    return 0;
}

// Left and right in turns, at most 2048 of each.
EMSCRIPTEN_KEEPALIVE float* vr_sound(int count)
{
    PortMixSound(g_sound, count);
    return g_sound;
}
EMSCRIPTEN_KEEPALIVE void vr_mute(int isMuted) { PortMuteSound(isMuted); }

EMSCRIPTEN_KEEPALIVE int* vr_counts()
{
    static PictureCounts counts;
    counts = PortTakeCounts();
    return &counts.m_shown;
}
}

int main()
{
    return 0;
}
