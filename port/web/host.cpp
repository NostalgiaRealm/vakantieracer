// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 NostalgiaRealm
// Additional attribution term under GPL section 7(b): see NOTICE.md
// What the page calls. It is WinMain of src/spel/game/main.cpp in pieces, because a page can't wait in a loop: vr_start
// is what comes before the loop, vr_frame goes round once, and vr_end is what comes after it.
#include <emscripten.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <windows.h>
#include <algorithm>

#include "../platform/files.h"
#include "../platform/mixer.h"
#include "../platform/port.h"
#include "host.h"
#include "picture.h"
#include "engine/camera.h"
#include "engine/object.h"
#include "engine/rd_main.h"
#include "engine/waypoint.h"
#include "game/ai_radio.h"
#include "game/cm_main.h"
#include "game/gm_config.h"
#include "game/overlay.h"
#include "game/plr_car.h"
#include "game/plr_main.h"
#include "game/settings.h"
#include "game/tob_main.h"

void init_main(HINSTANCE instance, int show);
void exit_main();
void StartRace();
void handle_game();
void UpdateBonusEffects();
void CountFrame();
int HandleGameMessages();
int IsKeyDown(int key);
int GetAngleTo(int object, Vector3 position);
void UpdatePlaces();
void CompleteLap();
void SaveRaceRecord();
void PortEndPause();
void PortReleaseKeys();
void SetGameState(int state);
extern int g_isRunning;
extern int g_pauseMode;
extern int g_gameState;
extern int g_lap;

static struct
{
    bool m_isUsed;
    float m_steer, m_throttle, m_brake;
} g_stick;

// For Controls::UpdatePedals (CMakeLists.txt). The wheel turns as far as the stick, as fast as with the keys or up to
// STICK_RATE times that. What a key does counts too.
static const float STICK_RATE = 3.0f;

void PortUseStick(float before, float rate, float& steer, float& throttle, int& brake)
{
    if (!g_stick.m_isUsed)
        return;
    if (g_stick.m_steer != 0.0f || steer == 0.0f)
    {
        float most = rate * STICK_RATE * 100.0f;
        float wanted = g_stick.m_steer * 100.0f;
        steer = before + fminf(fmaxf(wanted - before, -most), most);
    }
    throttle = fmaxf(throttle, g_stick.m_throttle * 100.0f);
    brake = std::max(brake, (int) (g_stick.m_brake * 100.0f));
}

// Where an instrument of the game goes on a screen with another shape (CMakeLists.txt): by the place it has on the
// game's own. Texts go as a whole. At the finish the portraits move to the middle.
void PortPlaceHud(const char* name, bool isElement, float x, float y)
{
    static float finish = 0.0f;
    static long long lastTime = 0;
    bool isText = !strncmp(name, "STRING_", 7);
    if (isText && isElement)
        return;
    long long now = PortGetGameTime();
    float step = (now - lastTime) / 700000.0f;
    lastTime = now;
    finish = g_overlay.m_state == OVERLAY_FINISH ? fminf(1.0f, finish + step) : 0.0f;
    bool isPortrait = !strncmp(name, "PLAYER_", 7) || !strcmp(name, "OVL_PLAYER_OUTLINE");
    PortHudPlace& place = g_portHudPlace;
    place = {0.0f, 0.0f, true, !strcmp(name, "OVL_FROZEN_FRAME")};
    if (!strncmp(name, "STRING_FINISH", 13))
        return;
    if (isPortrait)
    {
        place.m_y = finish - 1.0f;
        return;
    }
    place.m_x = x > 0.5f ? 1.0f : x < -0.5f ? -1.0f : 0.0f;
    place.m_y = y > 0.4f ? -1.0f : y < -0.2f ? 1.0f : 0.0f;
}

void PortEndHud()
{
    g_portHudPlace = {0.0f, 0.0f, false, false};
}

static bool g_isStarted;
static bool g_isPauseShown;
static float g_sound[2048 * 2];

void render_game();
void draw_2d_display();
void ShowFrame();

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

// width and height: what is drawn; pageWidth and pageHeight: the canvas.
EMSCRIPTEN_KEEPALIVE void vr_picture(int width, int height, int pageWidth, int pageHeight, int samples)
{
    PortSetPicture({width, height, pageWidth, pageHeight, samples});
}
EMSCRIPTEN_KEEPALIVE void vr_view(float left, float top, float width, float height, float hudLeft, float hudTop,
                                  float hudRight, float hudBottom)
{
    g_portView = {left, top, width, height, hudLeft, hudTop, hudRight, hudBottom};
}
EMSCRIPTEN_KEEPALIVE int vr_most_samples() { return PortGetMostSamples(); }
EMSCRIPTEN_KEEPALIVE int vr_largest_picture() { return PortGetLargestPicture(); }

// A wheel or stick from -1 to 1 and pedals from 0 to 1. While isUsed is 0 the keys steer.
EMSCRIPTEN_KEEPALIVE void vr_stick(int isUsed, float steer, float throttle, float brake)
{
    g_stick = {isUsed != 0, steer, throttle, brake};
}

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

// 0 when the race is over. time: in milliseconds, of the picture that is made.
EMSCRIPTEN_KEEPALIVE int vr_frame(double time)
{
    if (!g_isStarted)
        return 0;
    PortSetGameTime((long long) (time * 1000.0));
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

// The same moment again: the page changed its size or the quality while the race stands still.
EMSCRIPTEN_KEEPALIVE void vr_redraw()
{
    if (!g_isStarted)
        return;
    render_game();
    if (!g_overlayDisabled)
        draw_2d_display();
    ShowFrame();
}

// 0 driving, 1 paused, 2 the question to quit, 3 finished or game over.
EMSCRIPTEN_KEEPALIVE int vr_state()
{
    if (g_pauseMode)
        return g_pauseMode;
    return g_gameState == 3 || g_gameState == 6 ? 3 : 0;
}

// Left and right in turns, at most 2048 of each.
EMSCRIPTEN_KEEPALIVE float* vr_sound(int count)
{
    PortMixSound(g_sound, count);
    return g_sound;
}
EMSCRIPTEN_KEEPALIVE void vr_mute(int isMuted) { PortMuteSound(isMuted); }

// For the checks, which drive a whole race: the angle from the nose of the player's car to the road this many pieces
// ahead (4096 is a full turn), in the middle or on a lane, how far the race is, and the places of the camera and the car.
EMSCRIPTEN_KEEPALIVE float* vr_road(int ahead, int lane)
{
    static float road[13];
    Object& car = g_objects[g_playerObject];
    Chunk& chunk = g_chunks[g_chunkOrder[(car.m_chunk + ahead + g_chunkOrderCount) % g_chunkOrderCount]];
    int count = g_direction ? chunk.m_laneCount : chunk.m_oppositeLaneCount;
    int* lanes = g_direction ? chunk.m_lanes : chunk.m_oppositeLanes;
    Vector3 target = lane >= 0 && count ? g_waypoints[lanes[std::min(lane, count - 1)]].m_position : chunk.m_position;
    road[0] = GetAngleTo(g_playerObject, target);
    road[1] = car.m_speed;
    road[2] = g_playerChunksDriven;
    road[3] = g_lapCount * g_chunkCount;
    road[4] = g_playerPosition;
    road[5] = g_playerDamage;
    road[6] = count;
    const Vector3& eye = g_cameras[g_raceCameras.m_numbers[g_cameraKind]].m_position;
    const Vector3& place = g_objectTypes[car.m_type].m_position;
    const float places[6] = {eye.x, eye.y, eye.z, place.x, place.y, place.z};
    std::copy(places, places + 6, road + 7);
    return road;
}

// For the checks of the results and the prizes: the finish at once (TriggerFinish), first when isFirst is 1.
EMSCRIPTEN_KEEPALIVE void vr_finish(int isFirst)
{
    if (isFirst)
        g_playerChunksDriven = g_lapCount * g_chunkCount - 1;
    UpdatePlaces();
    while (g_lap < g_lapCount)
        CompleteLap();
    SaveRaceRecord();
    SetGameState(3);
}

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
