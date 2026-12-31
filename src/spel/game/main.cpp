// The start and the end of the program, and its messages. Original file: RED\Game\prog\Main.cpp. The
// two functions at the ends lie beside it, so the file is a guess for them. The names
// are ours, except init_main, which is in messages.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include <iostream>

// GLOBAL: SPEL 0x0054e3fd
// _Ios_init

// GLOBAL: SPEL 0x0054e3fc
// _Wios_init

#include <stdio.h>
#include <windows.h>

#include "../dxdraw/inifile.h"
#include "../dxdraw/initlib.h"
#include "../dxdraw/surface.h"
#include "../engine/d3dlib.h"
#include "../engine/object.h"
#include "../engine/object3d.h"
#include "../engine/obj_mstx_cache.h"
#include "../engine/texture.h"
#include "../engine/timing.h"
#include "ai_radio.h"
#include "controls.h"
#include "gm_body.h"
#include "gm_config.h"
#include "gm_rate.h"
#include "lan_main.h"
#include "script.h"
#include "settings.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\Main.cpp"

void StartProgress();                         // 0x0042e1c0
void EndProgress();                           // 0x0042e1f0
void ShowNextStep();                          // 0x0042e2c0
void CloseGame();                             // 0x004358e0
void ClearFinished();                         // 0x00435a20
void LoadGraphicsOptions();                   // 0x00436230
void InitGame();                              // 0x00438820
void StartRace();                             // 0x00439440
void handle_game();                           // 0x004390a0
void UpdateBonusEffects();                    // 0x0043d6a0
void SaveScreenshot();
void SetLog(int target, int enabled);         // 0x00491450
void save_bmp(int unknown, const char* path); // 0x0049b930

// GLOBAL: SPEL 0x0054e400
int g_screenshotCount = 0;

// Waits while the window is not in front. Gives 1 when the program has to stop.
// FUNCTION: SPEL 0x004418b0
int HandleGameMessages()
{
    MSG message;
    int hasWaited = 0;
    int isMessage;
    do
    {
        do
        {
            isMessage = 0;
            if (PeekMessage(&message, 0, 0, 0, PM_REMOVE))
            {
                isMessage = 1;
                if (message.message == WM_QUIT)
                    return 1;
                TranslateMessage(&message);
                DispatchMessage(&message);
            }
            if (!g_isActive)
            {
                WaitMessage();
                hasWaited = 1;
            }
        } while (isMessage);
    } while (!g_isActive);
    if (hasWaited)
    {
        RestoreSurface(g_frontSurface);
        RestoreSurface(g_backSurface);
        RestoreSurface(g_bufferScreen);
        RestoreTextures();
        RestoreZBuffer();
        g_textureCache.Clear();
    }
    return 0;
}

// FUNCTION: SPEL 0x00441970
void init_main(HINSTANCE instance, int show)
{
    Log("Init ScriptEngine\n");
    g_bonusScript.Load();
    LoadSkeletSettings("System Settings");
    if (GetDebug())
        SetLog(0, 1);
    else
        SetLog(0, 0);
    LoadTexts();
    ClearFinished();
    LoadGraphicsOptions();
    Log("Initing 2d skelet\n");
    skelet2d_init(instance, show);
    GetControls()->Init(instance);
    switch (GetRenderfocus())
    {
    case 1:
        InitDirect3D(1, 10, 10, 4096);
        break;
    case 2:
        InitDirect3D(2, 10, 10, 4096);
        break;
    default:
        FatalError("%s(%d) - (init_main) - Illegal renderfocus.\n", SOURCE, 143);
        break;
    }
    StartProgress();
    Log("Initing game\n");
    InitGame();
    Log("Initing game timer.\n");
    g_timing.Start();
    Log("Calling 'handle_progress_bar'\n");
    ShowNextStep();
    Log("Calling 'end_progress_bar'\n");
    EndProgress();
    Log("Calling 'start_framecount_timing'\n");
    StartFrameCount();
    Log("Init CopRadio\n");
    g_copRadio.Load();
}

// FUNCTION: SPEL 0x00441aa0
void exit_main()
{
    StopFrameCount();
    Log("Exiting game\n");
    CloseGame();
    Log("Exiting race engine lib\n");
    Log("Exiting objects\n");
    DeleteObjectTypes();
    Log("Exiting 3d lib\n");
    CloseDirect3D();
    Log("Exiting 2d skelet\n");
    CloseSkelet();
    Log("Ready\n");
}

// FUNCTION: SPEL 0x00441b00
int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int show)
{
    try
    {
        g_configFiles.RegisterSettings(1);
        init_main(instance, show);
        Log("'init_main' completed.\n");
        Log("Calling 'start_game'");
        StartRace();
        Log("Entering main loop\n");
        while (g_unk0x0054cb8e)
        {
            Log("Calling 'handle_game'\n");
            handle_game();
            UpdateBonusEffects();
            Log("Calling 'handle_framecount_timing'\n");
            CountFrame();
            Log("Calling 'my_handle_win_msg'\n");
            if (HandleGameMessages())
                break;
            if (IsKeyDown(VK_CONTROL) && IsKeyDown(VK_F10))
                SaveScreenshot();
            g_copRadio.Update();
        }
        Log("Exiting main loop");
        Log("Calling 'exit main'\n");
        exit_main();
    }
    catch (...)
    {
        FatalError("Unhandled exception!");
    }
    return 0;
}

// Saves the screen under the next number.
// FUNCTION: SPEL 0x00441c30
void SaveScreenshot()
{
    char path[20];
    sprintf(path, "lvl%2.2d_%2.2d.bmp", g_stage, g_screenshotCount);
    save_bmp(1, path);
    g_screenshotCount++;
}
