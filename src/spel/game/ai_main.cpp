// Cars that follow the waypoints. Original file: RED\Game\prog\ai_main.CPP. The names are ours.
// The start-up functions of this file (0x00406780) and of ai_new.cpp (0x00409e80) mark where its
// functions begin and end.
#include <iostream>

// GLOBAL: SPEL 0x0051580f
// _Ios_init

// GLOBAL: SPEL 0x0051580e
// _Wios_init

#include <stdlib.h>

#include "../dxdraw/initlib.h"
#include "../engine/d3dutils.h"
#include "../engine/ifc_main.h"
#include "../engine/math3d.h"
#include "../engine/object.h"
#include "../engine/rd_main.h"
#include "../engine/timing.h"
#include "../engine/waypoint.h"
#include "ai.h"
#include "ai_main.h"
#include "plr_car.h"
#include "settings.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\ai_main.CPP"

extern int g_trafficLight; // 0x004feaac: 0 red, 3 green, 2 amber

void FindLastTriggers(int object, int* speedTrigger, int* laneTrigger);
void ApplyTrigger(int ai, int side, int trigger);
int trigger_find_start_position(); // 0x004406d0

// The name of each array and of its type, for the messages. As macros, because the comparison does
// not read a definition with a text in it.
#define BEHAVIORS_NAMES "AI Behaviors", "t_ai_behavior"
#define STATES_NAMES "AI_States", "t_ai_state"

// GLOBAL: SPEL 0x00515810
T_ARRAY<t_ai_behavior> g_behaviorTable(BEHAVIORS_NAMES);

// GLOBAL: SPEL 0x005157c8
T_ARRAY<t_ai_state> g_aiStates(STATES_NAMES);

// The chunk with the finish, -1 while it is unknown.
// GLOBAL: SPEL 0x004f1250
int g_startPosition = -1;

// How often FindLastTriggers found no lane trigger, for its message.
// GLOBAL: SPEL 0x00515858
int g_missingLaneTriggers = 0;

// The names of bh_top_speed, bh_brake_speed and ai_chosen_speed are in the messages.
inline float bh_top_speed(int behavior)
{
    return g_behaviorTable[behavior].m_topSpeed;
}

inline float bh_brake_speed(int behavior)
{
    return g_behaviorTable[behavior].m_brakeSpeed;
}

inline float bh_deceleration(int behavior)
{
    return g_behaviorTable[behavior].m_deceleration;
}

// The outer brackets are needed: without them InitAiStates does not match.
inline float ToSteering(float value)
{
    return ((value * PI) / g_sineScale);
}

inline float ai_chosen_speed(int ai)
{
    return g_aiStates[ai].m_chosenSpeed;
}

inline float GetMaxSpeed(int ai)
{
    return g_aiStates[ai].m_maxSpeed;
}

inline float GetWaypointTime(int ai)
{
    return g_aiStates[ai].m_waypointTime;
}

// Makes the array of the cars, with room for count, and that of the behaviors. With difficulty 0 the
// behaviors 8 to 13 are slower. What the numbers of the behaviors stand for is not known yet.
// FUNCTION: SPEL 0x004070a0
void InitAiStates(int count)
{
    float factor9 = 0.98f;
    float factor8 = 0.96f;
    float factor10 = 0.94f;
    float factor11 = 0.92f;
    float factor12 = 0.9f;
    float factor13 = 0.88f;
    if (!g_unk0x0054cbc6)
    {
        factor9 -= 0.02f;
        factor8 -= 0.05f;
        factor10 -= 0.07f;
        factor11 -= 0.09f;
        factor12 -= 0.12f;
        factor13 -= 0.14f;
    }
    g_aiStates.Allocate(count);
    g_behaviorTable.AllocateUsed(BEHAVIOR_COUNT);

    g_behaviorTable[0].m_waypointCount = 6;
    g_behaviorTable[0].m_range = 2.0f;
    g_behaviorTable[0].m_brakeSpeed = 45.0f;
    g_behaviorTable[0].m_steering = ToSteering(4320.0f);
    g_behaviorTable[0].m_acceleration = 2.0f;
    g_behaviorTable[0].m_topSpeed = 50.0f;
    g_behaviorTable[0].m_deceleration = 12.5f;
    g_behaviorTable[0].m_unk0x1c = 200.0f;
    g_behaviorTable[0].m_unk0x20 = 200.0f;
    g_behaviorTable[0].m_unk0x24 = 300.0f;
    g_behaviorTable[0].m_unk0x28 = 2.0f;

    g_behaviorTable[1].m_waypointCount = 5;
    g_behaviorTable[1].m_range = 2.0f;
    g_behaviorTable[1].m_brakeSpeed = 15.0f;
    g_behaviorTable[1].m_steering = ToSteering(3600.0f);
    g_behaviorTable[1].m_acceleration = 3.75f;
    g_behaviorTable[1].m_topSpeed = 25.0f;
    g_behaviorTable[1].m_deceleration = 14.0f;
    g_behaviorTable[1].m_unk0x1c = 200.0f;
    g_behaviorTable[1].m_unk0x20 = 200.0f;
    g_behaviorTable[1].m_unk0x24 = 300.0f;
    g_behaviorTable[1].m_unk0x28 = 2.0f;

    g_behaviorTable[2].m_waypointCount = 8;
    g_behaviorTable[2].m_range = 1.0f;
    g_behaviorTable[2].m_brakeSpeed = 11.5f;
    g_behaviorTable[2].m_steering = ToSteering(1920.0f);
    g_behaviorTable[2].m_acceleration = 2.55f;
    g_behaviorTable[2].m_topSpeed = 25.0f;
    g_behaviorTable[2].m_deceleration = 13.0f;
    g_behaviorTable[2].m_unk0x1c = 200.0f;
    g_behaviorTable[2].m_unk0x20 = 200.0f;
    g_behaviorTable[2].m_unk0x24 = 300.0f;
    g_behaviorTable[2].m_unk0x28 = 2.0f;

    g_behaviorTable[3].m_waypointCount = 4;
    g_behaviorTable[3].m_range = 1.2f;
    g_behaviorTable[3].m_brakeSpeed = 21.0f;
    g_behaviorTable[3].m_steering = ToSteering(2640.0f);
    g_behaviorTable[3].m_acceleration = 3.9f;
    g_behaviorTable[3].m_topSpeed = 25.0f;
    g_behaviorTable[3].m_deceleration = 14.5f;
    g_behaviorTable[3].m_unk0x1c = 200.0f;
    g_behaviorTable[3].m_unk0x20 = 200.0f;
    g_behaviorTable[3].m_unk0x24 = 300.0f;
    g_behaviorTable[3].m_unk0x28 = 2.0f;

    g_behaviorTable[4].m_waypointCount = 4;
    g_behaviorTable[4].m_range = 1.3f;
    g_behaviorTable[4].m_brakeSpeed = 25.0f;
    g_behaviorTable[4].m_steering = ToSteering(2400.0f);
    g_behaviorTable[4].m_acceleration = 4.8f;
    g_behaviorTable[4].m_topSpeed = 25.0f;
    g_behaviorTable[4].m_deceleration = 15.8f;
    g_behaviorTable[4].m_unk0x1c = 200.0f;
    g_behaviorTable[4].m_unk0x20 = 200.0f;
    g_behaviorTable[4].m_unk0x24 = 300.0f;
    g_behaviorTable[4].m_unk0x28 = 2.0f;

    g_behaviorTable[5].m_waypointCount = 5;
    g_behaviorTable[5].m_range = 1.25f;
    g_behaviorTable[5].m_brakeSpeed = 32.0f;
    g_behaviorTable[5].m_steering = ToSteering(3840.0f);
    g_behaviorTable[5].m_acceleration = 9.0f;
    g_behaviorTable[5].m_topSpeed = 40.0f;
    g_behaviorTable[5].m_deceleration = 14.0f;
    g_behaviorTable[5].m_unk0x1c = 200.0f;
    g_behaviorTable[5].m_unk0x20 = 200.0f;
    g_behaviorTable[5].m_unk0x24 = 400.0f;
    g_behaviorTable[5].m_unk0x28 = 2.0f;

    g_behaviorTable[6].m_waypointCount = 4;
    g_behaviorTable[6].m_range = 1.25f;
    g_behaviorTable[6].m_brakeSpeed = 32.0f;
    g_behaviorTable[6].m_steering = ToSteering(3240.0f);
    g_behaviorTable[6].m_acceleration = 6.3f;
    g_behaviorTable[6].m_topSpeed = 40.0f;
    g_behaviorTable[6].m_deceleration = 16.2f;
    g_behaviorTable[6].m_unk0x1c = 125.0f;
    g_behaviorTable[6].m_unk0x20 = 100.0f;
    g_behaviorTable[6].m_unk0x24 = 150.0f;
    g_behaviorTable[6].m_unk0x28 = 2.0f;

    g_behaviorTable[14].m_waypointCount = 6;
    g_behaviorTable[14].m_range = 1.23f;
    g_behaviorTable[14].m_brakeSpeed = 58.0f;
    g_behaviorTable[14].m_steering = ToSteering(4440.0f);
    g_behaviorTable[14].m_acceleration = 12.0f;
    g_behaviorTable[14].m_topSpeed = 70.0f;
    g_behaviorTable[14].m_deceleration = 18.0f;
    g_behaviorTable[14].m_unk0x1c = 115.0f;
    g_behaviorTable[14].m_unk0x20 = 70.0f;
    g_behaviorTable[14].m_unk0x24 = 80.0f;
    g_behaviorTable[14].m_unk0x28 = 2.0f;

    g_behaviorTable[15].m_waypointCount = 4;
    g_behaviorTable[15].m_range = 1.2f;
    g_behaviorTable[15].m_brakeSpeed = 19.0f;
    g_behaviorTable[15].m_steering = ToSteering(3600.0f);
    g_behaviorTable[15].m_acceleration = 3.5f;
    g_behaviorTable[15].m_topSpeed = 24.0f;
    g_behaviorTable[15].m_deceleration = 15.0f;
    g_behaviorTable[15].m_unk0x1c = 200.0f;
    g_behaviorTable[15].m_unk0x20 = 100.0f;
    g_behaviorTable[15].m_unk0x24 = 120.0f;
    g_behaviorTable[15].m_unk0x28 = 2.0f;

    g_behaviorTable[7].m_waypointCount = 7;
    g_behaviorTable[7].m_range = 1.25f;
    g_behaviorTable[7].m_brakeSpeed = 33.0f;
    g_behaviorTable[7].m_steering = ToSteering(4200.0f);
    g_behaviorTable[7].m_acceleration = 2.5f;
    g_behaviorTable[7].m_topSpeed = 37.0f;
    g_behaviorTable[7].m_deceleration = 15.0f;
    g_behaviorTable[7].m_unk0x1c = 80.0f;
    g_behaviorTable[7].m_unk0x20 = 75.0f;
    g_behaviorTable[7].m_unk0x24 = 85.0f;
    g_behaviorTable[7].m_unk0x28 = 2.0f;

    g_behaviorTable[8].m_waypointCount = 7;
    g_behaviorTable[8].m_range = 1.25f;
    g_behaviorTable[8].m_brakeSpeed = 47.0f * factor8;
    g_behaviorTable[8].m_steering = ToSteering(4200.0f);
    g_behaviorTable[8].m_acceleration = 4.1f * factor8;
    g_behaviorTable[8].m_topSpeed = 52.0f * factor8;
    g_behaviorTable[8].m_deceleration = 14.8f;
    g_behaviorTable[8].m_unk0x1c = 80.0f;
    g_behaviorTable[8].m_unk0x20 = 75.0f;
    g_behaviorTable[8].m_unk0x24 = 85.0f;
    g_behaviorTable[8].m_unk0x28 = 2.0f;

    g_behaviorTable[9].m_waypointCount = 7;
    g_behaviorTable[9].m_range = 1.25f;
    g_behaviorTable[9].m_brakeSpeed = 49.0f * factor9;
    g_behaviorTable[9].m_steering = ToSteering(4200.0f);
    g_behaviorTable[9].m_acceleration = 4.7f * factor9;
    g_behaviorTable[9].m_topSpeed = 55.0f * factor9;
    g_behaviorTable[9].m_deceleration = 14.8f;
    g_behaviorTable[9].m_unk0x1c = 80.0f;
    g_behaviorTable[9].m_unk0x20 = 75.0f;
    g_behaviorTable[9].m_unk0x24 = 85.0f;
    g_behaviorTable[9].m_unk0x28 = 2.0f;

    g_behaviorTable[10].m_waypointCount = 7;
    g_behaviorTable[10].m_range = 1.25f;
    g_behaviorTable[10].m_brakeSpeed = 62.0f * factor10;
    g_behaviorTable[10].m_steering = ToSteering(4200.0f);
    g_behaviorTable[10].m_acceleration = 7.5f * factor10;
    g_behaviorTable[10].m_topSpeed = 68.0f * factor10;
    g_behaviorTable[10].m_deceleration = 14.8f;
    g_behaviorTable[10].m_unk0x1c = 80.0f;
    g_behaviorTable[10].m_unk0x20 = 75.0f;
    g_behaviorTable[10].m_unk0x24 = 85.0f;
    g_behaviorTable[10].m_unk0x28 = 2.0f;

    g_behaviorTable[11].m_waypointCount = 7;
    g_behaviorTable[11].m_range = 1.25f;
    g_behaviorTable[11].m_brakeSpeed = 72.0f * factor11;
    g_behaviorTable[11].m_steering = ToSteering(4224.0f);
    g_behaviorTable[11].m_acceleration = 9.5f * factor11;
    g_behaviorTable[11].m_topSpeed = 80.0f * factor11;
    g_behaviorTable[11].m_deceleration = 14.8f;
    g_behaviorTable[11].m_unk0x1c = 80.0f;
    g_behaviorTable[11].m_unk0x20 = 75.0f;
    g_behaviorTable[11].m_unk0x24 = 85.0f;
    g_behaviorTable[11].m_unk0x28 = 2.0f;

    g_behaviorTable[12].m_waypointCount = 7;
    g_behaviorTable[12].m_range = 1.25f;
    g_behaviorTable[12].m_brakeSpeed = 80.0f * factor12;
    g_behaviorTable[12].m_steering = ToSteering(4272.0f);
    g_behaviorTable[12].m_acceleration = 9.0f * factor12;
    g_behaviorTable[12].m_topSpeed = 90.0f * factor12;
    g_behaviorTable[12].m_deceleration = 14.8f;
    g_behaviorTable[12].m_unk0x1c = 80.0f;
    g_behaviorTable[12].m_unk0x20 = 75.0f;
    g_behaviorTable[12].m_unk0x24 = 85.0f;
    g_behaviorTable[12].m_unk0x28 = 2.0f;

    g_behaviorTable[13].m_waypointCount = 7;
    g_behaviorTable[13].m_range = 1.25f;
    g_behaviorTable[13].m_brakeSpeed = 90.0f * factor13;
    g_behaviorTable[13].m_steering = ToSteering(4320.0f);
    g_behaviorTable[13].m_acceleration = 10.5f * factor13;
    g_behaviorTable[13].m_topSpeed = 100.0f * factor13;
    g_behaviorTable[13].m_deceleration = 14.8f;
    g_behaviorTable[13].m_unk0x1c = 80.0f;
    g_behaviorTable[13].m_unk0x20 = 75.0f;
    g_behaviorTable[13].m_unk0x24 = 85.0f;
    g_behaviorTable[13].m_unk0x28 = 2.0f;
}

// Lets a car follow the waypoints from here on.
// FUNCTION: SPEL 0x00407d00
void AddAi(int object, int behavior, int waypoint, int lane)
{
    if (g_startPosition == -1)
        g_startPosition = trigger_find_start_position();
    int ai = g_aiStates.New();
    g_aiStates[ai].m_unk0x5c = 1.0f;
    int speedTrigger = 8;
    int laneTrigger;
    if (g_objects[object].m_isOpposite != 1 && g_objects[object].m_isOpposite != 0)
        FatalError("%s(%d): obj_side(%d) = %d is illegal!.\n", SOURCE, 630, object, g_objects[object].m_isOpposite);
    if (g_objects[object].m_isOpposite == 1)
        laneTrigger = 18;
    if (g_objects[object].m_isOpposite == 0)
        laneTrigger = 40;
    Log("Adding ai to object %d, at waypoint %d. AI-INDEX = %d, behavior = %d\n", object, waypoint, ai, behavior);
    g_aiStates[ai].m_behavior = behavior;
    g_aiStates[ai].m_waypoint = waypoint;
    g_aiStates[ai].m_previousWaypoint = waypoint;
    if (behavior == 0)
        g_aiStates[ai].m_maxSpeed = 0.0f;
    else
        g_aiStates[ai].m_maxSpeed = 500.0f;
    g_aiStates[ai].m_unk0x20 = 15;
    Log("bh_top_speed(p_behavior) = %f.\n", bh_top_speed(behavior));
    g_aiStates[ai].m_chosenSpeed = bh_top_speed(behavior);
    Log("ai_chosen_speed(l_ai) = %f.\n", ai_chosen_speed(ai));
    g_aiStates[ai].m_chosenLane = lane;
    g_aiStates[ai].m_unk0x10 = 10;
    g_aiStates[ai].m_unk0x08 = 0;
    g_aiStates[ai].m_waypointTime = 0.0f;
    g_aiStates[ai].m_hasCollided = 0;
    g_aiStates[ai].m_collisionTime = 0.0f;
    g_aiStates[ai].m_unk0x34 = 0;
    g_aiStates[ai].m_unk0x38 = 1;
    g_aiStates[ai].m_unk0x40 = 0;
    g_aiStates[ai].m_laneCount = 2;
    g_objects[object].m_ai = ai;
    g_objects[object].m_unk0x5c = 1;
    if (behavior >= 2 && behavior <= 5)
    {
        FindLastTriggers(object, &speedTrigger, &laneTrigger);
        ApplyTrigger(ai, g_objects[object].m_isOpposite, speedTrigger);
        ApplyTrigger(ai, g_objects[object].m_isOpposite, laneTrigger);
        g_aiStates[ai].m_unk0x5c = (rand() / 32767.0f) * 0.2f + 0.9f;
    }
    if (behavior == 14)
        g_aiStates[ai].m_maxSpeed = 0.0f;
    else
        g_aiStates[ai].m_unk0x44 = -1;
    g_aiStates[ai].m_unk0x48 = g_objects[object].m_sample;
    g_aiStates[ai].m_unk0x4c = 1;
    g_aiStates[ai].m_unk0x50 = 0.0f;
    g_aiStates[ai].m_unk0x54 = 0;
    g_aiStates[ai].m_collisionCount = 0;
    g_aiStates[ai].m_chunksDriven = GetChunkDifference(g_objects[object].m_chunk, g_objects[g_playerObject].m_chunk);
    g_aiStates[ai].m_chunk = g_objects[object].m_chunk;
    g_aiStates[ai].m_unk0x68 = 0;
}

// Gives a car another lane and the speed and the lanes that belong to the place where it is.
// FUNCTION: SPEL 0x004080c0
void SetChosenLane(int object, int lane)
{
    int speedTrigger = 8;
    int laneTrigger;
    if (g_objects[object].m_isOpposite != 1 && g_objects[object].m_isOpposite != 0)
        FatalError("%s(%d): obj_side(%d) = %d is illegal!.\n", SOURCE, 743, object, g_objects[object].m_isOpposite);
    if (g_objects[object].m_isOpposite == 1)
        laneTrigger = 18;
    if (g_objects[object].m_isOpposite == 0)
        laneTrigger = 40;
    int ai = g_objects[object].m_ai;
    int behavior = g_aiStates[ai].m_behavior;
    g_aiStates[ai].m_chosenLane = lane;
    if (g_aiStates[ai].m_behavior == 0)
        g_aiStates[ai].m_maxSpeed = 0.0f;
    else
        g_aiStates[ai].m_maxSpeed = bh_top_speed(behavior);
    g_objects[object].m_unk0x5c = 1;
    if (behavior >= 2 && behavior <= 5)
    {
        Log("my fault\n");
        FindLastTriggers(object, &speedTrigger, &laneTrigger);
        ApplyTrigger(ai, g_objects[object].m_isOpposite, speedTrigger);
        ApplyTrigger(ai, g_objects[object].m_isOpposite, laneTrigger);
    }
}

// To the lane on the right. Returns 0 when there is none. The original sets m_previousWaypoint to
// the value that it has already.
// FUNCTION: SPEL 0x004081f0
int ChangeLaneRight(int ai)
{
    int waypoint = g_aiStates[ai].m_waypoint;
    int behind = g_waypoints[waypoint].m_behind;
    if (behind != -1)
    {
        int next = g_waypoints[behind].m_unk0x18;
        if (next != -1 && waypoint != next)
        {
            if (g_aiStates[ai].m_previousWaypoint == waypoint)
                g_aiStates[ai].m_previousWaypoint = waypoint;
            g_aiStates[ai].m_waypoint = next;
            g_aiStates[ai].m_waypointTime = 0.0f;
            return 1;
        }
    }
    return 0;
}

// The same for the left.
// FUNCTION: SPEL 0x00408270
int ChangeLaneLeft(int ai)
{
    int waypoint = g_aiStates[ai].m_waypoint;
    int behind = g_waypoints[waypoint].m_behind;
    if (behind != -1)
    {
        int next = g_waypoints[behind].m_unk0x1c;
        if (next != -1 && waypoint != next)
        {
            if (g_aiStates[ai].m_previousWaypoint == waypoint)
                g_aiStates[ai].m_previousWaypoint = waypoint;
            g_aiStates[ai].m_waypoint = next;
            g_aiStates[ai].m_waypointTime = 0.0f;
            return 1;
        }
    }
    return 0;
}

// Whether a car is so close to its waypoint that it can go on to the next one.
// FUNCTION: SPEL 0x004082f0
int check_for_new_target_waypoint(float range, int waypoint, const Vector3& position, float interval)
{
    Log("START --> check_for_new_target_waypoint()\n");
    Log("p_range = %f, p_next_wp = %d, p_interval = %f.\n", range, waypoint, interval);
    Vector3 target = g_waypoints[waypoint].m_position;
    Vector3 difference = target - position;
    float delta = 128.0f - interval;
    Log("l_delta = %f.\n", delta);
    if (delta < 0.0f)
        delta *= -1.0f;
    Log("l_delta = %f.\n", delta);
    if (delta > 8.0f)
        delta = 8.0f;
    Log("l_delta = %f.\n", delta);
    float factor = ((8.0f - delta) * 0.125f) * 0.5f + 1.0f;
    Log("l_factor = %f.\n", factor);
    range *= factor;
    Log("p_range = %f.\n", range);
    if (Magnitude(difference) < range * interval)
    {
        Log("Switching to next waypoint.\n");
        return 1;
    }
    Log("FINISH -> check_for_new_target_waypoint()\n");
    return 0;
}

// The turn that a car makes towards a waypoint.
// FUNCTION: SPEL 0x004084a0
float GetSteering(int object, int waypoint, int ai)
{
    int behavior = g_aiStates[ai].m_behavior;
    int type = g_objects[object].m_type;
    Vector3 target = g_waypoints[waypoint].m_position;
    Vector3 position = g_objectTypes[type].m_position;
    Vector3 way = target - position;
    Vector3 front = GetAxisZ(g_objectTypes[type].m_matrix);
    Vector3 wayDirection = way / Magnitude(way);
    Vector3 frontDirection = front / Magnitude(front);
    float cross = wayDirection.z * frontDirection.x - frontDirection.z * wayDirection.x;
    cross *= g_behaviorTable[behavior].m_steering;
    return cross;
}

// The speed of turning that points a car at a position in one frame.
// FUNCTION: SPEL 0x004085f0
float GetTurnSpeedTo(int object, const Vector3& point)
{
    int type = g_objects[object].m_type;
    Vector3 position = g_objectTypes[type].m_position;
    Vector3 way = point - position;
    Vector3 front = GetAxisZ(g_objectTypes[type].m_matrix);
    Vector3 wayDirection = way / Magnitude(way);
    Vector3 frontDirection = front / Magnitude(front);
    float angle = (float)asin(wayDirection.z * frontDirection.x - frontDirection.z * wayDirection.x);
    return angle / g_timing.GetUnk0x0c();
}

// The change of speed for a car on its way to a waypoint: slower for a turn, and never above the speed
// that is allowed. The name is in the messages.
// FUNCTION: SPEL 0x00408710
float calc_speed(int waypoint, int ai, int object)
{
    Log("\nSTART --> calc_speed()\n");
    Log("p_object = %d, p_target_wp = %d, p_ai_index = %d.\n", object, waypoint, ai);
    float current = g_objects[object].m_speed;
    Log("l_current_speed = %f.\n", current);
    int type = g_objects[object].m_type;
    Log("object3d index = %d.\n", type);
    int behavior = g_aiStates[ai].m_behavior;
    Log("behavior index = %d.\n", behavior);
    Vector3 target = g_waypoints[waypoint].m_position;
    Vector3 offset = target - g_objectTypes[type].m_position;
    Vector3 way = Normalize(offset);
    Vector3 direction = Normalize(GetAxisZ(g_objectTypes[type].m_matrix));
    float cross = direction.x * way.z - direction.z * way.x;
    Log("cross product = %f.\n", cross);
    if (cross < 0.0f)
        cross *= -1.0f;
    Log("absolute cross product = %f.\n", cross);
    Log("Calculating desired speed:\n\tai_chosen_speed    = %f\n\tbh_brake_speed     = %f\n"
        "\tbh_preferred_speed = %f\n",
        ai_chosen_speed(ai), bh_brake_speed(behavior), bh_top_speed(behavior));
    float desired =
        ai_chosen_speed(ai) - ai_chosen_speed(ai) * bh_brake_speed(behavior) * cross / bh_top_speed(behavior);
    Log("desired speed = %f.\n", desired);
    if (GetMaxSpeed(ai) < desired)
        desired = GetMaxSpeed(ai);
    Log("After clipping against ai_max_speed_allowed -> l_desired_speed = %f.\n", desired);
    float speed;
    if (desired != current)
    {
        Log("Not equal to l_current_speed.\n");
        if (desired > current)
        {
            Log("Accelerating, acceleration = %f.\n", g_behaviorTable[behavior].m_acceleration);
            float time = g_timing.GetUnk0x0c();
            speed = current + time * g_behaviorTable[behavior].m_acceleration;
            Log("new speed = %f.\n", speed);
            Log("Checking against top speed %f.\n", bh_top_speed(behavior));
            if (speed > bh_top_speed(behavior) * g_aiStates[ai].m_unk0x5c)
            {
                Log("Setting speed to top-speed.\n");
                speed = bh_top_speed(behavior) * g_aiStates[ai].m_unk0x5c;
            }
        }
        else if (current > 0.0f)
        {
            Log("Braking, deceleration = %f.\n", g_behaviorTable[behavior].m_deceleration);
            float time = g_timing.GetUnk0x0c();
            speed = current - time * g_behaviorTable[behavior].m_deceleration;
            if (speed < 0.0f)
            {
                Log("Speed set to zero.\n");
                speed = 0.0f;
            }
        }
        else
            speed = desired;
    }
    else
        speed = desired;
    Log("l_new_speed = %f, l_current_speed = %f.\nReturn-value = %f.\n", speed, current, speed - current);
    Log("FINISH -> calc_speed()\n");
    return speed - current;
}

// The waypoint after this one. Where the road divides, the time of the frame in whole seconds decides, and
// that is nearly always 0. It never changes the lane.
// FUNCTION: SPEL 0x00408b60
int GetNextWaypoint(int waypoint, int* laneModifier)
{
    int time = (int)g_timing.GetUnk0x0c();
    Waypoint& current = g_waypoints[waypoint];
    if (current.m_unk0x14 != -1)
        return current.m_unk0x14;
    if (time % 2)
    {
        if (current.m_unk0x18 != -1)
            return current.m_unk0x18;
        if (current.m_unk0x1c != -1)
            return current.m_unk0x1c;
        return waypoint;
    }
    if (current.m_unk0x1c != -1)
        return current.m_unk0x1c;
    if (current.m_unk0x18 == -1)
        return waypoint;
    return current.m_unk0x18;
}

// The waypoint that lies this many further.
// FUNCTION: SPEL 0x00408bd0
int GetWaypointAhead(int waypoint, int count, int* laneModifier)
{
    int next = waypoint;
    for (int i = 0; i < count; i++)
        next = GetNextWaypoint(next, laneModifier);
    return next;
}

// Where a car drives to. It goes from one waypoint to the next in two seconds.
// FUNCTION: SPEL 0x00408c00
Vector3 calc_target_pos(int ai)
{
    Log("calc_target_pos() START\n");
    int waypoint = g_aiStates[ai].m_waypoint;
    int previous = g_aiStates[ai].m_previousWaypoint;
    if (waypoint == previous)
    {
        Log("No switch.\n");
        return g_waypoints[waypoint].m_position;
    }
    g_aiStates[ai].m_waypointTime += g_timing.GetUnk0x0c();
    Log("Timer value = %f.\n", GetWaypointTime(ai));
    if (GetWaypointTime(ai) > 2.0f)
    {
        g_aiStates[ai].m_previousWaypoint = waypoint;
        g_aiStates[ai].m_waypointTime = 0.0f;
        return g_waypoints[waypoint].m_position;
    }
    Vector3 to = g_waypoints[waypoint].m_position;
    Vector3 from = g_waypoints[previous].m_position;
    float part = GetWaypointTime(ai) * 0.5f;
    part *= 0.75f;
    part += 0.25f;
    return (to - from) * part + from;
}

// The distance between two waypoints.
// FUNCTION: SPEL 0x00408da0
float GetWaypointDistance(int a, int b)
{
    Vector3 to = g_waypoints[b].m_position;
    Vector3 from = g_waypoints[a].m_position;
    return Magnitude(from - to);
}

// Whether a move went forward along the road, also across the start line.
// FUNCTION: SPEL 0x00408e30
int IsMovedForward(int from, int to)
{
    int count = g_chunkOrderCount;
    if (from > to && from - to < count / 2)
        return 1;
    if (from < to && to - from > count / 2)
        return 1;
    return 0;
}

// Lets a car that follows the waypoints drive on: its speed, its turn and the next waypoint. The name is
// in the messages.
// FUNCTION: SPEL 0x00408e80
int handle_basic_ai(int object)
{
    Log("\nSTART --> handle_basic_ai()\n");
    Log("Object index = %d.\n", object);
    int chunk = g_objects[object].m_chunk;
    int ai = g_objects[object].m_ai;
    int behavior = g_aiStates[ai].m_behavior;
    Log("AI - index = %d.\n", ai);
    if (chunk != g_aiStates[ai].m_chunk)
    {
        if (IsMovedForward(chunk, g_aiStates[ai].m_chunk) == 1)
            g_aiStates[ai].m_chunksDriven += ChunkDistance(chunk, g_aiStates[ai].m_chunk);
        else
            g_aiStates[ai].m_chunksDriven -= ChunkDistance(chunk, g_aiStates[ai].m_chunk);
    }
    g_aiStates[ai].m_chunk = chunk;
    if (g_chunks[chunk].m_triggers[0] == 44 || g_chunks[chunk].m_triggers[1] == 44)
    {
        Log("Chunk %d, EINDE_WEG trigger, turning off object %d.\n", chunk, object);
        g_objects[object].m_unk0x58 = 0;
        return 1;
    }
    if (!g_objects[object].m_unk0x58)
        FatalError("SANITY CHECK ENTERING handle_basic_ai()\n\tCar (object %d) is off.\n", object);
    if (!g_objects[object].m_unk0x50 && (behavior < 7 || behavior > 13))
        FatalError("SANITY CHECK ENTERING handle_basic_ai()\n\tCar (object %d) is invisible.\n\tai = %d. "
                   "behavior = %d.\n\tvisible = %d. on = %d.\n",
                   object, ai, behavior, g_objects[object].m_unk0x50, g_objects[object].m_unk0x58);
    int waypoint = g_aiStates[ai].m_waypoint;
    Log("Current waypoint (ai) = %d.\n", waypoint);
    int next = GetNextWaypoint(waypoint, 0);
    Log("Next waypoint = %d.\n", next);
    int laneModifier = 0;
    int target = GetWaypointAhead(waypoint, g_behaviorTable[behavior].m_waypointCount, &laneModifier);
    // \x23 is a #: tools/lint.sh does not allow two of them next to each other.
    Log("#\x23#\nai_chosen_lane(l_ai_index) = %d, l_lane_modifier = %d.\n#\x23#\n", g_aiStates[ai].m_chosenLane,
        laneModifier);
    g_aiStates[ai].m_chosenLane += laneModifier;
    Log("Target waypoint = %d.\n", target);
    if (next != -1 && target != -1)
    {
        if (bh_top_speed(behavior) * 4.0f < g_objects[object].m_speed)
            g_objects[object].m_speed = bh_top_speed(behavior);
        g_objects[object].m_sideSpeed = 0.0f;
        g_objects[object].m_unk0xb4 = 0.0f;
        float change = calc_speed(target, ai, object);
        g_objects[object].m_speed += change;
        if (bh_top_speed(behavior) * 4.0f < g_objects[object].m_speed)
            g_objects[object].m_speed = bh_top_speed(behavior);
        Object& car = g_objects[object];
        car.m_turnSpeed = GetSteering(object, next, ai);
        if (g_objects[object].m_speed < 1.5f || (object == g_playerObject && g_gameState == 7))
            g_objects[object].m_turnSpeed = 0.0f;
        float distance = GetWaypointDistance(g_aiStates[ai].m_waypoint, next);
        // The brackets around m_range are needed for the match, and so is car above.
        if (check_for_new_target_waypoint((g_behaviorTable[behavior].m_range), next,
                                          g_objectTypes[g_objects[object].m_type].m_position, distance) == 1)
        {
            g_aiStates[ai].m_waypoint = next;
            g_aiStates[ai].m_previousWaypoint = GetNextWaypoint(g_aiStates[ai].m_previousWaypoint, 0);
        }
    }
    else
    {
        Log("End of road: quiting\n");
        Log("Braking, deceleration = %f.\n", g_behaviorTable[behavior].m_deceleration);
        g_objects[object].m_sideSpeed = 0.0f;
        g_objects[object].m_unk0xb4 = 0.0f;
        g_objects[object].m_speed -= bh_deceleration(behavior);
        if (g_objects[object].m_speed < 0.0f)
        {
            Log("Speed set to zero.\n");
            g_objects[object].m_speed = 0.0f;
        }
    }
    Log("FINISH -> handle_basic_ai()\n");
    return 1;
}

// Does what a trigger on the road says: a speed limit, a red light, or the number of lanes
// on the car's side.
// FUNCTION: SPEL 0x00409300
void ApplyTrigger(int ai, int side, int trigger)
{
    switch (trigger)
    {
    case 4:
        g_aiStates[ai].m_maxSpeed = 16.67f;
        break;
    case 5:
        g_aiStates[ai].m_maxSpeed = 22.22f;
        break;
    case 6:
        g_aiStates[ai].m_maxSpeed = 33.33f;
        break;
    case 8:
        g_aiStates[ai].m_maxSpeed = 500.0f;
        break;
    case 10:
        if (g_trafficLight == 0)
        {
            g_aiStates[ai].m_maxSpeed = 0.0f;
            g_aiStates[ai].m_unk0x08 = 1;
        }
        break;
    }
    if (side == 1)
    {
        switch (trigger)
        {
        case 18:
            Log("\n1-baans\n");
            g_aiStates[ai].m_laneCount = 1;
            break;
        case 19:
            Log("\n2-baans\n");
            g_aiStates[ai].m_laneCount = 2;
            break;
        case 20:
            Log("\n3-baans\n");
            g_aiStates[ai].m_laneCount = 3;
            break;
        case 21:
            Log("\n4-baans\n");
            g_aiStates[ai].m_laneCount = 4;
            break;
        }
    }
    else if (side == 0)
    {
        switch (trigger)
        {
        case 40:
            Log("\n1-baans\n");
            g_aiStates[ai].m_laneCount = 1;
            break;
        case 41:
            Log("\n2-baans\n");
            g_aiStates[ai].m_laneCount = 2;
            break;
        case 42:
            Log("\n3-baans\n");
            g_aiStates[ai].m_laneCount = 3;
            break;
        case 43:
            Log("\n4-baans\n");
            g_aiStates[ai].m_laneCount = 4;
            break;
        }
    }
}

// Like the second half of ApplyTrigger, but it never raises the number of lanes. Nothing that was found calls
// this one or the next.
// FUNCTION: SPEL 0x00409530
void LimitLanes(int ai, int side, int trigger)
{
    if (side == 1)
    {
        switch (trigger)
        {
        case 18:
            Log("\n1-baans\n");
            if (g_aiStates[ai].m_laneCount > 1)
                g_aiStates[ai].m_laneCount = 1;
            break;
        case 19:
            Log("\n2-baans\n");
            if (g_aiStates[ai].m_laneCount > 2)
                g_aiStates[ai].m_laneCount = 2;
            break;
        case 20:
            Log("\n3-baans\n");
            if (g_aiStates[ai].m_laneCount > 3)
                g_aiStates[ai].m_laneCount = 3;
            break;
        case 21:
            Log("\n4-baans\n");
            if (g_aiStates[ai].m_laneCount > 4)
                g_aiStates[ai].m_laneCount = 4;
            break;
        }
    }
    else if (side == 0)
    {
        switch (trigger)
        {
        case 40:
            Log("\n1-baans\n");
            if (g_aiStates[ai].m_laneCount > 1)
                g_aiStates[ai].m_laneCount = 1;
            break;
        case 41:
            Log("\n2-baans\n");
            if (g_aiStates[ai].m_laneCount > 2)
                g_aiStates[ai].m_laneCount = 2;
            break;
        case 42:
            Log("\n3-baans\n");
            if (g_aiStates[ai].m_laneCount > 3)
                g_aiStates[ai].m_laneCount = 3;
            break;
        case 43:
            Log("\n4-baans\n");
            if (g_aiStates[ai].m_laneCount > 4)
                g_aiStates[ai].m_laneCount = 4;
            break;
        }
    }
}

// Applies the triggers of the car's chunk and of its waypoint. GetMaxSpeed gives the order of instructions of the original.
// FUNCTION: SPEL 0x004096b0
void ApplyTriggers(int object)
{
    int ai = g_objects[object].m_ai;
    ApplyTrigger(ai, g_objects[object].m_isOpposite, g_chunks[g_objects[object].m_chunk].m_triggers[0]);
    ApplyTrigger(ai, g_objects[object].m_isOpposite, g_chunks[g_objects[object].m_chunk].m_triggers[1]);
    ApplyTrigger(ai, g_objects[object].m_isOpposite, g_waypoints[g_objects[object].m_waypoint].m_type);
    Log("Current ai_state = %d. Max speed allowed = %f.\n", g_aiStates[ai].m_unk0x08, GetMaxSpeed(ai));
}

// The last speed limit and the last number of lanes that the car passed: it looks at the chunks behind the
// car. Without them it gives trigger 8, the highest speed, and that for two lanes.
// FUNCTION: SPEL 0x00409780
void FindLastTriggers(int object, int* speedTrigger, int* laneTrigger)
{
    Log("\nBACKTRACK_SPEED_TRIGGER\n");
    *speedTrigger = 0;
    *laneTrigger = 0;
    int chunk = g_objects[object].m_chunk;
    Log("Chunk = %d.\n", chunk);
    int side = g_objects[object].m_isOpposite;
    Log("Side = %d.\n", side);
    int step;
    if (side == 0)
    {
        if (g_direction == 0)
        {
            step = 1;
            Log("Side is left.\n");
        }
        else
        {
            step = -1;
            Log("Side is left.\n");
        }
    }
    else
    {
        if (g_direction == 0)
        {
            step = -1;
            Log("Side is right.\n");
        }
        else
        {
            step = 1;
            Log("Side is right.\n");
        }
    }
    Log("Starting loop...\n");
    for (;; chunk += step)
    {
        Log("Checking chunk %d.\n", chunk);
        if (chunk > g_chunkOrderCount - 1 || chunk < 0)
            break;
        for (int i = 0; i < 2; i++)
        {
            Log("Checking trigger %d.\n", i);
            int trigger = g_chunks[chunk].m_triggers[i];
            switch (trigger)
            {
            case 4:
            case 5:
            case 6:
            case 8:
                Log("Speed trigger found: %d.\n", trigger);
                Log("*p_speed_trigger = %d.\n", *speedTrigger);
                Log("NO_TRIGGER = %d.\n", 0);
                if (*speedTrigger == 0)
                {
                    Log("Speed trigger not yet set.\n");
                    *speedTrigger = trigger;
                    if (*laneTrigger != 0)
                    {
                        Log("All triggers found, returning.\n");
                        return;
                    }
                }
                break;
            case 18:
            case 19:
            case 20:
            case 21:
                if (g_objects[object].m_isOpposite == 1)
                {
                    Log("Lane trigger found: %d.\n", trigger);
                    Log("*p_lane_trigger = %d.\n", *laneTrigger);
                    Log("NO_TRIGGER = %d.\n", 0);
                    if (*laneTrigger == 0)
                    {
                        Log("Lane trigger not set yet.\n");
                        *laneTrigger = trigger;
                        if (*speedTrigger != 0)
                        {
                            Log("All triggers found, returning.\n");
                            return;
                        }
                    }
                }
                break;
            case 40:
            case 41:
            case 42:
            case 43:
                if (g_objects[object].m_isOpposite == 0)
                {
                    Log("Lane trigger found: %d.\n", trigger);
                    Log("*p_lane_trigger = %d.\n", *laneTrigger);
                    Log("NO_TRIGGER = %d.\n", 0);
                    if (*laneTrigger == 0)
                    {
                        Log("Lane trigger not set yet.\n");
                        *laneTrigger = trigger;
                        if (*speedTrigger != 0)
                        {
                            Log("All triggers found, returning.\n");
                            return;
                        }
                    }
                }
                break;
            }
        }
    }
    Log("Illegal chunk, returning defaults...\n");
    if (*speedTrigger == 0)
        *speedTrigger = 8;
    if (*laneTrigger == 0)
    {
        Log("(%04d) No lane trigger found.\n", g_missingLaneTriggers++);
        if (g_objects[object].m_isOpposite == 1)
            *laneTrigger = 19;
        if (g_objects[object].m_isOpposite == 0)
            *laneTrigger = 41;
    }
}

// Slows a car down while it hits something.
// FUNCTION: SPEL 0x00409b20
void HandleCollision(int object)
{
    Log("FRAME: %06d.\n", g_frame);
    Log("Handling collision for object %d.\n", object);
    Log("Object speed: (%f,%f,%f).\n", g_objects[object].m_sideSpeed, g_objects[object].m_unk0xb4, g_objects[object].m_speed);
    g_objects[object].m_sideSpeed *= 0.95f;
    g_objects[object].m_unk0xb4 *= 0.95f;
    g_objects[object].m_speed *= 0.95f;
    Log("After handling:\n");
    Log("Object speed: (%f,%f,%f).\n", g_objects[object].m_sideSpeed, g_objects[object].m_unk0xb4, g_objects[object].m_speed);
}

// The second message does not get the number of the object that it prints.
// FUNCTION: SPEL 0x00409c20
void FinishCollision(int object)
{
    Log("FRAME: %06d.\n", g_frame);
    Log("Finishing collision for object %d.\n");
    g_objects[object].m_sideSpeed = 0.0f;
    g_objects[object].m_unk0xb4 = 0.0f;
    g_objects[object].m_speed = 0.0f;
    g_objects[object].m_turnSpeed = 0.0f;
}

// Brings a car that hit something back to the road.
// FUNCTION: SPEL 0x00409c90
void CheckCollisions(int object)
{
    int ai = g_objects[object].m_ai;
    Log("FRAME: %06d.\n", g_frame);
    Log("Checking collisions for object %d.\n", object);
    if (g_aiStates[ai].m_hasCollided == 1)
    {
        Log("AI Collision (object %d) is true.\n", object);
        Log("Ontrack = %d.\n", g_objects[object].m_unk0x5c);
        if (g_aiStates[ai].m_collisionCount == -1)
        {
            g_aiStates[ai].m_unk0x50 += g_timing.GetUnk0x0c();
            if (g_aiStates[ai].m_unk0x50 > 5.0f)
            {
                g_aiStates[ai].m_collisionCount = 0;
                FinishCollision(object);
            }
        }
        else if (g_objects[object].m_isHit == 0)
        {
            Log("Object collision is false.\n");
            g_aiStates[ai].m_collisionTime += g_timing.GetUnk0x0c();
            Log("New timer value = %f.\n", g_aiStates[ai].m_collisionTime);
            HandleCollision(object);
            if (g_aiStates[ai].m_collisionTime > 0.5f)
            {
                g_objects[object].m_unk0x5c = 1;
                g_aiStates[ai].m_hasCollided = 0;
                g_aiStates[ai].m_collisionTime = 0.0f;
                FinishCollision(object);
            }
            g_aiStates[ai].m_collisionCount = 0;
        }
        else
        {
            Log("Object %d collision is true. Resetting timer.\n", object);
            g_aiStates[ai].m_collisionTime = 0.0f;
            g_aiStates[ai].m_collisionCount++;
            if (g_aiStates[ai].m_collisionCount > 5)
            {
                g_objects[object].m_unk0x5c = 1;
                g_objects[object].m_speed = -3.0f;
                g_aiStates[ai].m_collisionCount = -1;
            }
        }
    }
}
