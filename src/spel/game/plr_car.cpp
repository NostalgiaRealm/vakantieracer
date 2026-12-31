// The player's car. Original file: RED\Game\prog\plr_car.cpp. The names are ours, except
// init_player_car, mesh_damage_collision_func, handle_mesh_damage and player_car_collision, which are in
// messages of the program.
#include <iostream>

// GLOBAL: SPEL 0x0054cf41
// _Ios_init

// GLOBAL: SPEL 0x0054cf40
// _Wios_init

#include <stdio.h>
#include <windows.h>

#include "../davisupportlib/format.h"
#include "../dxdraw/font.h"
#include "../dxdraw/initlib.h"
#include "../engine/collision.h"
#include "../engine/ifc_main.h"
#include "../engine/math3d.h"
#include "../engine/mesh.h"
#include "../engine/object.h"
#include "../engine/object3d.h"
#include "../engine/timing.h"
#include "../engine/waypoint.h"
#include "../inputlib/cinputmanager.h"
#include "ai.h"
#include "ai_main.h"
#include "ai_radio.h"
#include "car_data.h"
#include "car_main.h"
#include "car_parts.h"
#include "car_snd.h"
#include "car_trailer.h"
#include "car_whl.h"
#include "controls.h"
#include "events.h"
#include "gm_body.h"
#include "particles.h"
#include "plr_car.h"
#include "plr_main.h"
#include "settings.h"
#include "snd_main.h"
#include "vehicles.h"

const int HIT_COUNT = 3;

extern float g_rpm;                 // 0x005177d8
extern EngineSound g_unk0x0054cf48; // 0x0054cf48
extern int g_unk0x0054d034;         // 0x0054d034

int handle_basic_ai(int object);                                        // 0x00408e80
void UpdatePlaces();                                                    // 0x0040a650
void HandleRacerCollision(int object, int other);                       // 0x004109d0
void DrivePlayer(int object, float steer, float throttle, float brake); // 0x00417b50
int GetGear();                                                          // 0x004187f0
void TurnSteeredWheels(int object);                                     // 0x00423440
void MoveSky(float turn);                                               // 0x00432330
void MakeTwoClouds(Vector3 first, Vector3 second, Vector3 speed);       // 0x00433670
void UpdateTurboTime();                                                 // 0x0043c190
void FUN_0043c720();
void HandleTriggers(int object);                                        // 0x00477260
Vector3 TurnVector(Vector3 vector, int angle);                          // 0x0047a650

void FUN_0043b070();
void FUN_0043b080();
void InitPlayerSounds();
int player_handler(int object);
void handle_mesh_damage(int object, Collision* collision);
void InitHitSounds();
int GetHitDamage();
int player_car_collision(int object);

// The record of the player's car in g_aiStates, or -1.
// GLOBAL: SPEL 0x004fd618
int g_playerAi = -1;

// GLOBAL: SPEL 0x004fd61c
int g_turboSample = -1;

// GLOBAL: SPEL 0x00516e10
float g_unk0x00516e10 = 0.0f;

// GLOBAL: SPEL 0x00516e24
float g_unk0x00516e24 = 0.0f;

// GLOBAL: SPEL 0x0054ce18
float g_steer = 0.0f;

// GLOBAL: SPEL 0x0054ce1c
float g_throttle = 0.0f;

// GLOBAL: SPEL 0x0054ce24
int g_unk0x0054ce24 = 0;

// GLOBAL: SPEL 0x0054ce28
int g_unk0x0054ce28 = 0;

// Of a soft, a normal and a hard hit.
// GLOBAL: SPEL 0x0054ce2c
int g_hitSamples[HIT_COUNT][2] = {0};

// The object of what the car pulls. Nothing reads it.
// GLOBAL: SPEL 0x0054cfa4
int g_playerTrailer = 0;

// GLOBAL: SPEL 0x0054cfa8
float g_unk0x0054cfa8 = 0.0f;

// SCHUUR, Dutch for scrape. A soft hit plays it when the last hit was less than 0.3 seconds ago.
// GLOBAL: SPEL 0x0054cfac
int g_scrapeSample = 0;

// GLOBAL: SPEL 0x0054cfb0
int g_unk0x0054cfb0 = 0;

// GLOBAL: SPEL 0x0054cfb4
int g_slipSample = 0;

// The action CarHandbrake of the controls. AddForces also sets it when the race is not going on.
// GLOBAL: SPEL 0x0054cfb8
int g_handbrake = 0;

// GLOBAL: SPEL 0x0054cfbc
int g_turbo = 0;

// Set at a hit. Nothing reads it.
// GLOBAL: SPEL 0x0054cfc4
int g_unk0x0054cfc4 = 0;

// GLOBAL: SPEL 0x0054cfc8
int g_brake = 0;

// GLOBAL: SPEL 0x0054cfcc
int g_brakeLight = 0;

// GLOBAL: SPEL 0x0054cfd4
int g_unk0x0054cfd4 = 0;

// GLOBAL: SPEL 0x0054cfd8
int g_smokeTickTime = 0;

// GLOBAL: SPEL 0x0054cfdc
int g_isTurboHeard = 0;

// GLOBAL: SPEL 0x0054cfe0
int g_turboTickTime = 0;

// When the last hit was.
// GLOBAL: SPEL 0x0054cfe4
int g_hitTickTime = 0;

// The number of the player's object.
// GLOBAL: SPEL 0x0054cff0
int g_playerObject = 0;

// The car's record in g_carData.
// GLOBAL: SPEL 0x0054cff4
int g_playerCar = 0;

// GLOBAL: SPEL 0x0054cffc
int g_unk0x0054cffc = 0;

// GLOBAL: SPEL 0x0054d014
int g_playerChunk = 0;

// GLOBAL: SPEL 0x0054d018
PlayerMotion g_playerMotion;

// GLOBAL: SPEL 0x0054d040
int g_isDrivenByAi = 0;

// Nothing sets it.
// GLOBAL: SPEL 0x0054d044
float g_unk0x0054d044 = 0.0f;

// Set by trigger 9. Nothing reads it.
// GLOBAL: SPEL 0x0054d048
int g_isAtZeroChunk = 0;

// Set to 1 when a chase of the player starts and when it ends.
// GLOBAL: SPEL 0x0054d050
float g_unk0x0054d050 = 0;

// The upgrades of the car, 0 to 2.
// GLOBAL: SPEL 0x0054d0a0
int g_engineLevel = 0;

// GLOBAL: SPEL 0x0054d0a4
int g_tyreLevel = 0;

// GLOBAL: SPEL 0x0054d0a8
int g_turboLevel = 0;

// GLOBAL: SPEL 0x0054d0ac
int g_absLevel = 0;

// GLOBAL: SPEL 0x0054d0b0
int g_gearboxLevel = 0;

// GLOBAL: SPEL 0x0054d0b4
int g_injectionLevel = 0;

// init_player_car only matches when these are functions that the compiler copies into it.
inline int GetLeague()
{
    return g_league;
}

inline int GetStartChunk()
{
    return g_startChunk - g_playerPosition;
}

inline void SetSteer(float steer)
{
    g_steer = steer;
}

inline void SetThrottle(float throttle)
{
    g_throttle = throttle;
}

// Makes the car of the player, with its trailer and its loose parts, and reads how the cars of this league drive.
// FUNCTION: SPEL 0x00439fa0
void init_player_car()
{
    std::string name;
    std::string fileName;
    ConnectedTypes* connectedTypes = GetConnectedTypes();
    if (g_isCop)
    {
        name = std::string("COP");
        g_playerCar = g_vehicles.Find(name);
        if (g_playerCar == -1)
            FatalError("%s (%d) Could not find car %s", "D:\\Work\\RED\\Game\\prog\\plr_car.cpp", 114, name.c_str());
    }
    else
        name = FormatString("RACER_%d", g_playerCar);
    int type = g_vehicles.Get(name).m_type;
    g_copRadio.LoadCar(g_vehicles.Get(name));

    if (!g_stages[g_stage].m_isCity && GetStartChunk() <= 0)
        FatalError("(init_player_car) %s(%d) : Illegal start chunk %d with position %d",
                   "D:\\Work\\RED\\Game\\prog\\plr_car.cpp", 136, g_startChunk, g_playerPosition);
    if (!g_direction)
    {
        if (g_isBritish != 1)
            g_playerObject = MakeCar(name, g_startChunk - g_playerPosition, g_playerPosition & 1, 1, 1, player_handler,
                                     mesh_damage_collision_func, 1);
        else
            g_playerObject = MakeCar(name, g_startChunk - g_playerPosition, g_playerPosition & 1, 0, 1, player_handler,
                                     mesh_damage_collision_func, 1);
    }
    else
    {
        if (g_isBritish != 1)
            g_playerObject = MakeCar(name, g_startChunk - g_playerPosition, g_playerPosition & 1, 0, 1, player_handler,
                                     mesh_damage_collision_func, 1);
        else
            g_playerObject = MakeCar(name, g_startChunk - g_playerPosition, g_playerPosition & 1, 1, 1, player_handler,
                                     mesh_damage_collision_func, 1);
    }
    // The two are the same, also in the original.
    if (g_isCop)
        InitWheels(type, g_playerObject);
    else
        InitWheels(type, g_playerObject);

    switch (g_playerCar)
    {
    case 0:
        g_playerTrailer = MakeTrailer(g_playerObject, "Caravan");
        break;
    case 2:
        g_playerTrailer = MakeTrailer(g_playerObject, "Vouwwagen");
        break;
    case 4:
        g_playerTrailer = MakeTrailer(g_playerObject, "Jetski");
        break;
    }

    int waypoint = g_objects[g_playerObject].m_waypoint;
    int next = g_waypoints[waypoint].m_unk0x14;
    Log("cur: %d, next: %d\n", waypoint, next);
    SetPlayerObject(g_playerObject);
    g_objects[g_playerObject].m_unk0x18 |= 3;
    g_objects[g_playerObject].m_isHit = 0;
    connectedTypes->AddParts(g_playerObject, name, HandlePart);
    SetSteer(30.0f);
    SetThrottle(20.0f);
    g_isAtZeroChunk = 0;
    FUN_0043c720();

    fileName = FormatString("CARS%d.DAT", GetLeague());
    FILE* file = fopen(fileName.c_str(), "rb");
    if (file)
    {
        fread(g_aiCarData, sizeof(AiCarData), CAR_COUNT, file);
        fclose(file);
    }
    else
        FatalError("(init_player_car) %s(%d) : Could not open file %s",
                   "D:\\Work\\RED\\Game\\prog\\plr_car.cpp", 222, fileName.c_str());

    fileName = FormatString("PHYS%d.DAT", GetLeague());
    file = fopen(fileName.c_str(), "rb");
    if (file)
    {
        fread(g_carData, sizeof(CarData), CAR_COUNT, file);
        fclose(file);
    }
    else
        FatalError("(%s):%d Could not open file %s", "D:\\Work\\RED\\Game\\prog\\plr_car.cpp", 235, fileName.c_str());
    InitPlayerSounds();
    FUN_0043b070();
}

// Lets the computer drive the player's car. Nothing calls this one or the next.
// FUNCTION: SPEL 0x0043a630
void StartPlayerAi()
{
    int waypoint = g_objects[g_playerObject].m_waypoint;
    if (g_playerAi == -1)
    {
        AddAi(g_playerObject, 0, waypoint, 0);
        g_playerAi = g_objects[g_playerObject].m_ai;
    }
    g_aiStates[g_objects[g_playerObject].m_ai].m_waypoint = waypoint;
    g_objects[g_playerObject].m_unk0x5c = 0;
    g_isDrivenByAi = 1;
}

// FUNCTION: SPEL 0x0043a6c0
void StopPlayerAi()
{
    g_objects[g_playerObject].m_unk0x5c = 0;
    g_isDrivenByAi = 0;
}

// FUNCTION: SPEL 0x0043a6e0
void FUN_0043a6e0()
{
    if (g_unk0x00518aa0 == 1 || g_unk0x0054cfb0 == 1)
    {
        if (!g_unk0x0054cfd4)
            g_unk0x0054cfd4 = 1;
    }
    else if (g_unk0x0054cfd4)
        g_unk0x0054cfd4 = 0;
}

// FUNCTION: SPEL 0x0043a720
void UpdateSlipSound()
{
    if (!GetUnk0x81())
        return;

    CSndSource* source = g_sndEngine.m_sources.Get(g_slipSample);
    if (g_skid < 1)
    {
        if (source->IsPlaying())
            g_sndEngine.m_sources.Get(g_slipSample)->Stop();
    }
    else
    {
        int pitch = (g_skid - 1) * 4;
        int volume = g_skid * 5 + 60;
        if (volume > 100)
            volume = 100;
        source->SetVolume(volume);
        if (!source->IsPlaying())
            g_sndEngine.m_sources.Get(g_slipSample)->Play(1);
        source->SetPitch(pitch);
    }
}

// Smoke behind the car while it slips, at most ten times in a second. The brackets around a cosine
// matter for the order of the code.
// FUNCTION: SPEL 0x0043a7c0
void UpdateSlipping()
{
    UpdateSlipSound();
    if (g_skid >= 1)
    {
        int now = GetTickCount();
        if (now - g_smokeTickTime >= 100)
        {
            g_smokeTickTime = now;
            Vector3 left = GetSubObjectPosition(g_playerObject, 2);
            Vector3 right = GetSubObjectPosition(g_playerObject, 2);
            int angle = (int)g_objectTypes[g_objects[g_playerObject].m_type].m_angle;

            Vector3 place;
            place.x = Cosine(angle) * left.x - Sine(angle) * left.z;
            place.y = 3.0f;
            place.z = Sine(angle) * left.x + Cosine(angle) * left.z;
            float sideSpeed = g_objects[g_playerObject].m_sideSpeed * 0.6f;
            float forwardSpeed = g_objects[g_playerObject].m_speed * 0.6f;
            Vector3 speed;
            speed.x = Cosine(angle) * sideSpeed - Sine(angle) * forwardSpeed;
            speed.z = Sine(angle) * sideSpeed + Cosine(angle) * forwardSpeed;
            Vector3 first = g_playerMotion.m_position + place;
            speed.y = 0.0f;

            right.x = -right.x;
            place.x = Cosine(angle) * right.x - Sine(angle) * right.z;
            place.y = 3.0f;
            place.z = Sine(angle) * right.x + (Cosine(angle)) * right.z;
            Vector3 second = g_playerMotion.m_position + place;
            MakeTwoClouds(first, second, speed);
        }
    }
}

// FUNCTION: SPEL 0x0043a9d0
void UseTurbo(int object, int on)
{
    if (on)
    {
        int now = GetTickCount();
        if (now - g_turboTickTime >= 100)
        {
            g_turboTickTime = now;
            if (g_unk0x0054d00c > 0)
            {
                if (!g_sndEngine.m_sources.Get(g_turboSample)->IsPlaying() && !g_isTurboHeard)
                {
                    g_sndEngine.m_sources.Get(g_turboSample)->Play(0);
                    g_isTurboHeard = 1;
                }
                g_turbo = 1;
                g_unk0x0054d00c--;
            }
            else
                g_turbo = 0;
        }
    }
    else
    {
        g_sndEngine.m_sources.Get(g_turboSample)->Stop();
        g_isTurboHeard = 0;
        g_turbo = 0;
    }
}

// Moves the car of the player in each frame. The code only matches with the brackets around the
// argument of MoveSky and around the time that is added.
// FUNCTION: SPEL 0x0043aaa0
int player_handler(int object)
{
    g_playerMotion.m_velocity = g_objects[object].GetVelocity();
    if (g_objects[object].m_chunk != g_objects[object].m_unk0x34)
    {
        if (IsMovedForward(g_objects[object].m_chunk, g_objects[object].m_unk0x34) == 1)
            g_playerChunksDriven += ChunkDistance(g_objects[object].m_chunk, g_objects[object].m_unk0x34);
        else
            g_playerChunksDriven -= ChunkDistance(g_objects[object].m_chunk, g_objects[object].m_unk0x34);
    }
    g_unk0x0054cffc = g_objects[g_playerObject].m_speed * 3.6f;
    g_playerChunk = g_objects[object].m_chunk;
    g_playerMotion.m_position = g_objectTypes[g_objects[object].m_type].m_position;
    FUN_0043b080();
    FUN_0043a6e0();
    UpdateTurboTime();
    g_unk0x0054cf48.Update(GetGear(), (int)g_rpm, g_unk0x0054cffc);
    HandleTriggers(object);
    UpdatePlaces();
    HandleSteeredWheels(g_playerObject, g_brakeLight);

    if (g_isDrivenByAi)
    {
        handle_basic_ai(g_playerObject);
        g_objects[g_playerObject].m_sideSpeed = 0.0f;
        g_objects[g_playerObject].m_unk0xb4 = 0.0f;
        g_rpm = 0.0f;
        g_skid = 0;
        g_objectTypes[g_objects[object].m_type].m_roll = 0.0f;
    }
    else if (!g_unk0x0054d034)
    {
        g_rpm = 0.0f;
        g_skid = 0;
        g_objects[g_playerObject].m_sideSpeed = 0.0f;
        g_objects[g_playerObject].m_unk0xb4 = 0.0f;
        g_objects[g_playerObject].m_speed = 0.0f;
        g_objects[g_playerObject].m_turnSpeed = 0.0f;
    }
    else if (g_unk0x0054cbb2)
    {
        GetControls()->HandleInput(object);
        MoveSky((Cosine((int)g_objectTypes[g_objects[object].m_type].m_angle)));
        switch (GetControls()->m_kind)
        {
        case CONTROLS_KEYBOARD:
        case CONTROLS_JOYSTICK:
            g_unk0x0054cfa8 = 3.0f;
            g_unk0x00516e24 = 5.0f;
            g_unk0x00516e10 = 25.0f;
            break;
        case CONTROLS_ANALOG_JOYSTICK:
        case 4:
            g_unk0x0054cfa8 = 3.0f;
            g_unk0x00516e24 = 3.0f;
            g_unk0x00516e10 = 20.0f;
            break;
        }
        if (!g_steeringModel)
        {
            float brake = g_brake;
            float throttle = g_throttle;
            float steer = g_steer;
            DrivePlayer(object, steer, throttle, brake);
        }
        else
        {
            float power = -(abs((int)g_objects[object].m_speed) * (g_unk0x0054cfa8 / g_unk0x0054d044));
            PrintText(0, 10, 430, "%3.3f",
                      (powf(2.71828f, power) * (g_unk0x00516e10 - g_unk0x00516e24) + g_unk0x00516e24) *
                          (g_steer - 30.0f) * PI * (1.0f / 5400.0f));
        }
        TurnSteeredWheels(object);
        g_unk0x0054d050 += (g_timing.GetUnk0x0c());
        if (GetInputManager()->IsCommandIncreasing("CM_KEYB_T", "Keyboard0"))
            g_copRadio.Say(9, g_playerObject);
    }
    return 1;
}

// FUNCTION: SPEL 0x0043b030
void InitPlayerSounds()
{
    g_unk0x0054ce24 = -1;
    g_unk0x0054ce28 = -1;
    g_turboSample = FindSample("TURBO");
    g_slipSample = FindSample("SLIP");
    InitHitSounds();
}

// FUNCTION: SPEL 0x0043b070
void FUN_0043b070()
{
}

// FUNCTION: SPEL 0x0043b080
void FUN_0043b080()
{
}

// FUNCTION: SPEL 0x0043b090
void FUN_0043b090()
{
}

// Bends the part of a car's mesh where it was hit, at most once in a frame. The names of the variables with l_ are
// in the messages. The message for the middle of the object misses a comma, a bug of the original.
// FUNCTION: SPEL 0x0043b0a0
void handle_mesh_damage(int object, Collision* collision)
{
    int corners[4] = {0, 1, 5, 4};
    float l_x_max;
    float l_x_min;
    float l_z_max;
    float l_z_min;

    Log("Entering handle_mesh_damage(%d).\n", object);
    if (g_objects[object].m_unk0xdc == -1)
    {
        Log("Object has no damage frames, returning...\n");
        return;
    }

    Log("Checking for previous update in current frame...\n");
    if (g_objects[object].m_unk0xd8 != g_frame)
    {
        Log("Storing current frame number.\n");
        g_objects[object].m_unk0xd8 = g_frame;
        Log("Getting original mesh.\n");
        int mesh = g_objects[object].m_unk0xdc;
        Log("Finding edges.\n");
        for (int i = 0; i < 4; i++)
        {
            Vector3 corner = g_meshes[mesh].m_bounds.m_corners[corners[i]];
            if (corner.x > 0.0f)
                l_x_max = corner.x;
            else
                l_x_min = corner.x;
            if (corner.z > 0.0f)
                l_z_max = corner.z;
            else
                l_z_min = corner.z;
        }
        Log("Edges: l_x_max = %f, l_x_min = %f, l_z_max = %f, l_z_min = %f.\n", l_x_max, l_x_min, l_z_max, l_z_min);

        Log("Other stuff.\n");
        Log("Collision point: x = %f, z = %f.\n", collision->m_place.x, collision->m_place.z);
        int l_width_zone = 0;
        if (collision->m_place.x * 10.0f > l_x_max * 0.6f)
            l_width_zone = 1;
        if (collision->m_place.x * 10.0f < l_x_min * 0.6f)
            l_width_zone = -1;
        int l_height_zone = 0;
        if (collision->m_place.z * 10.0f > l_z_max * 0.6f)
            l_height_zone = 1;
        if (collision->m_place.z * 10.0f < l_z_min * 0.6f)
            l_height_zone = -1;
        int l_zone = l_width_zone * 10 + l_height_zone;
        Log("l_width_zone = %d, l_height_zone = %d, l_zone = %d.\n", l_width_zone, l_height_zone, l_zone);

        float damage = GetHitDamage() * 0.01f;
        Log("Determining area.\n");
        Log("l_zone = %d.\n", l_zone);
        int region;
        switch (l_zone)
        {
        case -11:
            Log("l_zone = %d.\n", l_zone);
            region = 5;
            damage *= 0.5f;
            break;
        case -10:
            Log("l_zone = %d.\n", l_zone);
            region = 6;
            damage *= 0.5f;
            break;
        case -9:
            Log("l_zone = %d.\n", l_zone);
            region = 7;
            damage *= 0.5f;
            break;
        case -1:
            Log("l_zone = %d.\n", l_zone);
            region = 4;
            damage *= 0.5f;
            break;
        case 0:
            Log("l_zone = %d.\n", l_zone);
            FatalError("%s(%d): Impossible collision! (Center of object)." "D:\\Work\\RED\\Game\\prog\\plr_car.cpp", 974);
            break;
        case 1:
            Log("l_zone = %d.\n", l_zone);
            region = 0;
            damage *= 0.5f;
            break;
        case 9:
            Log("l_zone = %d.\n", l_zone);
            region = 3;
            damage *= 0.5f;
            break;
        case 10:
            Log("l_zone = %d.\n", l_zone);
            region = 2;
            damage *= 0.5f;
            break;
        case 11:
            Log("l_zone = %d.\n", l_zone);
            region = 1;
            damage *= 0.5f;
            break;
        default:
            Log("l_zone = %d.\n", l_zone);
            FatalError("%s(%d): Something went really wrong here! (l_zone = %d)", "D:\\Work\\RED\\Game\\prog\\plr_car.cpp", 1000, l_zone);
            break;
        }

        Log("Applying regional damage to object %d, region %d, level %d.\n", object, region, 0);
        if (object == g_playerObject)
        {
            g_playerDamageValues[region] += damage;
            int level = g_objects[object].GetDamageLevelCount() * g_playerDamageValues[region];
            g_objects[object].SetDamageMesh(region, level);
            g_playerDamageMeshes[region] = level;
        }
        else if (g_hasOpponents)
        {
            int i;
            for (i = 0; i < g_opponentCount; i++)
                if (g_racers[i].m_object == object)
                    break;
            if (i != g_opponentCount)
            {
                g_racers[i].m_damageValues[region] += damage;
                int level = g_objects[object].GetDamageLevelCount() * g_racers[i].m_damageValues[region];
                g_objects[object].SetDamageMesh(region, level);
                g_racers[i].m_damageMeshes[region] = level;
            }
        }
    }
}

// The place of a hit is kept ten times as small. As an expression in the next function this does not match.
inline Vector3 ToObjectScale(const Vector3& place)
{
    return place * 10.0f;
}

// Makes of a collision the one that the other object sees: the two change places, and the place of
// the hit is turned and moved to the other one. The brackets around two arguments of Log matter for
// the order of the code.
// FUNCTION: SPEL 0x0043b5d0
void InvertCollision(Collision* inverted, Collision* collision)
{
    Log("-> Inverting collision structure.\n");
    *inverted = *collision;
    Log("Source: object1 = %d, object 2 = %d.\n", collision->m_object, collision->m_other);
    inverted->m_object = collision->m_other;
    inverted->m_other = collision->m_object;

    Vector3 place = ToObjectScale(collision->m_place);
    Log("Source: point = (%f, %f, %f).\n", place.x, place.y, place.z);
    Log("Object1 y-angle = %f.\n", (g_objectTypes[g_objects[collision->m_object].m_type].m_angle));
    Vector3 turned = TurnVector(place, (int)g_objectTypes[g_objects[collision->m_object].m_type].m_angle);
    Log("Rotating: vector = (%f, %f, %f).\n", turned.x, turned.y, turned.z);
    turned += g_objectTypes[g_objects[collision->m_object].m_type].m_position;
    Log("Translating: position = (%f, %f, %f), vector = (%f, %f, %f).\n",
        g_objectTypes[g_objects[collision->m_object].m_type].m_position.x,
        g_objectTypes[g_objects[collision->m_object].m_type].m_position.y,
        g_objectTypes[g_objects[collision->m_object].m_type].m_position.z, turned.x, turned.y, turned.z);
    turned -= g_objectTypes[g_objects[collision->m_other].m_type].m_position;
    Log("Translating: position2 = (%f, %f, %f), vector = (%f, %f, %f).\n",
        (g_objectTypes[g_objects[collision->m_other].m_type].m_position.x),
        g_objectTypes[g_objects[collision->m_other].m_type].m_position.y,
        g_objectTypes[g_objects[collision->m_other].m_type].m_position.z, turned.x, turned.y, turned.z);
    Vector3 back = TurnVector(turned, (int)-g_objectTypes[g_objects[collision->m_other].m_type].m_angle);
    Log("Rotating: angle = %f, vector = (%f, %f, %f).\n",
        -g_objectTypes[g_objects[collision->m_other].m_type].m_angle, turned.x, turned.y, turned.z);
    inverted->m_place = back * 0.1f;
}

// What a car does when it hits something. The game keeps the hit itself in g_collision.
// FUNCTION: SPEL 0x0043b980
int mesh_damage_collision_func(int object)
{
    float strength = g_league + 1.0f;
    float maximum = 1.5f / strength;

    int car = FindTraffic(g_collision.m_object);
    if (car != -1)
    {
        g_trafficCars[car].m_state = 3;
        g_trafficCars[car].m_timer = 2.0f;
        g_objects[g_collision.m_object].m_unk0x5c = 0;
    }
    car = FindTraffic(g_collision.m_other);
    if (car != -1)
    {
        g_trafficCars[car].m_state = 3;
        g_trafficCars[car].m_timer = 2.0f;
        g_objects[g_collision.m_other].m_unk0x5c = 0;
    }

    int record = FindAiRecord(g_collision.m_object);
    if (record != -1)
    {
        if (g_collision.m_other == g_playerObject)
        {
            g_aiRecords[record].m_unk0x64 = 0.0003f / strength * g_hitForce;
            if (g_aiRecords[record].m_unk0x64 > maximum)
                g_aiRecords[record].m_unk0x64 = maximum;
        }
        HandleRacerCollision(g_collision.m_object, g_collision.m_other);
    }
    record = FindAiRecord(g_collision.m_other);
    if (record != -1)
    {
        if (g_collision.m_object == g_playerObject)
        {
            g_aiRecords[record].m_unk0x64 = 0.0003f / strength * g_hitForce;
            if (g_aiRecords[record].m_unk0x64 > maximum)
                g_aiRecords[record].m_unk0x64 = maximum;
        }
        HandleRacerCollision(g_collision.m_other, g_collision.m_object);
    }

    Log("\nEntering -> mesh_damage_collision_func(%d).\n", object);
    if (!g_collision.m_isHit)
        FatalError("%s(%d) :collision not active error\n", "D:\\Work\\RED\\Game\\prog\\plr_car.cpp", 1171);
    switch (g_collision.m_isBetweenObjects)
    {
    case 0:
        Log("World-type collision.\n");
        Log("Handling damage for object %d.\n", object);
        handle_mesh_damage(object, &g_collision);
        Log("Passing control to player_car_collision.\n");
        if (g_collision.m_object == g_playerObject)
            player_car_collision(g_playerObject);
        break;
    case 1:
        Log("Object-type collision.\n");
        Log("Struct.object1 = %d, Struct.object2 = %d.\n", g_collision.m_object, g_collision.m_other);
        if (g_objects[g_collision.m_object].m_unk0x70 == mesh_damage_collision_func)
        {
            Log("Handling damage for object1 [%d].\n", object);
            handle_mesh_damage(g_collision.m_object, &g_collision);
        }
        if (g_objects[g_collision.m_other].m_unk0x70 == mesh_damage_collision_func)
        {
            Collision inverted;
            Log("Object2 has collision function...\n");
            InvertCollision(&inverted, &g_collision);
            Log("Handling damage for object2 [%d].\n", g_collision.m_other);
            handle_mesh_damage(g_collision.m_other, &inverted);
        }
        Log("Passing control to player_car_collision.\n");
        if (g_collision.m_object == g_playerObject || g_collision.m_other == g_playerObject)
            player_car_collision(g_playerObject);
        break;
    }
    Log("Returning.\n");
    return 1;
}

// Nothing calls it.
// FUNCTION: SPEL 0x0043bc90
int CheckPlayerHit()
{
    if (!g_collision.m_isHit)
        FatalError("%s(%d) :collision not active error\n", "D:\\Work\\RED\\Game\\prog\\plr_car.cpp", 1231);
    if (g_collision.m_object == g_playerObject || g_collision.m_other == g_playerObject)
        player_car_collision(g_playerObject);
    return 1;
}

// FUNCTION: SPEL 0x0043bce0
void InitHitSounds()
{
    const char* names[HIT_COUNT][2] = {
        {"SOFT_CAR_HIT1", "SOFT_CAR_HIT2"},
        {"MID_CAR_HIT1", "MID_CAR_HIT2"},
        {"HARD_CAR_HIT1", "HARD_CAR_HIT2"},
    };

    g_scrapeSample = FindSample("SCHUUR");
    for (int i = 0; i < HIT_COUNT; i++)
        for (int j = 0; j < 2; j++)
            g_hitSamples[i][j] = FindSample(names[i][j]);
}

// Within 0.3 seconds of the last hit only a soft one against the rail is heard, as a scrape.
// FUNCTION: SPEL 0x0043bd60
void PlayHitSound()
{
    int force = g_hitForce;
    if (GetTickCount() - g_hitTickTime < 300)
    {
        if (force < 18000 && !g_collision.m_isBetweenObjects)
            g_sndEngine.m_sources.Get(g_scrapeSample)->Play(0);
    }
    else
    {
        int sample;
        if (force < 18000)
            sample = g_hitSamples[0][rand() % 2];
        else if (force < 25000)
            sample = g_hitSamples[1][rand() % 2];
        else
            sample = g_hitSamples[2][rand() % 2];
        g_sndEngine.m_sources.Get(sample)->Play(0);
    }
    g_hitTickTime = GetTickCount();
}

// FUNCTION: SPEL 0x0043be20
int GetHitDamage()
{
    int force = g_hitForce;
    if (force < 8000)
        return 0;
    if (force > 35000)
        force = 35000;
    int percentage = force * (1.0f / 350.0f);
    int maximum;
    if (g_unk0x0054cbc6 == 1)
        maximum = 12;
    else
        maximum = 6;
    int damage = (maximum * 0.01f) * percentage;
    if (damage < 0)
        damage = 0;
    if (damage > maximum)
        damage = maximum;
    return damage;
}

// That this is player_car_collision is likely: mesh_damage_collision_func names it just before this call.
// FUNCTION: SPEL 0x0043bea0
int player_car_collision(int object)
{
    PlayHitSound();
    int damage = GetHitDamage();
    AddUnk0x0054cff8(damage);
    if (damage == 0)
        StartSparks(object, object);
    else
    {
        StartSparks(object, object);
        StartSparks(object, object);
        StartSparks(object, object);
        StartSparks(object, object);
    }
    Vector3 velocity = g_objects[object].GetVelocity();
    g_objects[object].GetVelocity() = g_playerMotion.m_velocity;
    StartCarParts(object, object);
    g_objects[object].GetVelocity() = velocity;
    g_unk0x0054cfc4 = 1;
    return 1;
}

// Nothing calls it.
// FUNCTION: SPEL 0x0043c040
void CheckRange(const char* file, int line, int value, int minimum, int maximum)
{
    if (value < minimum || value > maximum)
        FatalError("%s (%d) incorrect value set\nvalue=%d, (min_value:%d, max_value:%d)!", file, line, value,
                   minimum, maximum);
}
