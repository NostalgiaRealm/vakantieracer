// What the race was started with, from the INI files, and what the menu reads after it. Original
// file: RED\Game\prog\Gm_ini.cpp. The names are ours, except load_racer_info, load_track_info,
// load_player_info, load_etappe_info, load_music_info and write_player_info, which are in messages.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include <iostream>

// GLOBAL: SPEL 0x0054b8f5
// _Ios_init

// GLOBAL: SPEL 0x0054b8f4
// _Wios_init

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#include "../dxdraw/inifile.h"
#include "../dxdraw/initlib.h"
#include "ai.h"
#include "car_race.h"
#include "events.h"
#include "gfx_main.h"
#include "gm_config.h"
#include "plr_car.h"
#include "plr_main.h"
#include "settings.h"
#include "triggers.h"
#include "vehicles.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\Gm_ini.cpp"

const int NO_RECORD = 0x0fffffff;

// GLOBAL: SPEL 0x0054b910
int g_stageCount = 0;

// GLOBAL: SPEL 0x0054b914
StageRecord g_stages[MAX_STAGES] = {0};

// GLOBAL: SPEL 0x0054c9d6
int g_musicCount = 0;

// GLOBAL: SPEL 0x0054c9da
char g_musicNames[MAX_MUSIC][14] = {0};

// GLOBAL: SPEL 0x0054cb7e
int g_music = 0;

// GLOBAL: SPEL 0x0054cb82
int g_resolution = 0;

// GLOBAL: SPEL 0x0054cb86
int g_isPaletteMode = 0;

// GLOBAL: SPEL 0x0054cb8a
int g_stage = 0;

// GLOBAL: SPEL 0x0054cb8e
int g_unk0x0054cb8e = 0;

// GLOBAL: SPEL 0x0054cb92
int g_gameState = 0;

// GLOBAL: SPEL 0x0054cb96
int g_background = 0;

// GLOBAL: SPEL 0x0054cb9a
int g_resizeTextures = 0;

// GLOBAL: SPEL 0x0054cb9e
int g_startChunk = 0;

// GLOBAL: SPEL 0x0054cba2
int g_visibleChunks = 0;

// GLOBAL: SPEL 0x0054cba6
int g_unk0x0054cba6 = 0;

// GLOBAL: SPEL 0x0054cbaa
int g_sound3d = 0;

// GLOBAL: SPEL 0x0054cbae
int g_fuelPrice = 0;

// GLOBAL: SPEL 0x0054cbb2
int g_unk0x0054cbb2 = 0;

// GLOBAL: SPEL 0x0054cbb6
int g_unk0x0054cbb6 = 0;

// GLOBAL: SPEL 0x0054cbba
int g_textureCopy = 0;

// GLOBAL: SPEL 0x0054cbbe
int g_collisionsOff = 0;

// GLOBAL: SPEL 0x0054cbc2
int g_unk0x0054cbc2 = 0;

// GLOBAL: SPEL 0x0054cbc6
int g_unk0x0054cbc6 = 0;

// GLOBAL: SPEL 0x0054cbca
int g_unk0x0054cbca = 0;

// The messages of ai_main.CPP call it FRAME.
// GLOBAL: SPEL 0x0054cbce
int g_frame = 0;

// GLOBAL: SPEL 0x0054cbd2
int g_fog = 0;

// GLOBAL: SPEL 0x0054cbd6
int g_waitForVerticalBlank = 0;

// GLOBAL: SPEL 0x0054cbda
int g_direction = 0;

// GLOBAL: SPEL 0x0054cbde
int g_lapRecord = 0;

// GLOBAL: SPEL 0x0054cbe2
int g_raceRecord = 0;

// GLOBAL: SPEL 0x0054cbe6
int g_lastLapTime = 0;

// GLOBAL: SPEL 0x0054cbea
int g_lap = 0;

// GLOBAL: SPEL 0x0054cbee
int g_lapCount = 0;

// GLOBAL: SPEL 0x0054cbf2
int g_textureFilter = 0;

// GLOBAL: SPEL 0x0054cbf6
int g_clouds = 0;

// GLOBAL: SPEL 0x0054cbfa
int g_finishFlag = 0;

// GLOBAL: SPEL 0x0054cbfe
int g_skidMarks = 0;

// GLOBAL: SPEL 0x0054cc02
int g_fadeSkidMarks = 0;

// GLOBAL: SPEL 0x0054cc06
int g_steeringModel = 0;

// GLOBAL: SPEL 0x0054cc0a
int g_particles = 0;

// GLOBAL: SPEL 0x0054cc0e
int g_rainParticles = 0;

// GLOBAL: SPEL 0x0054cc12
int g_overlayDisabled = 0;

// GLOBAL: SPEL 0x0054cc16
int g_overlayDetail = 0;

// GLOBAL: SPEL 0x0054cc1a
int g_sourceBlends = 0;

// GLOBAL: SPEL 0x0054cc1e
int g_destinationBlends = 0;

// GLOBAL: SPEL 0x0054cc22
int g_objectLights = 0;

// GLOBAL: SPEL 0x0054cc26
int g_aiModel = 0;

// GLOBAL: SPEL 0x0054cc2a
int g_trafficAiModel = 0;

// GLOBAL: SPEL 0x0054cc2e
int g_gamma = 0;

// GLOBAL: SPEL 0x0054cc32
int g_alphaBlending = 0;

// GLOBAL: SPEL 0x0054cc36
int g_difficultyModifier = 0;

// GLOBAL: SPEL 0x0054cc3a
int g_demo = 0;

// GLOBAL: SPEL 0x0054cc3e
int g_tweakMode = 0;

// GLOBAL: SPEL 0x0054cc42
int g_isBritish = 0;

// GLOBAL: SPEL 0x0054cc46
int g_league = 0;

// GLOBAL: SPEL 0x0054cc4a
int g_hasPolice = 0;

// GLOBAL: SPEL 0x0054cc4e
int g_hasTraffic = 0;

// GLOBAL: SPEL 0x0054cc52
int g_hasOpponents = 0;

// GLOBAL: SPEL 0x0054cc56
int g_hasCheckpoints = 0;

// GLOBAL: SPEL 0x0054cc5a
int g_isInvulnerable = 0;

// GLOBAL: SPEL 0x0054cc5e
int g_radar = 0;

// GLOBAL: SPEL 0x0054cc62
float g_unk0x0054cc62 = 0.0f;

// How many milliseconds that are left of the countdown earn one of money. It lies next to the data
// of the triggers, so the file is a guess.
// GLOBAL: SPEL 0x004feee4
int g_checkpointSpeed = 50;

void LoadOpponentCount();
void LoadLeague();
void load_track_info();
void load_player_info();
void load_etappe_info();
void load_music_info();
void LoadBackground();
void LoadResizeTextures();
void LoadStartChunk();
void LoadVisibleChunks();
void LoadSound3d();
void LoadFuelPrice();
void load_racer_info();
void LoadTextureCopy();
void LoadCollisionsOff();
void LoadUpgrades();
void LoadDifficulty();
void LoadFog();
void LoadWaitForVerticalBlank();
void LoadTextureFilter();
void LoadRecords();
void LoadLapCount();
void LoadWaitScreens();
void LoadGraphicsOptions();
void LoadSteeringModel();
void LoadAiModel();
void LoadTrafficAiModel();
void LoadDifficultyModifier();
void LoadDemo();
void LoadTweakMode();
void LoadBritish();
void LoadAiSettings();
void write_player_info();
void WriteRacers();
void ReadCopNames(); // 0x00403d40

// This one and the next two lie between gm_clock.cpp and Gm_ini.cpp, so the file is a guess.
// FUNCTION: SPEL 0x00435a20
void ClearFinished()
{
    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    write_ini_value_setting("PLAYER", "finished", 0);
}

// FUNCTION: SPEL 0x00435a60
void LoadOptions()
{
    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    g_hasPolice = read_ini_value_setting("Options", "Police");
    g_hasTraffic = read_ini_value_setting("Options", "traffic");
    g_hasCheckpoints = read_ini_value_setting("Options", "BonusCountDown");
    g_isInvulnerable = read_ini_value_setting("Options", "Invulnerable");
    g_hasOpponents = read_ini_value_setting("Options", "opponents");
}

// FUNCTION: SPEL 0x00435af0
void LoadSettings()
{
    LoadOpponentCount();
    LoadOptions();
    LoadLeague();
    load_track_info();
    load_player_info();
    load_etappe_info();
    load_music_info();
    LoadBackground();
    LoadResizeTextures();
    LoadStartChunk();
    LoadVisibleChunks();
    LoadSound3d();
    LoadFuelPrice();
    load_racer_info();
    LoadTextureCopy();
    LoadCollisionsOff();
    LoadUpgrades();
    LoadDifficulty();
    LoadFog();
    LoadWaitForVerticalBlank();
    LoadTextureFilter();
    LoadRecords();
    LoadLapCount();
    LoadWaitScreens();
    LoadGraphicsOptions();
    LoadSteeringModel();
    LoadAiModel();
    LoadTrafficAiModel();
    LoadDifficultyModifier();
    LoadDemo();
    LoadTweakMode();
    LoadBritish();
    LoadAiSettings();
    ReadCopNames();
    g_configFiles.Register("CAR_CFG.INI", "Car Configurations");
    g_vehicles.ReadLeague("Car Configurations", g_league);
}

// FUNCTION: SPEL 0x00435c90
void LoadOpponentCount()
{
    g_configFiles.Register("INTEL.INI", "AI Settings");
    set_ini_filename(g_configFiles.Find("AI Settings")->c_str());
    g_opponentCount = read_ini_value_setting("General", "NrOpponents");
    if (g_opponentCount > OPPONENT_COUNT)
        FatalError("(%s):%d Too many opponents for the game. Maximum of %d\n", SOURCE, 138, OPPONENT_COUNT);
}

// FUNCTION: SPEL 0x00435d00
void LoadLeague()
{
    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    g_league = read_ini_value_setting("league", "league");
}

// FUNCTION: SPEL 0x00435d40
void LoadTweakMode()
{
    set_ini_filename(g_configFiles.Find("System Settings")->c_str());
    g_tweakMode = read_ini_value_setting("helpdesk", "tweak_mode");
}

// FUNCTION: SPEL 0x00435d80
void LoadBritish()
{
    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    g_isBritish = read_ini_value_setting("ETAPPE", "british");
}

// FUNCTION: SPEL 0x00435dc0
void LoadDemo()
{
    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    g_demo = read_ini_value_setting("OPTIONS", "demo");
}

// FUNCTION: SPEL 0x00435e00
void LoadDifficultyModifier()
{
    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    g_difficultyModifier = read_ini_value_setting("OPTIONS", "dif_mod");
}

// FUNCTION: SPEL 0x00435e40
void LoadSteeringModel()
{
    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    g_steeringModel = read_ini_value_setting("OPTIONS", "stuur_model");
}

// FUNCTION: SPEL 0x00435e80
void LoadAiModel()
{
    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    g_aiModel = read_ini_value_setting("OPTIONS", "ai_model");
}

// FUNCTION: SPEL 0x00435ec0
void LoadAiSettings()
{
    g_configFiles.Register("INTEL.INI", "AI Settings");
    set_ini_filename(g_configFiles.Find("AI Settings")->c_str());
    g_stopSpeed = read_ini_value_setting("GENERAL", "StopSpeed");
    g_chaseTimeEasy = read_ini_value_setting("GENERAL", "ChaseTimeEasy");
    g_chaseTimeHard = read_ini_value_setting("GENERAL", "ChaseTimeHard");
    g_giveUpDistance = read_ini_value_setting("GENERAL", "GiveUpDist");
    g_copsPerPlayerEasy = read_ini_value_setting("GENERAL", "CopsPerPlayerEasy");
    g_copsPerPlayerHard = read_ini_value_setting("GENERAL", "CopsPerPlayerHard");
    g_copsPerRacer = read_ini_value_setting("GENERAL", "CopsPerRacer");
    g_maxSpeeds[0] = read_ini_value_setting("VIOLATIONS", "MaxSpeed60");
    g_maxSpeeds[1] = read_ini_value_setting("VIOLATIONS", "MaxSpeed80");
    g_maxSpeeds[2] = read_ini_value_setting("VIOLATIONS", "MaxSpeed120");
    g_maxSpeeds[3] = read_ini_value_setting("VIOLATIONS", "NoMaxSpeed");
    g_maxSpeeds[0] *= 0.25f;
    g_maxSpeeds[1] *= 0.25f;
    g_maxSpeeds[2] *= 0.25f;
    g_maxSpeeds[3] *= 0.25f;
    g_catchUpClose[0] = read_ini_value_setting("GENERAL", "CatchUpCloseEasy") * 0.25f;
    g_catchUpClose[1] = read_ini_value_setting("GENERAL", "CatchUpCloseNormal") * 0.25f;
    g_catchUpFar[0] = read_ini_value_setting("GENERAL", "CatchUpFarEasy") * 0.25f;
    g_catchUpFar[1] = read_ini_value_setting("GENERAL", "CatchUpFarNormal") * 0.25f;
    g_catchUpCloseChunk[0] = read_ini_value_setting("GENERAL", "CatchUpCloseChunkEasy");
    g_catchUpCloseChunk[1] = read_ini_value_setting("GENERAL", "CatchUpCloseChunkNormal");
    g_catchUpFarChunk = read_ini_value_setting("GENERAL", "CatchUpFarChunk");
    g_catchUpSpeed = read_ini_value_setting("GENERAL", "CatchUpSpeed") * 0.25f;
    g_slowDownFactor = read_ini_value_setting("GENERAL", "SlowDownFactor") * 0.25f;
    g_speedUpFactor = read_ini_value_setting("GENERAL", "SpeedUpFactor") * 0.25f;
}

// FUNCTION: SPEL 0x004361f0
void LoadTrafficAiModel()
{
    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    g_trafficAiModel = read_ini_value_setting("OPTIONS", "traffic_ai_model");
}

// FUNCTION: SPEL 0x00436230
void LoadGraphicsOptions()
{
    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    g_clouds = read_ini_value_setting("GFX OPTIONS", "clouds");
    g_finishFlag = read_ini_value_setting("GFX OPTIONS", "finish_flag");
    g_skidMarks = read_ini_value_setting("GFX OPTIONS", "skidmarks");
    g_fadeSkidMarks = read_ini_value_setting("GFX OPTIONS", "fade_skmarks");
    g_particles = read_ini_value_setting("GFX OPTIONS", "particles");
    g_rainParticles = read_ini_value_setting("GFX OPTIONS", "part_rain");
    g_overlayDisabled = read_ini_value_setting("GFX OPTIONS", "disable_overlay");
    g_overlayDetail = read_ini_value_setting("GFX OPTIONS", "overlay_detail");
    g_objectLights = read_ini_value_setting("GFX OPTIONS", "object_lights");
    g_gamma = read_ini_value_setting("GFX OPTIONS", "gamma");
    g_alphaBlending = read_ini_value_setting("GFX OPTIONS", "alpha_blending");
    g_radar = read_ini_value_setting("GFX OPTIONS", "radar");
    g_unk0x0054cc62 = 0.45f;
}

// FUNCTION: SPEL 0x00436360
void LoadWaitScreens()
{
    char key[12];
    char name[256];
    const char* high = "wait_hi"; // the original has each of the two texts once
    const char* low = "wait_lo";

    set_ini_filename(g_configFiles.Find("System Settings")->c_str());
    if (g_resolution < 0 || g_resolution > 5)
        FatalError("%s (%d) Unknown resolution! \n Resolution was %d", SOURCE, 273, g_resolution);

    for (int i = 0; i < g_stageCount; i++)
    {
        sprintf(key, "%d", i);
        if (g_isPaletteMode)
        {
            if (g_resolution == 1)
                read_ini_string_setting(high, key, name, 199);
            else
                read_ini_string_setting(low, key, name, 199);
        }
        else
            read_ini_string_setting(high, key, name, 199);
        if (strlen(name) == 0)
            FatalError("%s (%d) No fname found for PCX! \n Etappe:%d Resolution: %d", SOURCE, 300, i, g_resolution);
        if ((int)strlen(name) >= 13)
            FatalError("%s (%d) Filename too long in ini-file! Length: %d", SOURCE, 305, strlen(name));
        strcpy(g_waitScreens[i], name);
    }
}

// A road from start to finish has no laps.
// FUNCTION: SPEL 0x004364d0
void LoadLapCount()
{
    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    g_lapCount = read_ini_value_setting("OPTIONS", "NRLAPS");
    if (g_lapCount < 1 || g_lapCount > 999)
        FatalError("%s (%d) Incorrect value for nr of laps!\nValue %d", SOURCE, 323, g_lapCount);
    if (!g_stages[g_stage].m_isCity)
        g_lapCount = 1;
}

// Does not match yet: with /O2 count and wsprintf change places in the registers, with /Ox they do not.
// FUNCTION: SPEL 0x00436550
void LoadRecords()
{
    char key[64];
    int i, count;

    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    wsprintf(key, "LAP_RECORD_E%d_L%d", g_stage, g_league);
    g_lapRecord = read_ini_value_setting("BEST TIMES", key);
    if (g_lapRecord == 0)
        g_lapRecord = NO_RECORD;
    wsprintf(key, "RACE_RECORD_E%d_L%d", g_stage, g_league);
    g_raceRecord = read_ini_value_setting("BEST TIMES", key);
    if (g_raceRecord == 0)
        g_raceRecord = NO_RECORD;
    sprintf(key, "TIME_CHECK_COUNT_E%d_L%d", g_stage, g_league);
    count = read_ini_value_setting("BEST TIMES", key);
    if (count < 0 || count >= MAX_TIME_CHECKS)
        FatalError("%s (%d) Incorrect nr of time checks! Time checks: %d", SOURCE, 362, count);
    for (i = 0; i < count; i++)
    {
        wsprintf(key, "TIME_CHECK_E%d_C%d_L%d", g_stage, i, g_league);
        g_recordTimeChecks[i] = read_ini_value_setting("BEST TIMES", key);
        if (g_recordTimeChecks[i] == 0)
            FatalError("%s (%d) Value not found for checkpoint! Track: %d, Checkpoint: %d", SOURCE, 373, g_stage, i);
    }
}

// FUNCTION: SPEL 0x004366c0
void LoadWaitForVerticalBlank()
{
    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    g_waitForVerticalBlank = read_ini_value_setting("OPTIONS", "WAITVBL");
}

// FUNCTION: SPEL 0x00436700
void LoadTextureFilter()
{
    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    g_textureFilter = read_ini_value_setting("OPTIONS", "filter");
}

// FUNCTION: SPEL 0x00436740
void LoadFog()
{
    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    g_fog = read_ini_value_setting("OPTIONS", "FOG");
}

// FUNCTION: SPEL 0x00436780
void LoadDifficulty()
{
    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    g_unk0x0054cbc6 = read_ini_value_setting("OPTIONS", "difficulty");
}

// FUNCTION: SPEL 0x004367c0
void LoadUpgrades()
{
    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    g_engineLevel = read_ini_value_setting("PLAYER", "motor");
    g_tyreLevel = read_ini_value_setting("PLAYER", "banden");
    g_turboLevel = read_ini_value_setting("PLAYER", "turbo");
    g_absLevel = read_ini_value_setting("PLAYER", "abs");
    g_gearboxLevel = read_ini_value_setting("PLAYER", "versnellingsbak");
    g_injectionLevel = read_ini_value_setting("PLAYER", "injectie");
}

// FUNCTION: SPEL 0x00436860
void LoadCollisionsOff()
{
    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    g_collisionsOff = read_ini_value_setting("OPTIONS", "collisionoff");
}

// FUNCTION: SPEL 0x004368a0
void LoadTextureCopy()
{
    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    g_textureCopy = read_ini_value_setting("OPTIONS", "texturecopy");
}

// FUNCTION: SPEL 0x004368e0
void load_racer_info()
{
    char key[32];
    char text[200];

    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    int count = read_ini_value_setting("RACERS", "COUNT");
    if (count != OPPONENT_COUNT)
        FatalError("(load_racer_info) %s(%d) : Invalid nmb of racers %d (3)", SOURCE, 476, count);

    for (int i = 0; i < count; i++)
    {
        int j;

        sprintf(key, "%d", i);
        read_ini_string_setting("RACERS", key, text, 199);
        if (strlen(text) == 0)
            FatalError("(load_racer_info) %s(%d) : No valid ini settings for racer %d", SOURCE, 490, i);
        if (get_ini_arguments_online(text, NULL) != 3)
            FatalError("(load_racer_info) %s(%d) : Invalid number of arguments for racer %d", SOURCE, 499, i);
        g_racers[i].m_unk0x00 = get_ini_argument_value(0);
        g_racers[i].m_position = get_ini_argument_value(1);
        g_racers[i].m_time = get_ini_argument_value(2);

        sprintf(key, "DAM%d", i);
        read_ini_string_setting("RACERS", key, text, 199);
        if (strlen(text) == 0)
            FatalError("(load_racer_info) %s(%d) : No valid ini settings for racer %d", SOURCE, 511, i);
        if (get_ini_arguments_online(text, NULL) != DAMAGE_REGION_COUNT)
            FatalError("(load_racer_info) %s(%d) : Invalid number of arguments for racer %d", SOURCE, 518, i);
        for (j = 0; j < DAMAGE_REGION_COUNT; j++)
            g_racers[i].m_damageMeshes[j] = get_ini_argument_value(j);

        sprintf(key, "VAL%d", i);
        read_ini_string_setting("RACERS", key, text, 199);
        if (strlen(text) == 0)
            FatalError("(load_racer_info) %s(%d) : No valid ini settings for racer %d", SOURCE, 533, i);
        if (get_ini_arguments_online(text, NULL) != DAMAGE_REGION_COUNT)
            FatalError("(load_racer_info) %s(%d) : Invalid number of arguments for racer %d", SOURCE, 540, i);
        for (j = 0; j < DAMAGE_REGION_COUNT; j++)
            g_racers[i].m_damageValues[j] = get_ini_argument_value(j);
    }
}

// FUNCTION: SPEL 0x00436b50
void LoadFuelPrice()
{
    Log("set_benzine_prijs\n");
    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    g_fuelPrice = read_ini_value_setting("OPTIONS", "BENZINEPRIJS");
}

// FUNCTION: SPEL 0x00436ba0
void LoadSound3d()
{
    Log("set_3dsound_onoff\n");
    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    g_sound3d = read_ini_value_setting("OPTIONS", "3DSOUND");
}

// FUNCTION: SPEL 0x00436bf0
void LoadBackground()
{
    Log("set_game_background_onoff\n");
    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    g_background = read_ini_value_setting("OPTIONS", "BACKGROUND");
}

// FUNCTION: SPEL 0x00436c40
void LoadResizeTextures()
{
    Log("set_resize_texture_onoff\n");
    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    g_resizeTextures = read_ini_value_setting("OPTIONS", "RESIZETEXTURE");
}

// FUNCTION: SPEL 0x00436c90
void LoadStartChunk()
{
    Log("set_starting_chunk\n");
    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    g_startChunk = read_ini_value_setting("OPTIONS", "STARTCHUNK");
}

// FUNCTION: SPEL 0x00436ce0
void LoadVisibleChunks()
{
    Log("set_visible_chunks\n");
    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    g_visibleChunks = read_ini_value_setting("OPTIONS", "VISIBLECHUNKS");
    if (g_visibleChunks < 10)
        g_visibleChunks = 10;
}

// FUNCTION: SPEL 0x00436d40
void load_track_info()
{
    char key[4];
    char text[200];

    Log("load_track_info\n");
    set_ini_filename(g_configFiles.Find("System Settings")->c_str());
    g_stageCount = read_ini_value_setting("MAPS", "COUNT");
    if (g_stageCount <= 0 || g_stageCount > MAX_STAGES)
        FatalError("(load_track_info) %s(%d) : Invalid nmb of tracks %d", SOURCE, 658, g_stageCount);

    for (int i = 0; i < g_stageCount; i++)
    {
        sprintf(key, "%d", i);
        read_ini_string_setting("MAPS", key, text, 199);
        if (strlen(text) == 0)
            FatalError("(load_track_info) %s(%d) : No valid ini settings for track %d", SOURCE, 672, i);
        if (get_ini_arguments_online(text, NULL) != 14)
            FatalError("(load_track_info) %s(%d) : Invalid number of arguments for track %d", SOURCE, 681, i);

        g_stages[i].m_isCity = get_ini_argument_value(0);
        get_ini_argument_string(1, text, 13);
        strcpy(g_stages[i].m_mapName, _strupr(text));
        get_ini_argument_string(2, text, 13);
        sprintf(g_stages[i].m_textures[0], "%s.pcx", _strupr(text));
        get_ini_argument_string(3, text, 13);
        sprintf(g_stages[i].m_textures[1], "%s.pcx", _strupr(text));
        get_ini_argument_string(4, text, 13);
        sprintf(g_stages[i].m_textures[2], "%s.pcx", _strupr(text));
        get_ini_argument_string(5, text, 13);
        sprintf(g_stages[i].m_textures[3], "%s.pcx", _strupr(text));
        get_ini_argument_string(6, text, 13);
        sprintf(g_stages[i].m_lowSky, "%s.pcx", _strupr(text));
        get_ini_argument_string(7, text, 13);
        sprintf(g_stages[i].m_highSky, "%s.pcx", _strupr(text));
        get_ini_argument_string(8, text, 30);
        strcpy(g_stages[i].m_name, _strupr(text));
        get_ini_argument_string(11, text, 3);
        g_stages[i].m_ambientRed = atoi(text);
        get_ini_argument_string(12, text, 3);
        g_stages[i].m_ambientGreen = atoi(text);
        get_ini_argument_string(13, text, 3);
        g_stages[i].m_ambientBlue = atoi(text);
        g_stages[i].m_music = get_ini_argument_value(9);
        g_stages[i].m_timer = get_ini_argument_value(10);
    }
}

// The last message of a region prints a whole number with %f.
// FUNCTION: SPEL 0x00437050
void load_player_info()
{
    char key[32];
    char text[200];
    int i;

    Log("Entry load_player_info\n");
    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    SetMoney(read_ini_value_setting("PLAYER", "money"));
    SetFinishPosition(0);
    SetTimeBonus(0);
    SetUnk0x0054d00c(read_ini_value_setting("PLAYER", "turbo_amount"));
    Log("set_game_playercar\n");
    g_playerCar = read_ini_value_setting("PLAYER", "CAR");
    if (g_playerCar < 0 || g_playerCar > 10)
        FatalError("(set_player_info) %s(%d) : Invalid car %d", SOURCE, 764, g_playerCar);
    g_isCop = read_ini_value_setting("PLAYER", "copland");
    g_playerPosition = g_opponentCount;
    if (g_playerPosition < 0)
        g_playerPosition = 0;
    if (g_playerPosition > g_opponentCount)
        g_playerPosition = g_opponentCount;
    if (!g_hasOpponents)
        g_playerPosition = 0;
    SetUnk0x0054cff8(read_ini_value_setting("PLAYER", "DAMAGE"));

    sprintf(key, "DAMAGE_MESH");
    read_ini_string_setting("PLAYER", key, text, 199);
    Log("Buffer read: %s.\n", text);
    if (strlen(text) == 0)
        FatalError("(load_player_info) %s(%d) : No valid ini settings for damage", SOURCE, 804);
    if (get_ini_arguments_online(text, NULL) != DAMAGE_REGION_COUNT)
        FatalError("(load_player_info) %s(%d) : Invalid number of arguments for player damage", SOURCE, 811);
    for (i = 0; i < DAMAGE_REGION_COUNT; i++)
    {
        g_playerDamageMeshes[i] = get_ini_argument_value(i);
        Log("Region %d: value %d.\n", i, get_ini_argument_value(i));
    }

    sprintf(key, "DAMAGE_VALUE");
    read_ini_string_setting("PLAYER", key, text, 199);
    Log("Buffer read: %s.\n", text);
    if (strlen(text) == 0)
        FatalError("(load_player_info) %s(%d) : No valid ini settings for damage", SOURCE, 825);
    if (get_ini_arguments_online(text, NULL) != DAMAGE_REGION_COUNT)
        FatalError("(load_player_info) %s(%d) : Invalid number of arguments for player damage", SOURCE, 832);
    for (i = 0; i < DAMAGE_REGION_COUNT; i++)
    {
        g_playerDamageValues[i] = get_ini_argument_value(i);
        Log("Region %d: value %f.\n", i, get_ini_argument_value(i));
    }
}

// FUNCTION: SPEL 0x004372e0
void load_etappe_info()
{
    Log("set_game_etappe\n");
    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    g_stage = read_ini_value_setting("ETAPPE", "ETAPPE");
    if (g_stage < 0 || g_stage > g_stageCount)
        FatalError("(load_etappe_info) %s(%d) : Invalid etappe %d", SOURCE, 858, g_stage);
    g_direction = read_ini_value_setting("ETAPPE", "DIRECTION");
}

// Each race gets the piece of music after the last one.
// FUNCTION: SPEL 0x00437370
void load_music_info()
{
    char key[4];
    char name[50];

    Log("load_music_info\n");
    set_ini_filename(g_configFiles.Find("System Settings")->c_str());
    g_musicCount = read_ini_value_setting("MUSIC", "COUNT");
    if (g_musicCount <= 0 || g_musicCount > MAX_MUSIC)
        FatalError("(load_music_info) %s(%d) : Invalid nmb of musics %d", SOURCE, 883, g_musicCount);

    for (int i = 0; i < g_musicCount; i++)
    {
        sprintf(key, "%d", i);
        read_ini_string_setting("MUSIC", key, name, 49);
        if (strlen(name) == 0)
            FatalError("(load_music_info) %s(%d) : No valid ini settings for music %d", SOURCE, 899, i);
        strncpy(g_musicNames[i], name, 13);
    }

    g_music = read_ini_value_setting("MUSIC", "LAST") + 1;
    if (g_music < 0)
        g_music = 0;
    if (g_music >= g_musicCount)
        g_music = 0;
    write_ini_value_setting("MUSIC", "LAST", g_music);
}

// FUNCTION: SPEL 0x004374b0
void WriteRecords()
{
    char key[64];

    if (g_isFinished)
    {
        set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
        wsprintf(key, "LAP_RECORD_E%d_L%d", g_stage, g_league);
        write_ini_value_setting("BEST TIMES", key, g_lapRecord);
        wsprintf(key, "RACE_RECORD_E%d_L%d", g_stage, g_league);
        write_ini_value_setting("BEST TIMES", key, g_raceRecord);
        if (g_lastTimeCheckCount < 0 || g_lastTimeCheckCount >= MAX_TIME_CHECKS)
            g_lastTimeCheckCount = 0;
        sprintf(key, "TIME_CHECK_COUNT_E%d_L%d", g_stage, g_league);
        write_ini_value_setting("BEST TIMES", key, g_lastTimeCheckCount);
        for (int i = 0; i < g_lastTimeCheckCount; i++)
        {
            wsprintf(key, "TIME_CHECK_E%d_C%d_L%d", g_stage, i, g_league);
            write_ini_value_setting("BEST TIMES", key, g_recordTimeChecks[i]);
        }
    }
}

// This one and the next lie between Gm_ini.cpp and gm_init.cpp, so the file is a guess.
// FUNCTION: SPEL 0x004375f0
void WriteResults()
{
    write_player_info();
    WriteRacers();
    WriteRecords();
}

// Where the opponents finished and what damage they had, for the menu.
// FUNCTION: SPEL 0x00437600
void WriteRacers()
{
    char key[32];
    char text[100];

    if (g_hasOpponents)
    {
        set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
        if (g_isFinished)
        {
            FinishOpponents();
            for (int i = 0; i < g_opponentCount; i++)
            {
                sprintf(key, "%d", i);
                sprintf(text, "%d,%d,%d", g_racers[i].m_unk0x00, g_racers[i].m_position, g_racers[i].m_time);
                write_ini_string_setting("RACERS", key, text);
                sprintf(key, "DAM%d", i);
                sprintf(text, "%d,%d,%d,%d,%d,%d,%d,%d", g_racers[i].m_damageMeshes[0],
                        g_racers[i].m_damageMeshes[1], g_racers[i].m_damageMeshes[2], g_racers[i].m_damageMeshes[3],
                        g_racers[i].m_damageMeshes[4], g_racers[i].m_damageMeshes[5], g_racers[i].m_damageMeshes[6],
                        g_racers[i].m_damageMeshes[7]);
                write_ini_string_setting("RACERS", key, text);
                sprintf(key, "VAL%d", i);
                sprintf(text, "%f,%f,%f,%f,%f,%f,%f,%f", g_racers[i].GetDamageValue(0), g_racers[i].GetDamageValue(1),
                        g_racers[i].GetDamageValue(2), g_racers[i].GetDamageValue(3), g_racers[i].GetDamageValue(4),
                        g_racers[i].GetDamageValue(5), g_racers[i].GetDamageValue(6), g_racers[i].GetDamageValue(7));
                write_ini_string_setting("RACERS", key, text);
            }
        }
    }
}

// FUNCTION: SPEL 0x004377a0
void write_player_info()
{
    char key[32];
    char text[1024];

    Log("Entry write_player_info\n");
    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    write_ini_value_setting("PLAYER", "finished", g_isFinished);
    for (int i = 0; i < g_lap; i++)
    {
        sprintf(key, "lap_%d_time", i + 1);
        write_ini_value_setting("PLAYER", key, g_lapTimes[i]);
    }
    write_ini_value_setting("PLAYER", "lapcount", g_lap);
    SetTimeBonus(g_timeLeft / g_checkpointSpeed);
    if (g_isFinished)
    {
        write_ini_value_setting("PLAYER", "money", GetMoney());
        write_ini_value_setting("PLAYER", "turbo_amount", GetUnk0x0054d00c());
        write_ini_value_setting("PLAYER", "radarbonus", GetFinishPosition());
        write_ini_value_setting("PLAYER", "checkpoint_money", GetTimeBonus());
        write_ini_value_setting("PLAYER", "damage", GetUnk0x0054cff8());
        write_ini_value_setting("PLAYER", "tracktime", g_raceTime);
        write_ini_value_setting("PLAYER", "position", g_playerPosition);
        sprintf(key, "DAMAGE_MESH");
        sprintf(text, "%d,%d,%d,%d,%d,%d,%d,%d", g_playerDamageMeshes[0], g_playerDamageMeshes[1],
                g_playerDamageMeshes[2], g_playerDamageMeshes[3], g_playerDamageMeshes[4], g_playerDamageMeshes[5],
                g_playerDamageMeshes[6], g_playerDamageMeshes[7]);
        write_ini_string_setting("PLAYER", key, text);
        sprintf(key, "DAMAGE_VALUE");
        sprintf(text, "%f,%f,%f,%f,%f,%f,%f,%f", g_playerDamageValues[0], g_playerDamageValues[1],
                g_playerDamageValues[2], g_playerDamageValues[3], g_playerDamageValues[4], g_playerDamageValues[5],
                g_playerDamageValues[6], g_playerDamageValues[7]);
        write_ini_string_setting("PLAYER", key, text);
    }
}
