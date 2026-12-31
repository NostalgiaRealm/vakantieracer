// The traffic. Original file: RED\Game\prog\ai_nwtrf.cpp.
// HandleTraffic comes before the start-up functions of ai_path.cpp, so it belongs to this file.
// The names are ours. docs/reference/traffic.md describes the states.
#include <iostream>

// GLOBAL: SPEL 0x005158b9
// _Ios_init

// GLOBAL: SPEL 0x005158b8
// _Wios_init

#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../davisupportlib/format.h"
#include "../dxdraw/inifile.h"
#include "../dxdraw/initlib.h"
#include "../engine/ifc_main.h"
#include "../engine/math3d.h"
#include "../engine/object.h"
#include "../engine/timing.h"
#include "../engine/waypoint.h"
#include "ai.h"
#include "ai_traf.h"
#include "car_whl.h"
#include "gm_clock.h"
#include "gm_config.h"
#include "paths.h"
#include "plr_car.h"
#include "settings.h"
#include "snd_main.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\ai_nwtrf.cpp"

// The bits of a type of car, from the words before its name in traffic.ini.
const int TRAFFIC_TOO_SLOW = 0x04;
const int TRAFFIC_TOO_FAST = 0x08;
const int TRAFFIC_SPEED_FREAK = 0x10;
const int TRAFFIC_GRANNY = 0x20;
const int TRAFFIC_SLOPPY = 0x40;
const int TRAFFIC_BLIND = 0x80;
const int TRAFFIC_LEFT = 0x100;
const int TRAFFIC_RIGHT = 0x200;
const int TRAFFIC_DRUNK = 0x400;
const int TRAFFIC_RED_LIGHT = 0x800; // drives on at a red light
const int TRAFFIC_VLUCHTSTROOK = 0x1000;

const int TRAFFIC_RULE_COUNT = 15;

// What the search for a way tried at one waypoint.
#pragma pack(push, 1)
struct WayStep
{
    bool m_isTried[3];
    int m_waypoint;
};
#pragma pack(pop)

// Only the start-up code touches these rules, so what they are for is a guess.
// GLOBAL: SPEL 0x005165d0
AiRule g_trafficRules[TRAFFIC_RULE_COUNT];

// GLOBAL: SPEL 0x005158c0
TrafficRecord g_trafficCars[TRAFFIC_COUNT];

// GLOBAL: SPEL 0x005162e8
TrafficType g_trafficTypes[TRAFFIC_TYPE_COUNT];

// GLOBAL: SPEL 0x005166c0
int g_trafficTypeCount = 0;

// RANDOM: the shares are percentages.
// GLOBAL: SPEL 0x005166c4
int g_isTrafficRandom = 0;

// GLOBAL: SPEL 0x005166cc
int g_trafficMade = 0;

extern int g_trafficLight; // 0x004feaac: 0 red, 3 green, 2 amber

// The section of traffic.ini, with the number of the stage.
// GLOBAL: SPEL 0x004f20f4
const char* g_trafficSection = "Traffic Track %d";

// What the car that sounds its horn had for a sound before, or -1.
// GLOBAL: SPEL 0x004f20f8
int g_oldSound = -1;

// GLOBAL: SPEL 0x004f20fc
int g_hornSound = -1;

void FindLastTriggers(int object, int* speedTrigger, int* laneTrigger);             // 0x00409780
void FindSpeeder(int object);                                                       // 0x0040abe0
float GetSlowestSpeed(int object, int waypoint);                                    // 0x00414140
bool CanGoSideways(int object, int waypoint, int lanes, bool unused);               // 0x004143b0
int FindWaypointBeside(int object, int waypoint, int side, int lanes, bool unused); // 0x00414400
bool IsPlayerBehind(int object, int distance);                                      // 0x004144d0
bool IsPlayerComing(int object);                                                    // 0x00414560
bool IsPlayerInFront(int object);                                                   // 0x00414660

// The constructor and the destructor lie between ai_new.cpp and ai_nwtrf.cpp.
// FUNCTION: SPEL 0x0040b1c0
TrafficRecord::TrafficRecord()
{
    m_object = -1;
    m_state = -1;
    m_chunk = -1;
    m_flags = 0;
    m_timer = 0.0f;
    m_wantedSpeed = 0.0f;
}

// FUNCTION: SPEL 0x0040b1e0
TrafficRecord::~TrafficRecord()
{
}

// The flag of a word before the name of a type in traffic.ini.
// FUNCTION: SPEL 0x0040b1f0
int GetTrafficFlag(const char* word)
{
    if (strcmp(word, "TOO_SLOW") == 0)
        return TRAFFIC_TOO_SLOW;
    if (strcmp(word, "TOO_FAST") == 0)
        return TRAFFIC_TOO_FAST;
    if (strcmp(word, "SPEED_FREAK") == 0)
        return TRAFFIC_SPEED_FREAK;
    if (strcmp(word, "GRANNY") == 0)
        return TRAFFIC_GRANNY;
    if (strcmp(word, "SLOPPY") == 0)
        return TRAFFIC_SLOPPY;
    if (strcmp(word, "BLIND") == 0)
        return TRAFFIC_BLIND;
    if (strcmp(word, "LEFT") == 0)
        return TRAFFIC_LEFT;
    if (strcmp(word, "RIGHT") == 0)
        return TRAFFIC_RIGHT;
    if (strcmp(word, "DRUNK") == 0)
        return TRAFFIC_DRUNK;
    if (strcmp(word, "RED_LIGHT") == 0)
        return TRAFFIC_RED_LIGHT;
    if (strcmp(word, "VLUCHTSTROOK") == 0)
        return TRAFFIC_VLUCHTSTROOK;
    return 0;
}

// FUNCTION: SPEL 0x0040b320
void ReadTrafficTypes()
{
    std::string section;
    char key[8];
    char line[256];
    char word[32];
    g_configFiles.Register("TRAFFIC.INI", "AI Traffic Settings");
    set_ini_filename(g_configFiles.Find("AI Traffic Settings")->c_str());
    section = FormatString(g_trafficSection, g_stage);
    g_isTrafficRandom = read_ini_value_setting(section.c_str(), "RANDOM");
    g_trafficTypeCount = read_ini_value_setting(section.c_str(), "COUNT");
    g_maxTrafficRight = read_ini_value_setting(section.c_str(), "MAX_TRAFFIC_RIGHT");
    g_maxTrafficLeft = read_ini_value_setting(section.c_str(), "MAX_TRAFFIC_LEFT");
    for (int i = 0; i < g_trafficTypeCount; i++)
    {
        sprintf(key, "%d", i);
        read_ini_string_setting(section.c_str(), key, line, sizeof(line) - 1);
        int count = get_ini_arguments_online(line, 0);
        if (count < 2)
            FatalError("(%s):%d Not enough parameters used to describe traffic type", SOURCE, 218);
        int words = count - 2;
        g_trafficTypes[i].m_flags = 1;
        int j;
        for (j = 0; j < words; j++)
        {
            get_ini_argument_string(j, word, sizeof(word) - 1);
            g_trafficTypes[i].m_flags += GetTrafficFlag(word);
        }
        get_ini_argument_string(j, word, sizeof(word) - 1);
        if (strlen(word) >= sizeof(word) || strlen(word) == 0)
            FatalError("%s (%d) Incorrect length or argument not found!Argument: %d, length: %d", SOURCE, 237, j,
                       strlen(word));
        strcpy(g_trafficTypes[i].m_name, word);
        j++;
        g_trafficTypes[i].m_share = get_ini_argument_value(j);
    }
}

// Chooses the type of a new car.
// FUNCTION: SPEL 0x0040b600
int ChooseTrafficType()
{
    int number = rand() % 100;
    if (g_isTrafficRandom)
    {
        int sum = g_trafficTypes[0].m_share;
        int i = 0;
        while (number > sum && i < g_trafficTypeCount)
        {
            i++;
            sum += g_trafficTypes[i].m_share;
        }
        if (i > g_trafficTypeCount)
            FatalError("(%s):%d Total traffic types do not sum 100 percent", SOURCE, 275);
        return i;
    }
    int sum = g_trafficTypes[0].m_share;
    int i = 0;
    while (sum <= g_trafficMade && i < g_trafficTypeCount)
    {
        i++;
        sum += g_trafficTypes[i].m_share;
        Log("Trying new entry\n");
    }
    if (i == g_trafficTypeCount)
        FatalError("(%s):%d Total traffic types do not sum total of cars", SOURCE, 292);
    g_trafficMade++;
    Log("Added %d cars\n", g_trafficMade);
    return i;
}

// The speed that a car takes at a trigger for the speed limit.
// FUNCTION: SPEL 0x0040b6f0
float GetTrafficSpeed(int trigger, int flags)
{
    switch (trigger)
    {
    case 4:
        if (flags & TRAFFIC_TOO_SLOW)
            return g_maxSpeeds[0] - 5.0f;
        if (flags & TRAFFIC_TOO_FAST)
            return g_maxSpeeds[0] + 5.0f;
        if (flags & TRAFFIC_SPEED_FREAK)
            return g_maxSpeeds[2];
        return g_maxSpeeds[0];
    case 5:
        if (flags & TRAFFIC_TOO_SLOW)
            return g_maxSpeeds[1] - 10.0f;
        if (flags & TRAFFIC_TOO_FAST)
            return g_maxSpeeds[1] + 10.0f;
        if (flags & TRAFFIC_SPEED_FREAK)
            return g_maxSpeeds[2] + 20.0f;
        return g_maxSpeeds[1];
    case 6:
        if (flags & TRAFFIC_TOO_SLOW)
            return g_maxSpeeds[2] - 15.0f;
        if (flags & TRAFFIC_TOO_FAST)
            return g_maxSpeeds[2] + 15.0f;
        if (flags & TRAFFIC_SPEED_FREAK)
            return g_maxSpeeds[2] + 35.0f;
        return g_maxSpeeds[2];
    case 8:
        if (flags & TRAFFIC_TOO_SLOW)
            return g_maxSpeeds[0] - 5.0f;
        if (flags & TRAFFIC_TOO_FAST)
            return g_maxSpeeds[1];
        if (flags & TRAFFIC_SPEED_FREAK)
            return g_maxSpeeds[2] + 20.0f;
        return g_maxSpeeds[1];
    default:
        if (flags & TRAFFIC_TOO_SLOW)
            return g_maxSpeeds[0] - 5.0f;
        if (flags & TRAFFIC_TOO_FAST)
            return g_maxSpeeds[1];
        if (flags & TRAFFIC_SPEED_FREAK)
            return g_maxSpeeds[2] + 20.0f;
        return g_maxSpeeds[1];
    }
}

// Puts a car in the first free record.
// FUNCTION: SPEL 0x0040b810
bool AddTraffic(int object, int type, int state, int side, int path)
{
    int i;
    for (i = 0; g_trafficCars[i].m_object != -1 && i < TRAFFIC_COUNT; i++)
        ;
    if (i == TRAFFIC_COUNT)
        return false;
    g_trafficCars[i].m_object = object;
    g_trafficCars[i].m_state = state;
    g_trafficCars[i].m_chunk = g_objects[object].m_chunk;
    g_trafficCars[i].m_flags = g_trafficTypes[type].m_flags;
    g_trafficCars[i].m_timer = 0.0f;
    g_trafficCars[i].m_point = 0;
    g_trafficCars[i].m_path = path;
    g_trafficCars[i].m_side = side;
    g_objects[object].m_unk0x5c = 1;
    int speedTrigger, laneTrigger;
    FindLastTriggers(object, &speedTrigger, &laneTrigger);
    g_objects[object].m_speed = g_trafficCars[i].m_wantedSpeed =
        GetTrafficSpeed(speedTrigger, g_trafficCars[i].m_flags);
    if (g_hornSound == -1)
        g_hornSound = g_sndEngine.m_sources.Add("TOETER");
    return true;
}

// FUNCTION: SPEL 0x0040b920
bool FreeTraffic(int object)
{
    int i;
    for (i = 0; g_trafficCars[i].m_object != object && i < TRAFFIC_COUNT; i++)
        ;
    if (i == TRAFFIC_COUNT)
        return false;
    g_trafficCars[i].m_object = -1;
    g_trafficCars[i].m_state = -1;
    g_trafficCars[i].m_flags = 0;
    g_trafficCars[i].m_path = 0;
    return true;
}

// The record of an object, or -1.
// FUNCTION: SPEL 0x0040b990
int FindTraffic(int object)
{
    int i;
    for (i = 0; g_trafficCars[i].m_object != object && i < TRAFFIC_COUNT; i++)
        ;
    if (i == TRAFFIC_COUNT)
        return -1;
    return i;
}

// The order in which a car tries the links of a waypoint: a car that makes way goes to its side
// first.
// FUNCTION: SPEL 0x0040b9d0
void GetLinkOrder(int record, int* first, int* second, int* third)
{
    if (g_trafficCars[record].m_state == 8 || g_trafficCars[record].m_state == 10)
    {
        *first = 2;
        *second = 1;
        *third = 0;
    }
    else if (g_trafficCars[record].m_state == 7 || g_trafficCars[record].m_state == 9)
    {
        *first = 0;
        *second = 1;
        *third = 2;
    }
    else
    {
        *first = 1;
        *second = 0;
        *third = 2;
    }
}

// Looks two waypoints ahead for a way that is free. Two bugs of the original: the second try
// marks the first link, and after a dead end the search goes on from the dead end itself.
// FUNCTION: SPEL 0x0040ba60
bool FindTrafficWay(int record, int* first, int* second)
{
    bool useShoulder = false;
    if (g_trafficCars[record].m_flags & TRAFFIC_VLUCHTSTROOK)
        useShoulder = true;
    int lanes;
    if (g_trafficCars[record].m_flags & TRAFFIC_GRANNY)
        lanes = 3;
    else if (g_trafficCars[record].m_flags & TRAFFIC_SLOPPY)
        lanes = 1;
    else if (g_trafficCars[record].m_flags & TRAFFIC_BLIND)
        lanes = 0;
    else
        lanes = 2;
    int links[3];
    GetLinkOrder(record, &links[0], &links[1], &links[2]);
    int object = g_trafficCars[record].m_object;
    int waypoint = g_objects[object].m_waypoint;
    int depth = 0;
    WayStep steps[2];
    steps[0].m_isTried[0] = false;
    steps[0].m_isTried[1] = false;
    steps[0].m_isTried[2] = false;
    steps[0].m_waypoint = waypoint;
    while (depth < 2)
    {
        int next = FindWaypointBeside(object, waypoint, links[0], lanes, useShoulder);
        if (steps[depth].m_isTried[0] == true)
            next = -1;
        steps[depth].m_isTried[0] = true;
        if (next == -1)
        {
            next = FindWaypointBeside(object, waypoint, links[1], lanes, useShoulder);
            if (steps[depth].m_isTried[1] == true)
                next = -1;
            steps[depth].m_isTried[0] = true;
            if (next == -1)
            {
                next = FindWaypointBeside(object, waypoint, links[2], lanes, useShoulder);
                if (steps[depth].m_isTried[2] == true)
                    next = -1;
                steps[depth].m_isTried[2] = true;
            }
        }
        if (next != -1)
        {
            depth++;
            if (depth < 2)
            {
                steps[depth].m_isTried[0] = false;
                steps[depth].m_isTried[1] = false;
                steps[depth].m_isTried[2] = false;
                steps[depth].m_waypoint = next;
            }
            waypoint = next;
        }
        else if (depth > 0)
            depth--;
        else
            return false;
    }
    *first = steps[1].m_waypoint;
    *second = waypoint;
    return true;
}

// The direction in which a car sees a position, from -2048 to 2048. A bug of the original: the
// divisor can be 0.
// FUNCTION: SPEL 0x0040bc40
float GetTrafficBearing(int object, Vector3 position)
{
    float x, z, angle, bearing;
    if (g_objectTypes[g_objects[object].m_type].m_angle > 4096.0f)
        g_objectTypes[g_objects[object].m_type].m_angle -= 4096.0f;
    if (g_objectTypes[g_objects[object].m_type].m_angle < 0.0f)
        g_objectTypes[g_objects[object].m_type].m_angle += 4096.0f;
    x = position.x - g_objectTypes[g_objects[object].m_type].m_position.x;
    z = position.z - g_objectTypes[g_objects[object].m_type].m_position.z;
    if (x == 0.0f)
        x = 0.0f;
    else if (x > 0.0f && x < 0.1f)
        x = 0.1f;
    else if (x < 0.0f && x > -0.1f)
        x = -0.1f;
    angle = (float)atan(z / x) * 0.15915494f; // 1 / (2 * pi)
    angle = angle * 4096.0f;
    if (x > 0.0f)
        bearing = angle + 3072.0f;
    else
        bearing = angle + 1024.0f;
    bearing -= g_objectTypes[g_objects[object].m_type].m_angle;
    if (bearing > 2048.0f)
        bearing -= 4096.0f;
    if (bearing < -2048.0f)
        bearing += 4096.0f;
    return bearing;
}

// The speed of the slowest other object on a waypoint, 500 at most.
// FUNCTION: SPEL 0x0040bdb0
float GetSlowestOther(int object, int waypoint)
{
    int count = g_waypoints[waypoint].m_objectCount;
    float slowest = 500.0f;
    for (int i = 0; i < count; i++)
    {
        int other = g_waypoints[waypoint].GetObject(i);
        if (other != object && g_objects[other].m_speed < slowest)
            slowest = g_objects[other].m_speed;
    }
    return slowest;
}

// The speed to keep behind the slowest car in front on the same waypoint, 100 at most.
// FUNCTION: SPEL 0x0040be30
float GetSpeedAhead(int record)
{
    float slowest = 100.0f;
    int object = g_trafficCars[record].m_object;
    int waypoint = g_objects[object].m_waypoint;
    for (int i = 0; i < g_waypoints[waypoint].m_objectCount; i++)
    {
        int other = g_waypoints[waypoint].GetObject(i);
        if (object != other)
        {
            float bearing =
                GetTrafficBearing(object, g_objectTypes[g_objects[other].m_type].m_position);
            if (bearing > -512.0f && bearing < 512.0f && g_objects[other].m_speed < slowest)
                slowest = g_objects[other].m_speed - 3.0f;
        }
    }
    return slowest;
}

// Slower in a bend and behind other cars. The second waypoint is not used.
// FUNCTION: SPEL 0x0040bf40
void SetTrafficSpeed(int record, int first, int second, float bearing)
{
    float wanted = 1000.0f;
    int object = g_trafficCars[record].m_object;
    if (fabs(bearing) > 50.0)
    {
        wanted = 30.0f - (float)fabs(bearing) * 0.05f;
        if (wanted < 10.0f)
            wanted = 10.0f;
    }
    if (g_trafficCars[record].m_wantedSpeed < wanted)
        wanted = g_trafficCars[record].m_wantedSpeed;
    if (GetSlowestSpeed(object, first) < wanted)
        wanted = GetSlowestSpeed(object, first);
    if (g_trafficCars[record].m_state == 3)
    {
        float& speed = g_objects[object].m_speed;
        speed -= g_timing.GetUnk0x0c() * g_objects[object].m_speed;
        float& sideSpeed = g_objects[object].m_sideSpeed;
        sideSpeed -= g_timing.GetUnk0x0c() * g_objects[object].m_sideSpeed;
        return;
    }
    if (GetSpeedAhead(record) < wanted)
        wanted = GetSpeedAhead(record);
    float& speed = g_objects[object].m_speed;
    if (speed < wanted)
        speed += g_timing.GetUnk0x0c() * 4.0f;
    else if (speed > wanted)
    {
        if (wanted + 4.0f > speed)
            speed -= g_timing.GetUnk0x0c() * g_objects[object].m_speed;
        else
            speed -= g_timing.GetUnk0x0c() * g_objects[object].m_speed * 2.0f;
    }
}

// Steers to a position.
// FUNCTION: SPEL 0x0040c110
void SteerTo(int object, float* steer, Vector3 unused, Vector3 position)
{
    float bearing = GetTrafficBearing(object, position);
    if (bearing > 800.0f)
        *steer = 100.0f;
    else if (bearing < -800.0f)
        *steer = -100.0f;
    else
        *steer = bearing * 0.125f;
}

inline void Decrease(float& value, float amount)
{
    value -= g_timing.GetUnk0x0c() * amount;
}

// Turns the car, and lets the turning and the sliding die out.
// FUNCTION: SPEL 0x0040c180
void TurnTraffic(int object, float* steer)
{
    float change = g_objects[object].m_turnSpeed;
    change *= 4.0f;
    Decrease(g_objects[object].m_turnSpeed, change);
    change = g_objects[object].m_speed * 0.01f;
    float& turnSpeed = g_objects[object].m_turnSpeed;
    turnSpeed += g_timing.GetUnk0x0c() * *steer * change;
    Decrease(g_objects[object].m_sideSpeed, g_objects[object].m_sideSpeed * 8.0f);
}

// Steers to the second waypoint, more to one side when the way there bends.
// FUNCTION: SPEL 0x0040c230
void SteerTraffic(int record, int first, int second)
{
    int object = g_trafficCars[record].m_object;
    Vector3 position = g_objectTypes[g_objects[object].m_type].m_position;
    g_objectTypes[g_objects[object].m_type].m_position =
        g_waypoints[g_objects[object].m_waypoint].m_position;
    Vector3 firstPosition = g_waypoints[first].m_position;
    float firstBearing = GetTrafficBearing(object, g_waypoints[first].m_position);
    Vector3 target;
    target = g_waypoints[second].m_position;
    float secondBearing = GetTrafficBearing(object, g_waypoints[second].m_position);
    float bend = firstBearing - secondBearing;
    if (bend > 200.0f)
        bend = 200.0f;
    else if (bend < -200.0f)
        bend = -200.0f;
    g_objectTypes[g_objects[object].m_type].m_position = position;
    if (fabs(bend) > 1.0)
    {
        float divisor = 500.0f / bend;
        float x = (target.x - g_objectTypes[g_objects[object].m_type].m_position.x) / divisor;
        float z = (target.z - g_objectTypes[g_objects[object].m_type].m_position.z) / divisor;
        float shiftX = Cosine(1024.0f) * x - Sine(1024.0f) * z;
        float shiftZ = Sine(1024.0f) * x + Cosine(1024.0f) * z;
        if ((g_objects[object].m_isOpposite == 0 && secondBearing > 0.0f && g_isBritish == 1) ||
            (g_objects[object].m_isOpposite == 1 && secondBearing < 0.0f && g_isBritish != 1))
        {
            shiftX = 0.0f;
            shiftZ = 0.0f;
        }
        target.x += shiftX;
        target.z += shiftZ;
    }
    if (g_objects[object].m_isOpposite == 0)
        SteerTo(object, &g_trafficCars[record].m_steer, target, target);
    else
        SteerTo(object, &g_trafficCars[record].m_steer, firstPosition, target);
    TurnTraffic(object, &g_trafficCars[record].m_steer);
    SetTrafficSpeed(record, first, second, secondBearing);
}

// Steers to the next point of the path. The height of the point is never filled in.
// FUNCTION: SPEL 0x0040c560
void SteerAlongPath(int record)
{
    int object = g_trafficCars[record].m_object;
    float x = g_objectTypes[g_objects[object].m_type].m_position.x -
              g_paths[FindPath(g_trafficCars[record].m_path)].m_points[g_trafficCars[record].m_point].m_x;
    float z = g_objectTypes[g_objects[object].m_type].m_position.z -
              g_paths[FindPath(g_trafficCars[record].m_path)].m_points[g_trafficCars[record].m_point].m_z;
    if ((float)sqrt(z * z + x * x) < 20.0f)
        g_trafficCars[record].m_point++;
    float& turnSpeed = g_objects[object].m_turnSpeed;
    turnSpeed -= g_timing.GetUnk0x0c() * g_objects[object].m_turnSpeed * 4.0f;
    Vector3 position;
    position.x = g_paths[FindPath(g_trafficCars[record].m_path)]
                     .m_points[g_trafficCars[record].m_point].m_x;
    position.z = g_paths[FindPath(g_trafficCars[record].m_path)]
                     .m_points[g_trafficCars[record].m_point].m_z;
    float bearing = GetTrafficBearing(object, position);
    float change = g_timing.GetUnk0x0c();
    change *= bearing;
    g_objects[object].m_turnSpeed += change * 0.02f;
}

// One step of a driving car. It rolls to a stop when there is no way.
// FUNCTION: SPEL 0x0040c720
void DriveTraffic(int record)
{
    int object = g_trafficCars[record].m_object;
    int first;
    int second;
    if (FindTrafficWay(record, &first, &second) == true)
    {
        SteerTraffic(record, first, second);
        return;
    }
    float& speed = g_objects[object].m_speed;
    speed -= g_timing.GetUnk0x0c() * g_objects[object].m_speed * 4.0f;
    float& sideSpeed = g_objects[object].m_sideSpeed;
    sideSpeed -= g_timing.GetUnk0x0c() * g_objects[object].m_sideSpeed * 4.0f;
    float& turnSpeed = g_objects[object].m_turnSpeed;
    turnSpeed -= g_timing.GetUnk0x0c() * g_objects[object].m_turnSpeed * 5.0f;
}

inline void SetSample(int object, int sample)
{
    g_objects[object].m_sample = sample;
}

// State 0: the car drives, and sounds its horn at a player who comes towards it. A bug of the
// original: there is one old sound for all cars.
// FUNCTION: SPEL 0x0040c800
void ActDrive(int record)
{
    CSndSource source;
    int object = g_trafficCars[record].m_object;
    g_trafficCars[record].m_timer += g_timing.GetUnk0x0c();
    DriveTraffic(record);
    bool isComing = IsPlayerComing(object);
    bool isInFront = IsPlayerInFront(object);
    if ((isInFront || isComing) && g_oldSound == -1)
    {
        g_oldSound = g_objects[object].m_sample;
        g_objects[object].m_sample = g_hornSound;
    }
    else if (g_objects[object].m_sample == g_hornSound && !isComing && !isInFront)
    {
        source = *g_sndEngine.m_sources.Get(g_hornSound);
        source.Stop();
        SetSample(object, g_oldSound);
        g_oldSound = -1;
    }
}

// States 9 and 10: the car changes to another lane.
// FUNCTION: SPEL 0x0040ca70
void ActChangeLane(int record)
{
    DriveTraffic(record);
}

// States 7 and 8: the car makes way.
// FUNCTION: SPEL 0x0040ca80
void ActMakeWay(int record)
{
    DriveTraffic(record);
    g_trafficCars[record].m_timer -= g_timing.GetUnk0x0c();
}

// Brakes for a red light.
// FUNCTION: SPEL 0x0040cab0
void BrakeForLight(int record)
{
    int object = g_trafficCars[record].m_object;
    float change = g_timing.GetUnk0x0c() * g_objects[object].m_speed * 3.0f;
    g_objects[object].m_speed -= change;
    float& turnSpeed = g_objects[object].m_turnSpeed;
    turnSpeed -= g_timing.GetUnk0x0c() * g_objects[object].m_turnSpeed * 3.0f;
}

// State 2, after trigger 44: nothing steers the car any more.
// FUNCTION: SPEL 0x0040cb30
void ActAfterTrigger44(int record)
{
    int object = g_trafficCars[record].m_object;
    g_objects[object].m_unk0x5c = 0;
    g_objects[object].m_unk0x58 = 1;
}

// State 3: the car was hit.
// FUNCTION: SPEL 0x0040cb70
void ActHit(int record)
{
    DriveTraffic(record);
    g_trafficCars[record].m_timer -= g_timing.GetUnk0x0c();
    float& turnSpeed = g_objects[g_trafficCars[record].m_object].m_turnSpeed;
    turnSpeed -= g_timing.GetUnk0x0c() *
                 g_objects[g_trafficCars[record].m_object].m_turnSpeed * 3.0f;
    g_objects[g_trafficCars[record].m_object].m_unk0x5c = 0;
}

// State 4: the car waits for the light to be red for two seconds, then follows a path of type 9.
// FUNCTION: SPEL 0x0040cc10
void ActFollowPath9(int record)
{
    int object = g_trafficCars[record].m_object;
    if (g_trafficCars[record].m_path == 0)
    {
        Vector3 position;
        position.x = g_paths[FindPath(g_trafficCars[record].m_path)].m_points[1].m_x;
        position.z = g_paths[FindPath(g_trafficCars[record].m_path)].m_points[1].m_z;
        float bearing = GetTrafficBearing(object, position);
        g_objectTypes[g_objects[object].m_type].m_angle += bearing;
    }
    if (g_trafficCars[record].m_point == 0 && g_trafficLight == 0 && GetTimer(1) > 2000)
        g_trafficCars[record].m_point = 1;
    if (g_trafficCars[record].m_point > 0)
    {
        SteerAlongPath(record);
        float& speed = g_objects[object].m_speed;
        if (speed < g_maxSpeeds[0])
            speed += g_timing.GetUnk0x0c() * 5.0f;
        else
            speed = g_maxSpeeds[0];
    }
    else
    {
        g_objects[object].m_speed = 0.0f;
        g_objects[object].m_sideSpeed = 0.0f;
        g_objects[object].m_turnSpeed = 0.0f;
    }
}

// State 5: the car follows a path of type 10 and brakes at its end.
// FUNCTION: SPEL 0x0040cda0
void ActFollowPath10(int record)
{
    int object = g_trafficCars[record].m_object;
    if (g_trafficCars[record].m_point == 0)
    {
        g_trafficCars[record].m_point = 1;
        Vector3 position;
        position.x = g_paths[FindPath(g_trafficCars[record].m_path)].m_points[1].m_x;
        position.z = g_paths[FindPath(g_trafficCars[record].m_path)].m_points[1].m_z;
        float bearing = GetTrafficBearing(object, position);
        g_objectTypes[g_objects[object].m_type].m_angle += bearing;
    }
    if (g_trafficCars[record].m_point < g_paths[FindPath(g_trafficCars[record].m_path)].m_pointCount)
    {
        SteerAlongPath(record);
        float& speed = g_objects[object].m_speed;
        if (speed < g_maxSpeeds[0])
            speed += g_timing.GetUnk0x0c() * 5.0f;
        else
            speed = g_maxSpeeds[0];
    }
    else
    {
        float& speed = g_objects[object].m_speed;
        speed -= g_timing.GetUnk0x0c() * g_objects[object].m_speed * 4.0f;
        float& sideSpeed = g_objects[object].m_sideSpeed;
        sideSpeed -= g_timing.GetUnk0x0c() * g_objects[object].m_sideSpeed * 4.0f;
        g_objects[object].m_turnSpeed = 0.0f;
    }
}

// State 6: the car follows a branch and stops at its end.
// FUNCTION: SPEL 0x0040cf60
void ActFollowBranch(int record)
{
    int object = g_trafficCars[record].m_object;
    if (g_trafficCars[record].m_point < g_paths[FindPath(g_trafficCars[record].m_path)].m_pointCount)
    {
        SteerAlongPath(record);
        float& speed = g_objects[object].m_speed;
        if (speed < g_maxSpeeds[0])
            speed += g_timing.GetUnk0x0c() * 5.0f;
        else
            speed = g_maxSpeeds[0];
        if (g_objects[object].m_speed < 5.0f)
            g_objects[object].m_speed = 5.0f;
    }
    else
    {
        g_objects[object].m_speed = 0.0f;
        g_objects[object].m_sideSpeed = 0.0f;
        g_objects[object].m_turnSpeed = 0.0f;
        g_objects[object].m_unk0x58 = 0;
        g_paths[g_trafficCars[record].m_path].m_isBusy = 0;
    }
}

// Whether the path starts nearer to the lanes that go against the chunks.
// FUNCTION: SPEL 0x0040d070
int IsPathOpposite(int path)
{
    int i;
    float nearest = FLT_MAX;
    int chunk = g_paths[FindPath(path)].m_chunk;
    int count = g_chunks[chunk].m_laneCount;
    for (i = 0; i < count; i++)
    {
        Vector3 position = g_waypoints[GetLaneWaypoint(chunk, i, 0)].m_position;
        float x = position.x - g_paths[FindPath(path)].m_points[0].m_x;
        float z = position.z - g_paths[FindPath(path)].m_points[0].m_z;
        float distance = z * z + x * x;
        if (distance < nearest)
            nearest = distance;
    }
    count = g_chunks[chunk].m_oppositeLaneCount;
    for (i = 0; i < count; i++)
    {
        Vector3 position = g_waypoints[GetLaneWaypoint(chunk, i, 1)].m_position;
        float x = position.x - g_paths[FindPath(path)].m_points[0].m_x;
        float z = position.z - g_paths[FindPath(path)].m_points[0].m_z;
        float distance = z * z + x * x;
        if (distance < nearest)
            return 1;
    }
    return 0;
}

// Lets a car leave the road where a path of type 11 or 12 starts.
// FUNCTION: SPEL 0x0040d220
bool TakeBranch(int record)
{
    int object = g_trafficCars[record].m_object;
    for (int i = 0; i < g_pathCount; i++)
    {
        if (g_paths[i].m_type == 11 && IsPathOpposite(i) == 0 &&
            g_trafficCars[record].m_side == 0 && g_paths[i].m_chunk != 0 &&
            g_paths[i].m_isBusy == 0 && g_paths[i].m_chunk == g_trafficCars[record].m_chunk &&
            rand() % 100 < 50)
        {
            g_trafficCars[record].m_state = 6;
            g_trafficCars[record].m_path = i;
            g_trafficCars[record].m_point = 0;
            g_paths[i].m_isBusy = 1;
            return true;
        }
        if (g_paths[i].m_type == 11 && IsPathOpposite(i) == 1 &&
            g_trafficCars[record].m_side == 1 && g_paths[i].m_chunk != 0 &&
            g_paths[i].m_isBusy == 0 && g_paths[i].m_chunk == g_trafficCars[record].m_chunk &&
            rand() % 100 < 50)
        {
            g_trafficCars[record].m_state = 6;
            g_trafficCars[record].m_path = i;
            g_trafficCars[record].m_point = 0;
            g_paths[i].m_isBusy = 1;
            return true;
        }
        if (g_paths[i].m_type == 12 && IsPathOpposite(i) == 0 &&
            g_trafficCars[record].m_side == 0 && g_paths[i].m_chunk != 0 &&
            (g_paths[i].m_chunk == g_trafficCars[record].m_chunk ||
             g_paths[i].m_chunk == g_objects[object].m_chunk))
        {
            g_trafficCars[record].m_state = 6;
            g_trafficCars[record].m_path = i;
            g_trafficCars[record].m_point = 0;
            return true;
        }
        if (g_paths[i].m_type == 12 && IsPathOpposite(i) == 1 &&
            g_trafficCars[record].m_side == 1 && g_paths[i].m_chunk != 0 &&
            (g_paths[i].m_chunk == g_trafficCars[record].m_chunk ||
             g_paths[i].m_chunk == g_objects[object].m_chunk))
        {
            g_trafficCars[record].m_state = 6;
            g_trafficCars[record].m_path = i;
            g_trafficCars[record].m_point = 0;
            return true;
        }
    }
    return false;
}

// The state for going to the right, else to the left, or 0. No call that was found asks for the
// states 9 and 10.
// FUNCTION: SPEL 0x0040d430
int FindSideForWay(int object, bool makesWay)
{
    int waypoint = g_objects[object].m_waypoint;
    int beside = FindWaypointBeside(object, waypoint, 0, 1, false);
    if (beside != -1 && CanGoSideways(object, beside, 2, false) == true)
        return makesWay ? 7 : 9;
    beside = FindWaypointBeside(object, waypoint, 2, 1, false);
    if (beside != -1 && CanGoSideways(object, beside, 2, false) == true)
        return makesWay ? 8 : 10;
    return 0;
}

// How far a car is ahead of the player.
inline int GetChunksAhead(int object)
{
    return GetChunkDifference(g_objects[object].m_chunk, g_objects[g_playerObject].m_chunk);
}

// What a car that just drives does: it disappears on a path of type 10 when the player is far away, waits when
// it is hit or at a red light, and makes way for a player behind it. A new chunk can have a branch to take, a
// speed to keep, or trigger 44.
// FUNCTION: SPEL 0x0040d4c0
void DecideWhileDriving(int record)
{
    int object = g_trafficCars[record].m_object;
    if (g_pathCount > 0 && g_paths[FindPath(g_trafficCars[record].m_path)].m_type == 10 &&
        abs(GetChunksAhead(object)) > g_visibleChunks - 1)
    {
        g_objects[object].m_unk0x58 = 0;
        FreeTraffic(object);
        return;
    }
    if (g_objects[object].m_isHit == 1)
    {
        if (g_trafficCars[record].m_state != 3)
        {
            g_trafficCars[record].m_unk0x08 = g_trafficCars[record].m_state;
            g_trafficCars[record].m_state = 3;
        }
        g_trafficCars[record].m_timer = 1.0f;
        g_objects[object].m_unk0x5c = 0;
        return;
    }
    if (g_objects[object].m_chunk != g_trafficCars[record].m_chunk)
    {
        g_trafficCars[record].m_chunk = g_objects[object].m_chunk;
        if (TakeBranch(record) == true)
            return;
        for (int i = 0; i < 2; i++)
        {
            int trigger = g_chunks[g_objects[object].m_chunk].m_triggers[i];
            switch (trigger)
            {
            case 4:
            case 5:
            case 6:
            case 8:
                g_trafficCars[record].m_wantedSpeed = GetTrafficSpeed(trigger, g_trafficCars[record].m_flags);
                break;
            case 44:
                g_trafficCars[record].m_state = 2;
                return;
            }
        }
    }
    if (g_waypoints[g_objects[object].m_waypoint].m_type == 10 && g_trafficLight == 0 &&
        !(g_trafficCars[record].m_flags & TRAFFIC_RED_LIGHT))
    {
        g_trafficCars[record].m_state = 1;
        return;
    }
    int distance;
    if (g_trafficCars[record].m_flags & TRAFFIC_GRANNY)
        distance = 10;
    else if (g_trafficCars[record].m_flags & TRAFFIC_BLIND)
        distance = 3;
    else
        distance = 5;
    if (IsPlayerBehind(object, distance))
        g_trafficCars[record].m_state = FindSideForWay(g_trafficCars[record].m_object, true);
}

// FUNCTION: SPEL 0x0040d710
void DecideAtRedLight(int record)
{
    if (g_trafficLight != 0)
        g_trafficCars[record].m_state = 0;
}

// Goes back to what the car did before it was hit.
// FUNCTION: SPEL 0x0040d730
void DecideAfterHit(int record)
{
    if (g_trafficCars[record].m_timer < 0.0f)
    {
        switch (g_trafficCars[record].m_flags & 3)
        {
        case 2:
            g_trafficCars[record].m_state = 4;
            break;
        case 3:
            g_trafficCars[record].m_state = 5;
            break;
        default:
            g_trafficCars[record].m_state = g_trafficCars[record].m_unk0x08;
        }
        g_objects[g_trafficCars[record].m_object].m_unk0x5c = 1;
    }
}

// The car disappears at the end of a path of type 9.
// FUNCTION: SPEL 0x0040d7b0
void DecideOnPath9(int record)
{
    int path = FindPath(g_trafficCars[record].m_path);
    if (g_trafficCars[record].m_point == g_paths[path].m_pointCount)
    {
        g_objects[g_trafficCars[record].m_object].m_unk0x58 = 0;
        FreeTraffic(g_trafficCars[record].m_object);
    }
}

// Whether the car stands on a lane that goes against the chunks.
// FUNCTION: SPEL 0x0040d820
int IsOnOppositeLane(int record)
{
    int object = g_trafficCars[record].m_object;
    int count = g_chunks[g_objects[object].m_chunk].m_oppositeLaneCount;
    for (int i = 0; i < count; i++)
    {
        Object& car = g_objects[object];
        int waypoint = GetLaneWaypoint(g_objects[object].m_chunk, i, 1);
        if (waypoint == car.m_waypoint)
            return 1;
    }
    return 0;
}

// The car joins the traffic at the end of a path of type 10, when nobody else is there or
// just behind.
// FUNCTION: SPEL 0x0040d8a0
void DecideOnPath10(int record)
{
    int object = g_trafficCars[record].m_object;
    if (g_trafficCars[record].m_point == g_paths[FindPath(g_trafficCars[record].m_path)].m_pointCount)
    {
        int waypoint = g_objects[object].m_waypoint;
        g_objects[object].m_turnSpeed = 0.0f;
        if (g_waypoints[waypoint].m_objectCount > 1)
            return;
        waypoint = g_waypoints[waypoint].m_behind;
        if (waypoint != -1)
        {
            if (g_waypoints[waypoint].m_objectCount > 0)
                return;
            waypoint = g_waypoints[waypoint].m_behind;
            if (waypoint != -1 && g_waypoints[waypoint].m_objectCount > 0)
                return;
        }
        g_trafficCars[record].m_state = 0;
        g_trafficCars[record].m_timer = 0.0f;
        g_objects[g_trafficCars[record].m_object].m_speed = 10.0f;
        Object& car = g_objects[object];
        car.m_isOpposite = IsOnOppositeLane(record);
        g_trafficCars[record].m_side = g_objects[object].m_isOpposite;
    }
}

// A car on a branch stays on it.
// FUNCTION: SPEL 0x0040d9a0
void DecideOnBranch(int record)
{
}

// FUNCTION: SPEL 0x0040d9b0
void DecideMakeWay(int record)
{
    if (IsPlayerBehind(g_trafficCars[record].m_object, 5))
        g_trafficCars[record].m_state = FindSideForWay(g_trafficCars[record].m_object, true);
}

// Goes back to state 0 when the wanted waypoint is not the car's own or one of the four behind it.
// Here m_point is a waypoint.
// FUNCTION: SPEL 0x0040d9f0
void DecideWhileChangingLane(int record)
{
    int wanted = g_trafficCars[record].m_point;
    int waypoint = g_objects[g_trafficCars[record].m_object].m_waypoint;
    int count = 0;
    while (1)
    {
        if (waypoint == wanted)
            return;
        count++;
        waypoint = g_waypoints[waypoint].m_behind;
        if (waypoint == -1)
            break;
        if (count >= 5)
            break;
    }
    g_trafficCars[record].m_state = 0;
}

// Chooses the next state.
// FUNCTION: SPEL 0x0040da50
void DecideTraffic(int record)
{
    switch (g_trafficCars[record].m_state)
    {
    case 0:
        DecideWhileDriving(record);
        break;
    case 7:
    case 8:
        DecideMakeWay(record);
        break;
    case 9:
    case 10:
        DecideWhileChangingLane(record);
        break;
    case 1:
        DecideAtRedLight(record);
        break;
    case 2:
        break;
    case 3:
        DecideAfterHit(record);
        break;
    case 4:
        DecideOnPath9(record);
        break;
    case 5:
        DecideOnPath10(record);
        break;
    case 6:
        DecideOnBranch(record);
        break;
    default:
        FatalError("(%s):%d Traffic object has illegal state", SOURCE, 2127);
    }
}

// Does what belongs to the state.
// FUNCTION: SPEL 0x0040db10
void ActTraffic(int record)
{
    switch (g_trafficCars[record].m_state)
    {
    case 0:
        ActDrive(record);
        break;
    case 7:
    case 8:
        ActMakeWay(record);
        break;
    case 9:
    case 10:
        ActChangeLane(record);
        break;
    case 1:
        BrakeForLight(record);
        break;
    case 2:
        ActAfterTrigger44(record);
        break;
    case 3:
        ActHit(record);
        break;
    case 4:
        ActFollowPath9(record);
        break;
    case 5:
        ActFollowPath10(record);
        break;
    case 6:
        ActFollowBranch(record);
        break;
    default:
        FatalError("(%s):%d Traffic object has illegal state", SOURCE, 2172);
    }
}

// The handler of a car of the traffic. The sound is not used. The flag 0x2000 lets the car chase
// speeders like a police car; none of the words in traffic.ini sets it.
// FUNCTION: SPEL 0x0040dbd0
int HandleTraffic(int object)
{
    CSndSource source;
    int record = FindTraffic(object);
    if (record != -1)
    {
        float& sideSpeed = g_objects[object].m_sideSpeed;
        sideSpeed -= g_timing.GetUnk0x0c() * g_objects[object].m_sideSpeed * 20.0f;
        ActTraffic(record);
        DecideTraffic(record);
        if (g_trafficCars[record].m_flags & 0x2000)
            FindSpeeder(object);
        HandleTrafficLights(object, 1);
    }
    return 1;
}
