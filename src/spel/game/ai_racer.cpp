// The opponents in the race. Original file: RED\Game\prog\ai_racer.cpp. The functions before
// 0x0040f9e0 come after its start-up functions, so they belong to it too.
// The names are ours. docs/reference/ai.md describes the states of an opponent.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include <iostream>

// GLOBAL: SPEL 0x005168a9
// _Ios_init

// GLOBAL: SPEL 0x005168a8
// _Wios_init

#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../davisupportlib/format.h"
#include "../dxdraw/inifile.h"
#include "../dxdraw/initlib.h"
#include "../engine/object.h"
#include "../engine/timing.h"
#include "../engine/waypoint.h"
#include "ai.h"
#include "ai_main.h"
#include "ai_path.h"
#include "ai_radio.h"
#include "car_data.h"
#include "car_whl.h"
#include "gm_config.h"
#include "plr_car.h"
#include "settings.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\ai_racer.cpp"

int IsRacerBraking(int record);                       // 0x004018c0
void DriveTo(int record, int path, Vector3 position); // 0x00401c10
void ApplyRules(int record);                          // 0x004060a0
void HandleAIObject(int record);                      // 0x0040a450
void KeepTarget(int record);                          // 0x00410740
int GetWaypointLink(int waypoint, int link);          // 0x004146e0
int GetLaneTowardTarget(int record);                  // 0x00414a20
void RollCar(int object);                             // 0x00416a00
void PitchCar(int object);                            // 0x00416b10
void PutOnGround(int object);                         // 0x00416d50

// It lies among the data of car_phys.cpp and what follows it, so the file is a guess.
// GLOBAL: SPEL 0x004f3e10
Racer g_racers[OPPONENT_COUNT] = {
    {3, 0, 1, -1}, {3, 0, 2, -1}, {3, 0, 3, -1}, {3, 0, 4, -1}, {3, 0, 5, -1}, {3, 0, 6, -1}};

// The sections and the key of opponent.ini.
// GLOBAL: SPEL 0x004f2728
const char* g_racerSection = "Racer %d Level %d";

// GLOBAL: SPEL 0x004f272c
const char* g_levelSection = "Level %d";

// GLOBAL: SPEL 0x004f2730
const char* g_distanceKey = "Distance%d%d";

// GLOBAL: SPEL 0x00516728
int g_racerDistances[OPPONENT_COUNT] = {0};

// The speeds of the cars before the freeze.
// GLOBAL: SPEL 0x00516740
Vector3 g_savedSpeeds[AI_RECORD_COUNT];

// GLOBAL: SPEL 0x005168ac
int g_pastPlaces[OPPONENT_COUNT + 1][20];

// F11 freezes the opponents, and so does one of the bonuses.
// GLOBAL: SPEL 0x00516adc
bool g_isFrozenByKey = false;

// GLOBAL: SPEL 0x00516add
bool g_isFreezeWanted = false;

// GLOBAL: SPEL 0x00516ade
bool g_isFrozen = false;

// CloseGame calls it first. There is nothing in it.
// FUNCTION: SPEL 0x0040f990
void CloseRacers()
{
}

// Nothing that was found calls it.
// FUNCTION: SPEL 0x0040f9a0
void SetSavedSpeeds(float speed)
{
    for (int i = 0; i < AI_RECORD_COUNT; i++)
        g_savedSpeeds[i].z = speed;
}

// FUNCTION: SPEL 0x0040f9c0
void SetFreezeWanted(bool isFreezeWanted)
{
    g_isFreezeWanted = isFreezeWanted;
}

// FUNCTION: SPEL 0x0040f9d0
bool AreRacersFrozen()
{
    return g_isFrozen;
}

// The object handler of an opponent. With g_tweakMode F11 stops the cars and lets them go on.
// FUNCTION: SPEL 0x0040f9e0
int HandleRacer(int object)
{
    int i;
    if (!g_isFrozenByKey && !g_isFrozen)
    {
        if (IsKeyDown(VK_F11) && g_tweakMode == 1)
            g_isFrozenByKey = true;
        if (g_isFreezeWanted == true)
            g_isFrozen = true;
        if (g_isFrozen == true || g_isFrozenByKey == true)
        {
            for (i = 0; i < AI_RECORD_COUNT; i++)
            {
                int car = g_aiRecords[i].m_object;
                if (car != -1)
                {
                    g_savedSpeeds[i] = g_objects[car].GetVelocity();
                    g_objects[car].m_sideSpeed = 0.0f;
                    g_objects[car].m_unk0xb4 = 0.0f;
                    g_objects[car].m_speed = 0.0f;
                    g_objects[car].m_pitchSpeed = 0.0f;
                    g_objects[car].m_turnSpeed = 0.0f;
                    g_objects[car].m_rollSpeed = 0.0f;
                }
            }
        }
        while (IsKeyDown(VK_F11))
            ;
    }
    if (g_isFrozenByKey == true || g_isFrozen == true)
    {
        if (IsKeyDown(VK_F11) && g_tweakMode == 1)
            g_isFrozenByKey = false;
        if (!g_isFreezeWanted)
            g_isFrozen = false;
        if (!g_isFrozenByKey && !g_isFrozen)
        {
            for (i = 0; i < g_opponentCount; i++)
            {
                int car = g_aiRecords[i].m_object;
                if (car != -1)
                    g_objects[car].GetVelocity() = g_savedSpeeds[i];
            }
        }
        while (IsKeyDown(VK_F11))
            ;
    }
    int record = FindAiRecord(object);
    if (record != -1)
    {
        if (!g_isFrozenByKey && !g_isFrozen)
        {
            ApplyRules(record);
            HandleAIObject(record);
        }
        else
        {
            g_objects[object].SlowDown(2.0f);
            g_objects[object].SlowSideways(2.0f);
            g_objects[object].SlowTurn(2.0f);
        }
    }
    else
        FatalError("(%s):%d. Given racer object is not active in Finite State Machine table\n", SOURCE, 350);
    HandleWheels(object, IsRacerBraking(record));
    KeepTarget(record);
    return 1;
}

// Gives an opponent a property from opponent.ini. The first message does not get the values that it prints, a bug
// of the original.
// FUNCTION: SPEL 0x0040fcc0
void SetRacerParameter(int record, const char* name)
{
    if (record >= g_opponentCount || record < 0)
        FatalError("(%s):%d Given index is not a racer index\n");
    if (strcmp(name, "NOVICE") == 0)
    {
        g_aiRecords[record].m_character |= 1;
        g_aiRecords[record].m_skill += 15.0f;
        return;
    }
    if (strcmp(name, "NORMAL") == 0)
    {
        g_aiRecords[record].m_character |= 2;
        g_aiRecords[record].m_skill += 17.0f;
        return;
    }
    if (strcmp(name, "SKILLED") == 0)
    {
        g_aiRecords[record].m_character |= 4;
        g_aiRecords[record].m_skill += 19.0f;
        return;
    }
    if (strcmp(name, "IRRITATING") == 0)
    {
        g_aiRecords[record].m_character |= 8;
        return;
    }
    if (strcmp(name, "AGGRESSIVE") == 0)
    {
        g_aiRecords[record].m_character |= 0x10;
        return;
    }
    if (strcmp(name, "PUSHING") == 0)
    {
        g_aiRecords[record].m_character |= 0x20;
        return;
    }
    FatalError("(%s):%d Unknown racer parameter %s", SOURCE, 437, name);
}

// Reads the wanted place for each tenth of the race. The file counts from 1.
// FUNCTION: SPEL 0x0040fe50
void ReadTargetPositions(int record, int argument)
{
    for (int i = 0; i < 10; i++)
        g_aiRecords[record].m_targetPositions[i] = get_ini_argument_value(argument + i) - 1;
}

// Reads the properties of each opponent for this stage and league, and how far apart the places may be.
// FUNCTION: SPEL 0x0040fe90
void ReadRacerSettings()
{
    std::string section;
    std::string level;
    std::string distance;
    char key[4];
    char line[256];
    char word[32];
    g_configFiles.Register("OPPONENT.INI", "AI Racer Settings");
    set_ini_filename(g_configFiles.Find("AI Racer Settings")->c_str());
    for (int racer = 0; racer < g_opponentCount; racer++)
    {
        sprintf(key, "%d", g_stage);
        section = FormatString(g_racerSection, racer, g_league);
        read_ini_string_setting(section.c_str(), key, line, sizeof(line) - 1);
        int count = get_ini_arguments_online(line, 0);
        for (int i = 0; i < count; i++)
        {
            get_ini_argument_string(i, word, sizeof(word) - 1);
            if (strcmp(word, "TARGETPOS") != 0)
                SetRacerParameter(racer, word);
            else
            {
                ReadTargetPositions(racer, i + 1);
                i += 10; // the places that it read
            }
        }
    }
    for (int i = 0; i < g_opponentCount; i++)
    {
        level = FormatString(g_levelSection, g_league);
        distance = FormatString(g_distanceKey, i, i + 1);
        g_racerDistances[i] = read_ini_value_setting(level.c_str(), distance.c_str());
        if (g_racerDistances[i] == 0)
            FatalError("(%s):%d Could not find maximum distance for positions %d-%d", SOURCE, 542, i, i + 1);
    }
    memset(g_pastPlaces, -1, sizeof(g_pastPlaces));
    Log("Ready loading track specific AI settings\n");
}

// FUNCTION: SPEL 0x00410250
void DriveRacer(int record)
{
    g_aiRecords[record].m_lanePreference = 0;
    int path = ChoosePath(record);
    DriveTo(record, path, g_waypoints[g_pathOptions[path].m_waypoint].m_position);
    DriveAiCar(record);
    g_aiRecords[record].m_stateTime += g_timing.GetUnk0x0c();
}

// Gets a car that is stuck free: it brakes, and steers in a random direction after 2 seconds.
// FUNCTION: SPEL 0x004102d0
void GetUnstuck(int record)
{
    int object = g_aiRecords[record].m_object;
    if (g_aiRecords[record].m_stateTime >= 2.0f)
    {
        g_aiRecords[record].m_unk0x8c = 0.0f;
        g_aiRecords[record].m_steer = (float)(50 - rand() % 100);
        g_aiRecords[record].m_unk0x60 = 0.0f;
        g_aiRecords[record].m_stateTime = -3.0f;
    }
    else
    {
        g_aiRecords[record].m_unk0x90 += g_timing.GetUnk0x0c() * 100.0f;
        if (g_aiRecords[record].m_unk0x90 > 100.0f)
            g_aiRecords[record].m_unk0x90 = 100.0f;
        if (g_objects[object].m_speed < 2.0f)
            g_aiRecords[record].m_unk0x60 += g_timing.GetUnk0x0c();
    }
    DriveAiCar(record);
}

// Drives to the lane of the player. The next one is the same for another state.
// FUNCTION: SPEL 0x004103c0
void IrritatePlayer(int record)
{
    g_aiRecords[record].m_target = g_playerObject;
    g_aiRecords[record].m_lanePreference = GetLaneTowardTarget(record);
    int path = ChoosePath(record);
    DriveTo(record, path, g_waypoints[g_pathOptions[path].m_waypoint].m_position);
    DriveAiCar(record);
    g_aiRecords[record].m_stateTime += g_timing.GetUnk0x0c();
}

// FUNCTION: SPEL 0x00410450
void AttackPlayer(int record)
{
    g_aiRecords[record].m_target = g_playerObject;
    g_aiRecords[record].m_lanePreference = GetLaneTowardTarget(record);
    int path = ChoosePath(record);
    DriveTo(record, path, g_waypoints[g_pathOptions[path].m_waypoint].m_position);
    DriveAiCar(record);
    g_aiRecords[record].m_stateTime += g_timing.GetUnk0x0c();
}

// How far beside its path a car drives that pushes: further to the lane next to it as time goes on.
// FUNCTION: SPEL 0x004104e0
Vector3 GetPushOffset(int record, int waypoint)
{
    Vector3 offset(0.0f, 0.0f, 0.0f);
    int next;
    if (g_aiRecords[record].m_state == 22)
        next = GetWaypointLink(waypoint, 6);
    else
        next = GetWaypointLink(waypoint, 7);
    if (next == -1)
        return offset;
    Vector3 position = g_waypoints[waypoint].m_position;
    Vector3 other = g_waypoints[next].m_position;
    Vector3 way = other - position;
    float part = g_aiRecords[record].m_unk0x58 * 0.4f;
    offset.x = way.x * part;
    offset.z = way.z * part;
    return offset;
}

// FUNCTION: SPEL 0x004105f0
void PushPlayer(int record)
{
    int path = ChoosePath(record);
    Vector3 position = g_waypoints[g_pathOptions[path].m_waypoint].m_position;
    position += GetPushOffset(record, g_pathOptions[path].m_waypoint);
    DriveTo(record, path, position);
    DriveAiCar(record);
    g_aiRecords[record].m_stateTime += g_timing.GetUnk0x0c();
    g_aiRecords[record].m_unk0x58 += g_timing.GetUnk0x0c();
}

// The object at a place in the race.
// FUNCTION: SPEL 0x004106c0
int GetObjectAtPosition(int position)
{
    if (position < 0 || position > g_opponentCount)
        FatalError("(%s):%d Illegal position given (%d)", SOURCE, 859, position);
    if (g_playerPosition == position)
        return g_playerObject;
    int i;
    for (i = 0; g_racers[i].m_position != position && i < g_opponentCount; i++)
        ;
    if (i == g_opponentCount)
        return g_playerObject;
    return g_aiRecords[i].m_object;
}

// Makes an opponent faster while it is behind the place that it has to have in this part of the race.
// FUNCTION: SPEL 0x00410740
void KeepTarget(int record)
{
    int object = g_aiRecords[record].m_object;
    float part = g_aiStates[g_objects[g_racers[record].m_object].m_ai].m_chunksDriven * 100 /
                 (g_lapCount * g_chunkCount) * 0.1f;
    if (part < 0.0f)
        part = 0.0f;
    else if (part > 9.0f)
        part = 9.0f;
    int wanted = g_aiRecords[record].m_targetPositions[(int)part];
    float half = part * 2;
    if (g_pastPlaces[record][(int)half] == -1)
        g_pastPlaces[record][(int)half] = g_racers[record].m_position;
    if (wanted == -1)
    {
        if (g_aiRecords[record].m_unk0x14 == 1)
            g_aiCarData[record].m_maxSpeed[1][5] -= g_speedUpFactor;
        g_aiRecords[record].m_unk0x14 = 0;
    }
    else if (wanted < g_racers[record].m_position)
    {
        if (g_aiRecords[record].m_unk0x14 != 1)
        {
            g_aiCarData[record].m_maxSpeed[1][5] += g_speedUpFactor;
            g_aiRecords[record].m_unk0x14 = 1;
        }
    }
    else if (wanted > g_racers[record].m_position)
    {
        if (g_aiRecords[record].m_unk0x14 != 2)
            g_aiRecords[record].m_unk0x14 = 2;
    }
    else
    {
        if (g_aiRecords[record].m_unk0x14 == 1)
        {
            if (g_racers[record].m_position == g_opponentCount)
                return;
            int next = GetObjectAtPosition(g_racers[record].m_position + 1);
            int difference = GetChunkDifference(g_objects[object].m_chunk, g_objects[next].m_chunk);
            if (fabs(difference) < 5)
                return;
            g_aiCarData[record].m_maxSpeed[1][5] -= g_speedUpFactor;
        }
        g_aiRecords[record].m_unk0x14 = 0;
    }
}

// Stands still before the start.
// FUNCTION: SPEL 0x00410930
void WaitForStart(int record)
{
    g_aiRecords[record].m_unk0x8c = 0.0f;
    g_aiRecords[record].m_unk0x90 = 0.0f;
    g_objects[g_aiRecords[record].m_object].m_speed = 0.0f;
    g_objects[g_aiRecords[record].m_object].m_sideSpeed = 0.0f;
    g_objects[g_aiRecords[record].m_object].m_turnSpeed = 0.0f;
    PutOnGround(g_aiRecords[record].m_object);
    PitchCar(g_aiRecords[record].m_object);
    RollCar(g_aiRecords[record].m_object);
}

// Called after a hit of an opponent or a police car. A hit with the player goes on the radio.
// FUNCTION: SPEL 0x004109d0
void HandleRacerCollision(int object, int other)
{
    int record = FindAiRecord(object);
    if (record == -1)
        FatalError("(%s):%d Racer/Cop Collision handler called for non-racer/cop object", SOURCE, 1082);
    int force = (int)g_hitForce;
    if (force > 35000)
        force = 35000;
    force = (int)(force / 350.0f);
    int value = (int)(force * 0.12f);
    if (value < 0)
        value = 0;
    else if (value > 12)
        value = 12;
    g_aiRecords[record].m_unk0x54 += value;
    if (other == g_playerObject)
        g_copRadio.Say(6, object);
}
