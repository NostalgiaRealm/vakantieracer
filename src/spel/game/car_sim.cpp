// How the cars drive: the computer's cars, and the forces on the player's car. The names are ours.
// Original file: a source between RED\Game\prog\car_data.cpp and Car_main.cpp. Its name is not
// known, so ours is a guess.
#include <iostream>

// GLOBAL: SPEL 0x00516e21
// _Ios_init

// GLOBAL: SPEL 0x00516e20
// _Wios_init

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "../dxdraw/inifile.h"
#include "../dxdraw/pal.h"
#include "../dxdraw/rcpcx.h"
#include "../engine/ifc_main.h"
#include "../engine/math3d.h"
#include "../engine/mesh.h"
#include "../engine/object.h"
#include "../engine/rd_main.h"
#include "../engine/texture.h"
#include "../engine/timing.h"
#include "../engine/waypoint.h"
#include "ai.h"
#include "car_data.h"
#include "plr_car.h"
#include "settings.h"

void AddForces(int object, float throttle, float brake, float steer); // 0x00419360
void TweakPlayer();                                                   // 0x00421f70
void TweakRacers();                                                   // 0x00422b00

// In radians. A macro, because the code does not read TWO_PI here.
#define FULL_TURN 6.2831855f

// How much the player's car skids, 0 to 10.
// GLOBAL: SPEL 0x00516e14
int g_skid = 0;

// GLOBAL: SPEL 0x00516e28
AiCarData g_aiCarData[CAR_COUNT] = {0};

// GLOBAL: SPEL 0x005177d8
float g_rpm = 0;

// GLOBAL: SPEL 0x005177e0
CarData g_carData[CAR_COUNT] = {0};

// From the units of an angle, 4096 in a circle, to radians.
// GLOBAL: SPEL 0x004f37b0
float g_angleScale = 0.0015339807f;

// GLOBAL: SPEL 0x004f37b4
float g_gearRatios[6] = {8.7f, 4.9f, 3.7f, 2.5f, 2.0f, 1.6f};

// GLOBAL: SPEL 0x00518aa0
int g_unk0x00518aa0 = 0;

// Whether the player's car has braked until it stood still.
// GLOBAL: SPEL 0x00518aa4
bool g_isStopped = 0;

// GLOBAL: SPEL 0x00518aa5
bool g_hasExtraForce = 0;

// GLOBAL: SPEL 0x00518aa8
float g_extraForce = 0;

// GLOBAL: SPEL 0x00518aac
int g_gear = 0;

// GLOBAL: SPEL 0x00518ab0
float g_odometer = 0;

// How long the player's car slides, up to 1 second.
// GLOBAL: SPEL 0x00518ab4
float g_slideTime = 0;

// How long the wheels of the player's car spin while it stands still.
// GLOBAL: SPEL 0x00518ab8
float g_burnoutTime = 0;

// GLOBAL: SPEL 0x00518abc
float g_unk0x00518abc = 0;

// GLOBAL: SPEL 0x00518ac0
float g_slideSpeed = 0;

// GLOBAL: SPEL 0x00518ac4
float g_unk0x00518ac4 = 0;

// The direction of the player's car when it started to slide.
// GLOBAL: SPEL 0x00518ac8
float g_slideStart = 0;

// GLOBAL: SPEL 0x00518acc
bool g_isSliding = 0;

inline float& AiCarData::GetAcceleration(int gear)
{
    return m_acceleration[g_gearboxLevel][gear];
}

inline float& AiCarData::GetMaxSpeed(int gear)
{
    return m_maxSpeed[g_gearboxLevel][gear];
}

// Gives the acceleration of the player's car in this gear, and how far it is to that gear's top speed.
// The turbo also lifts the nose of the car.
// FUNCTION: SPEL 0x004168a0
float GetPlayerAcceleration(int object, int gear, float* part)
{
    float speed = g_objects[object].m_speed;
    float bonus;
    if (g_engineLevel)
        bonus = 4.0f;
    else
        bonus = 0.0f;
    speed /= g_aiCarData[g_playerCar].GetMaxSpeed(gear) + bonus;
    *part = speed;
    float acceleration = (1.0f - speed) * g_aiCarData[g_playerCar].GetAcceleration(gear);
    g_rpm = (float)fabs(speed) * 8200.0f + 800.0f;
    if (g_turbo)
    {
        if (g_objects[object].m_speed > 0.0f)
            g_objects[object].TurnUp(500.0f);
        acceleration += 0.05f;
    }
    return acceleration;
}

// Gives the acceleration of an AI car in its gear, and how far it is to that gear's top speed.
// FUNCTION: SPEL 0x004169a0
float GetAiAcceleration(int record, float* part)
{
    int car = g_aiRecords[record].m_car;
    int gear = g_aiRecords[record].m_gear;
    float speed = g_objects[g_aiRecords[record].m_object].m_speed / g_aiCarData[car].m_maxSpeed[1][gear];
    *part = speed;
    return (1.0f - speed) * g_aiCarData[car].m_acceleration[1][gear];
}

// Lets an AI car roll back to level like a spring, and shakes it more when it drives faster.
// FUNCTION: SPEL 0x00416a00
void RollCar(int object)
{
    float force = g_objects[object].m_rollSpeed * -3.0f -
                  g_objectTypes[g_objects[object].m_type].m_roll * 3.0f;
    float& speed = g_objects[object].m_rollSpeed;
    speed += g_timing.GetUnk0x0c() * force;
    float& angle = g_objectTypes[g_objects[object].m_type].m_roll;
    angle += g_timing.GetUnk0x0c() * g_objects[object].m_rollSpeed;
    if (rand() % 10 < 5)
    {
        float& shake = g_objects[object].m_rollSpeed;
        shake += g_timing.GetUnk0x0c() * g_objects[object].m_speed * 4.0f;
    }
    else
    {
        float& shake = g_objects[object].m_rollSpeed;
        shake -= g_timing.GetUnk0x0c() * g_objects[object].m_speed * 4.0f;
    }
}

// The same for the pitch.
// FUNCTION: SPEL 0x00416b10
void PitchCar(int object)
{
    float force = g_objects[object].m_pitchSpeed * -3.0f -
                  g_objectTypes[g_objects[object].m_type].m_pitch * 3.0f;
    float& speed = g_objects[object].m_pitchSpeed;
    speed += g_timing.GetUnk0x0c() * force;
    float& angle = g_objectTypes[g_objects[object].m_type].m_pitch;
    angle += g_timing.GetUnk0x0c() * g_objects[object].m_pitchSpeed;
    if (rand() % 10 < 5)
    {
        float& shake = g_objects[object].m_pitchSpeed;
        shake += g_timing.GetUnk0x0c() * g_objects[object].m_speed * 4.0f;
    }
    else
    {
        float& shake = g_objects[object].m_pitchSpeed;
        shake -= g_timing.GetUnk0x0c() * g_objects[object].m_speed * 4.0f;
    }
}

// Lifts a car that is more than 1 below the road and turns its vertical speed around. Gives the height of the
// road there. Nothing calls it.
// FUNCTION: SPEL 0x00416c20
float KeepAboveRoad(int object)
{
    int index, kind, triangle;
    g_chunks[g_objects[object].m_chunk].FindTriangle(g_objectTypes[g_objects[object].m_type].m_position, &index, &kind,
                                                     &triangle);
    int chunk = g_chunkOrder[g_objects[object].m_chunk];
    // The parentheses give the order of the original.
    float height =
        (g_chunks[chunk].GetTriangleHeight(g_objectTypes[g_objects[object].m_type].m_position, kind, triangle));
    float& y = g_objectTypes[g_objects[object].m_type].m_position.y;
    float lowest = height - 1.0f;
    if (y < lowest)
    {
        y = lowest;
        g_objects[object].m_unk0xb4 = -g_objects[object].m_unk0xb4;
    }
    return height;
}

// Changes the vertical speed of a car towards the height of the road just ahead of it, as on a spring.
// The skid value of the player's car becomes 0 while the car is more than 2 above the road.
// FUNCTION: SPEL 0x00416d50
void PutOnGround(int object)
{
    Vector3 position = g_objectTypes[g_objects[object].m_type].m_position;
    Vector3 velocity = g_objects[object].GetVelocity();
    float angle = g_objectTypes[g_objects[object].m_type].m_angle;
    Vector3 way;
    way.x = Cosine(angle) * velocity.x - Sine(angle) * velocity.z;
    way.z = Cosine(angle) * velocity.z + Sine(angle) * velocity.x;
    position.x += (g_timing.GetUnk0x0c() * way.x) * 10.0f;
    position.z += (g_timing.GetUnk0x0c() * way.z) * 10.0f;
    int chunk = g_road.FindChunk(g_objects[object].m_chunk, position);
    chunk = g_chunkOrder[chunk];
    float height = g_chunks[chunk].GetHeight(position.x, position.z);
    float force = g_objects[object].m_unk0xb4 * -3.0f - (position.y - height) * 3.0f;
    float& speed = g_objects[object].m_unk0xb4;
    speed += g_timing.GetUnk0x0c() * force;
    if (height + 2.0f < position.y && object == g_playerObject)
        g_skid = 0;
}

// The speed and the gear of the player's car, in the simple way.
// FUNCTION: SPEL 0x00416f00
void DrivePlayer(int object, float throttle, float brake)
{
    int lastGear = 4 + (g_gearboxLevel != 0);
    float time = g_timing.GetUnk0x0c();
    if (throttle == 0.0f)
    {
        if (g_objects[object].m_speed < 0.0f)
        {
            g_objects[object].m_speed += time * g_aiCarData[g_playerCar].m_friction;
            if (g_objects[object].m_speed > 0.0f)
                g_objects[object].m_speed = 0.0f;
        }
        else
        {
            g_objects[object].m_speed -= time * g_aiCarData[g_playerCar].m_friction;
            if (g_objects[object].m_speed < 0.0f)
                g_objects[object].m_speed = 0.0f;
        }
    }
    if (throttle > 0.0f)
        g_isStopped = false;
    float part;
    float speed = g_objects[object].m_speed;
    float acceleration = GetPlayerAcceleration(object, g_gear, &part);
    if (g_objects[object].m_speed > 1.0f)
    {
        if (part > g_aiCarData[g_playerCar].m_gearUp && g_gear < lastGear)
        {
            g_gear++;
            acceleration = GetPlayerAcceleration(object, g_gear, &part);
        }
        if (part < g_aiCarData[g_playerCar].m_gearDown && g_gear > 0)
        {
            g_gear--;
            acceleration = GetPlayerAcceleration(object, g_gear, &part);
        }
    }
    float brakePower = g_aiCarData[g_playerCar].m_brakePower;
    if (brakePower > 0.0f)
        brakePower = -brakePower;
    if (g_absLevel)
        brakePower -= 0.5f;
    if (g_handbrake)
    {
        acceleration = 0.0f;
        brakePower = 0.0f;
    }
    g_objects[object].m_speed = (acceleration * throttle + brakePower * brake) * time + speed;
    if (brake > 0.0f)
    {
        g_unk0x00518aa0 = 1;
        if (fabs(g_objects[object].m_speed) < 0.4f && !g_isStopped)
        {
            g_objects[object].m_speed = 0.0f;
            g_isStopped = true;
        }
        brake = brake * g_objects[object].m_speed;
        if (brake > 1000.0f)
            brake = 1000.0f;
        float& pitch = g_objects[object].m_pitchSpeed;
        pitch -= g_timing.GetUnk0x0c() * brake * 0.5f;
    }
    else
        g_unk0x00518aa0 = 0;
    if (g_objects[object].m_speed <= 0.0f)
    {
        g_unk0x00518aa0 = 0;
        g_rpm = 800.0f;
    }
    if (g_objects[object].m_speed < 0.0f && throttle > 0.0f)
        g_unk0x00518aa0 = 1;
    if (g_objects[object].m_speed < -13.333f)
        g_objects[object].m_speed = -13.333f;
}

// Turns the player's car, like SteerWhileSliding does for the computer's cars. With the handbrake on and the
// throttle open a car that stands still spins its wheels, and shoots away when the handbrake goes off.
// Nothing calls it.
// FUNCTION: SPEL 0x00417260
void SteerPlayer(int object, float steer, float throttle)
{
    float time = g_timing.GetUnk0x0c();
    float value;
    if ((!g_handbrake || g_unk0x00518abc <= 0.0f) && g_burnoutTime == 0.0f)
    {
        value = g_objects[object].m_turnSpeed;
        g_objects[object].m_turnSpeed = value - (value * 10.0f) * time;
    }
    if (g_handbrake && g_objects[object].m_speed == 0.0f && throttle > 80.0f)
    {
        float swing = (float)sin(g_burnoutTime * FULL_TURN);
        if (g_burnoutTime <= 4.0f)
            throttle = (g_burnoutTime * 0.1f) * swing;
        else
            throttle = swing * 0.4f;
        g_burnoutTime += (g_timing.GetUnk0x0c()); // the parentheses give the order of the original
        g_objects[object].m_turnSpeed += throttle;
    }
    else
    {
        if (g_burnoutTime != 0.0f && throttle > 0.0f)
        {
            g_objects[object].m_speed = (g_burnoutTime * 0.25f) *
                                        g_aiCarData[g_playerCar].m_maxSpeed[g_gearboxLevel][1] * throttle * 0.01f;
            if (g_objects[object].m_speed > g_aiCarData[g_playerCar].m_maxSpeed[g_gearboxLevel][1])
                g_objects[object].m_speed = g_aiCarData[g_playerCar].m_maxSpeed[g_gearboxLevel][1];
        }
        g_burnoutTime = 0.0f;
    }
    if (!g_handbrake)
    {
        g_unk0x00518ac4 = 0.0f;
        g_slideStart = 0.0f;
        g_slideTime = 0.0f;
        float drag;
        if (g_tyreLevel)
            drag = g_objects[object].m_sideSpeed * 10.0f;
        else
            drag = g_objects[object].m_sideSpeed * 5.0f;
        float& sideSpeed = g_objects[object].m_sideSpeed;
        sideSpeed -= drag * time;
    }
    float steerSpeed;
    if (fabs(g_objects[object].m_speed) < 2.0 && fabs(g_objects[object].m_sideSpeed) < 2.0)
        steerSpeed = (float)sin(fabs(PI * g_objects[object].m_speed * 0.25f)) * g_aiCarData[g_playerCar].m_steerSpeed;
    else
        steerSpeed = g_aiCarData[g_playerCar].m_steerSpeed;
    float speed = g_objects[object].m_speed * 50.0f;
    float angle = ((float)(steer * 0.5) * FULL_TURN) / 360.0f;
    if (angle > FULL_TURN)
        angle -= FULL_TURN;
    else if (angle < 0.0f)
        angle += FULL_TURN;
    float turn = speed * (sin(angle) * g_angleScale) * time + g_angleScale * steerSpeed * time * steer;
    float change = turn;
    if (turn > FULL_TURN)
        turn -= FULL_TURN;
    else if (turn < 0.0f)
        turn += FULL_TURN;
    int heading = (int)g_objectTypes[g_objects[object].m_type].m_angle % 4096;
    if (heading < 0)
        heading += 4096;
    float direction = (heading / 4096.0f) * FULL_TURN;
    if (!g_handbrake && g_slideTime == 0.0f)
    {
        if (g_isSliding && fabs(g_objects[object].m_sideSpeed) < 3.0)
            g_isSliding = false;
        float factor = 10.0 - fabs(g_objects[object].m_speed) * 0.15f;
        if (factor < 2.5f)
            factor = 2.5f;
        if (turn > 0.0f && turn < FULL_TURN)
        {
            g_skid = (int)fabs((float)sin(turn) * 20.0f);
            if (g_skid > 10)
                g_skid = 10;
            if (g_objects[object].m_speed < 10.0f && g_skid)
            {
                g_skid = 5;
                if (g_objects[object].m_speed < 0.0f)
                    g_objects[object].m_turnSpeed += factor * change;
                else
                    g_objects[object].m_turnSpeed -= factor * change;
                value = g_objects[object].m_speed;
                g_objects[object].m_speed = value - (value * 2.0f) * time;
                float& roll = g_objectTypes[g_objects[object].m_type].m_roll;
                roll += g_timing.GetUnk0x0c() * g_aiCarData[g_playerCar].m_rollRate * steer;
            }
            else
            {
                if (g_objects[object].m_speed < 0.0f)
                    g_objects[object].m_turnSpeed += factor * change * 3.0f;
                else
                    g_objects[object].m_turnSpeed -= factor * change;
                if (fabs(steer) > 20.0)
                {
                    value = g_objects[object].m_speed;
                    g_objects[object].m_speed = value - (0.25f - g_objects[object].m_speed * 0.0015f) * value * time;
                }
                float& roll = g_objectTypes[g_objects[object].m_type].m_roll;
                roll -= g_timing.GetUnk0x0c() * g_aiCarData[g_playerCar].m_rollRate * steer;
            }
        }
        else
        {
            g_skid = 0;
            if (g_objects[object].m_speed < 0.0f)
                g_objects[object].m_turnSpeed += (g_objects[object].m_speed * -0.05f) * factor * change * 3.0f;
            else
                g_objects[object].m_turnSpeed -= factor * change;
            float& roll = g_objectTypes[g_objects[object].m_type].m_roll;
            roll += g_timing.GetUnk0x0c() * g_aiCarData[g_playerCar].m_rollRate * steer;
        }
        if (g_objects[object].m_speed < 1.0f)
            g_skid = 0;
        float part = g_objects[object].m_turnSpeed;
        part *= time;
        float sideSpeed = (float)(cos(part) * g_objects[object].m_sideSpeed -
                                  sin(part) * g_objects[object].m_speed);
        if (g_tyreLevel)
            g_objects[object].m_sideSpeed = sideSpeed;
        else
            g_objects[object].m_sideSpeed = sideSpeed * 0.8f;
    }
    else
    {
        g_isSliding = true;
        if (g_slideStart == 0.0f)
            g_slideStart = direction;
        g_slideSpeed = (float)sqrt(g_objects[object].m_sideSpeed * g_objects[object].m_sideSpeed +
                                   g_objects[object].m_speed * g_objects[object].m_speed);
        if (g_slideSpeed > 1.0f)
        {
            change = (float)sin(g_slideSpeed * PI * 0.004f) * (g_slideTime * steer * 0.09f) * 0.5f;
            if (g_objects[object].m_speed < 0.0f && g_isStopped)
                g_objects[object].m_turnSpeed = change;
            else
                g_objects[object].m_turnSpeed = -change;
            if (steer != 0.0f)
            {
                g_slideTime += time;
                if (g_slideTime > 1.0f)
                    g_slideTime = 1.0f;
            }
            value = g_objects[object].m_sideSpeed;
            g_objects[object].m_sideSpeed = value - value * time;
            value = g_objects[object].m_speed;
            g_objects[object].m_speed = value - value * time;
            g_skid = (int)(g_slideSpeed * 2.0f);
            if (g_skid > 10)
                g_skid = 10;
        }
        else
        {
            if (g_burnoutTime == 0.0f)
                g_skid = 0;
            g_objects[object].m_sideSpeed = 0.0f;
            g_objects[object].m_speed = 0.0f;
            g_objects[object].m_turnSpeed = 0.0f;
        }
    }
}

// Slows a car down in all directions, also in its turning. The parentheses around the turn speed give the
// order of the original.
// FUNCTION: SPEL 0x00417aa0
void StopCar(int object)
{
    float side = g_objects[object].m_sideSpeed * 10.0f;
    float& sideSpeed = g_objects[object].m_sideSpeed;
    sideSpeed -= g_timing.GetUnk0x0c() * side;
    float forward = g_objects[object].m_speed * 10.0f;
    float& speed = g_objects[object].m_speed;
    speed -= g_timing.GetUnk0x0c() * forward;
    float turn = (g_objects[object].m_turnSpeed) * 10.0f;
    float& turnSpeed = g_objects[object].m_turnSpeed;
    turnSpeed -= g_timing.GetUnk0x0c() * turn;
}

// Drives the player's car. With the tweak mode on, F writes the first texture to PICTURE.PCX, Ctrl,
// Space and C tweak the player's car, and Ctrl, Space and R tweak the cars of the computer.
// FUNCTION: SPEL 0x00417b50
void DrivePlayer(int object, float steer, float throttle, float brake)
{
    if (g_turbo)
        throttle = 100.0f;
    if (IsKeyDown('F') && g_tweakMode == 1)
    {
        FILE* file = fopen("PICTURE.PCX", "wb");
        DDSURFACEDESC description;
        description.dwSize = sizeof(description);
        g_textures[0].m_memorySurface->Lock(0, &description, 0, 0);
        PictureHeader header;
        header.m_id = 10;
        header.m_version = 5;
        header.m_encoding = 1;
        header.m_reserved = 0;
        header.m_planeCount = 1;
        header.m_bitsPerPixel = 8;
        header.m_left = 0;
        header.m_top = 0;
        header.m_horizontalDpi = description.dwHeight;
        header.m_bytesPerLine = description.dwWidth;
        header.m_right = description.dwWidth - 1;
        header.m_bottom = description.dwHeight - 1;
        fwrite(&header, sizeof(header), 1, file);
        WritePicturePixels(file, (unsigned char*)description.lpSurface, description.dwWidth, description.dwHeight,
                           description.lPitch);
        unsigned char colors[PALETTE_SIZE][3];
        for (int i = 0; i < PALETTE_SIZE; i++)
        {
            colors[i][0] = g_palette[i].peRed;
            colors[i][1] = g_palette[i].peGreen;
            colors[i][2] = g_palette[i].peBlue;
        }
        char marker = 12; // the palette follows
        fwrite(&marker, 1, 1, file);
        fwrite(colors, 1, sizeof(colors), file);
        fclose(file);
        g_textures[0].m_memorySurface->Unlock(0);
    }
    AddForces(object, throttle, brake, steer);
    if (IsKeyDown(VK_CONTROL) && IsKeyDown(VK_SPACE) && IsKeyDown('C') && g_tweakMode == 1)
        TweakPlayer();
    if (IsKeyDown(VK_CONTROL) && IsKeyDown(VK_SPACE) && IsKeyDown('R') && g_tweakMode == 1)
        TweakRacers();
}

// The direction in which the object sees the point, from -2048 to 2048: 4096 is a full turn.
// FUNCTION: SPEL 0x00417d70
int GetAngleTo(int object, Vector3 position)
{
    float x, z, angle, bearing;
    x = position.x - g_objectTypes[g_objects[object].m_type].m_position.x;
    z = position.z - g_objectTypes[g_objects[object].m_type].m_position.z;
    if (x == 0.0f)
        x = 0.0f; // the original divides by 0 here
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
    return (int)bearing;
}

// The speed and the gear of an AI car. It brakes with the power of the player's car.
// FUNCTION: SPEL 0x00417e70
void Accelerate(int record)
{
    int object = g_aiRecords[record].m_object;
    int car = g_aiRecords[record].m_car;
    float throttle = g_aiRecords[record].m_unk0x8c;
    float brake = g_aiRecords[record].m_unk0x90;
    float time = g_timing.GetUnk0x0c();
    if (throttle == 0.0f)
    {
        if (g_objects[object].m_speed < 0.0f)
        {
            g_objects[object].m_speed += time * g_aiCarData[car].m_friction;
            if (g_objects[object].m_speed > 0.0f)
                g_objects[object].m_speed = 0.0f;
        }
        else
        {
            g_objects[object].m_speed -= time * g_aiCarData[car].m_friction;
            if (g_objects[object].m_speed < 0.0f)
                g_objects[object].m_speed = 0.0f;
        }
    }
    if (throttle > 0.0f)
        g_aiRecords[record].m_isStopped = 0;
    float part;
    float speed = g_objects[object].m_speed;
    float acceleration = GetAiAcceleration(record, &part);
    g_aiRecords[record].m_gear = -1;
    for (int gear = 0; gear < 5; gear++)
    {
        if (g_aiCarData[car].m_maxSpeed[1][gear] * g_aiCarData[car].m_gearUp > g_objects[object].m_speed)
        {
            g_aiRecords[record].m_gear = gear;
            acceleration = GetAiAcceleration(record, &part);
            gear = 5;
        }
    }
    if (g_aiRecords[record].m_gear == -1)
        g_aiRecords[record].m_gear = 5;
    float brakePower = g_aiCarData[g_playerCar].m_brakePower;
    if (brakePower > 0.0f)
        brakePower = -brakePower;
    if (g_aiRecords[record].m_unk0x94)
    {
        acceleration = 0.0f;
        brakePower = 0.0f;
    }
    g_objects[object].m_speed = (brakePower * brake + acceleration * throttle) * time + speed;
    if (brake > 0.0f)
    {
        if (fabs(g_objects[object].m_speed) < 0.4f && !g_aiRecords[record].m_isStopped)
        {
            g_objects[object].m_speed = 0.0f;
            g_aiRecords[record].m_isStopped = 1;
        }
        float force = brake * g_objects[object].m_speed;
        if (force > 1000.0f)
            force = 1000.0f;
        float& pitch = g_objects[object].m_pitchSpeed;
        pitch -= g_timing.GetUnk0x0c() * force;
    }
    if (g_objects[object].m_speed < -13.333f)
        g_objects[object].m_speed = -13.333f;
}

// Turns the car of a record as far as it steers. Without the handbrake the car loses its turning and its
// sideways speed again. With the handbrake it slides: it turns ever faster during the first second. The
// car of an opponent then turns less and slows down less than a police car.
// FUNCTION: SPEL 0x00418150
void SteerWhileSliding(int record)
{
    float time = g_timing.GetUnk0x0c();
    g_aiRecords[record].m_steer *= -1.0f;
    int object = g_aiRecords[record].m_object;
    int car = g_aiRecords[record].m_car;
    float drag;
    float value;
    if (g_aiRecords[record].m_unk0x94 == 0)
    {
        drag = g_objects[object].m_turnSpeed;
        float& turnSpeed = g_objects[object].m_turnSpeed;
        drag *= 10.0f;
        turnSpeed -= drag * time;
    }
    if (g_aiRecords[record].m_unk0x94 == 0)
    {
        g_aiRecords[record].m_slideTurn = 0.0f;
        g_aiRecords[record].m_slideStart = 0.0f;
        g_aiRecords[record].m_slideTime = 0.0f;
        if (g_tyreLevel)
            drag = g_objects[object].m_sideSpeed * 10.0f;
        else
            drag = g_objects[object].m_sideSpeed * 5.0f;
        float& sideSpeed = g_objects[object].m_sideSpeed;
        sideSpeed -= drag * time;
    }
    float steerSpeed;
    if (fabs(g_objects[object].m_speed) < 2.0 && fabs(g_objects[object].m_sideSpeed) < 2.0)
        steerSpeed = (float)sin(fabs(PI * g_objects[object].m_speed * 0.25f)) * g_aiCarData[car].m_steerSpeed;
    else
        steerSpeed = g_aiCarData[car].m_steerSpeed;
    float speed = g_objects[object].m_speed * 50.0f;
    // The parentheses keep the constants apart.
    float angle = ((float)(g_aiRecords[record].m_steer * 0.5) * FULL_TURN) / 360.0f;
    if (angle > FULL_TURN)
        angle -= FULL_TURN;
    else if (angle < 0.0f)
        angle += FULL_TURN;
    float turn = speed * (sin(angle) * g_angleScale) * time +
                 g_angleScale * g_aiRecords[record].m_steer * steerSpeed * time;
    float change = turn;
    if (turn > FULL_TURN)
        turn -= FULL_TURN;
    else if (turn < 0.0f)
        turn += FULL_TURN;
    int heading = (int)g_objectTypes[g_objects[object].m_type].m_angle % 4096;
    if (heading < 0)
        heading += 4096;
    float direction = (heading / 4096.0f) * FULL_TURN;
    if (g_aiRecords[record].m_unk0x94 == 0 && g_aiRecords[record].m_slideTime == 0.0f)
    {
        float factor = 10.0 - fabs(g_objects[object].m_speed) * 0.15f;
        if (factor < 2.5f)
            factor = 2.5f;
        if (turn > 0.0f && turn < FULL_TURN)
        {
            if (g_objects[object].m_speed < 10.0f && g_skid)
            {
                if (g_objects[object].m_speed < 0.0f)
                    g_objects[object].m_turnSpeed += factor * change;
                else
                    g_objects[object].m_turnSpeed -= factor * change;
                float& roll = g_objectTypes[g_objects[object].m_type].m_roll;
                roll += g_timing.GetUnk0x0c() * g_aiCarData[g_playerCar].m_rollRate * g_aiRecords[record].m_steer;
            }
            else
            {
                if (g_objects[object].m_speed < 0.0f)
                    g_objects[object].m_turnSpeed += factor * change;
                else
                    g_objects[object].m_turnSpeed -= factor * change;
                float& roll = g_objectTypes[g_objects[object].m_type].m_roll;
                roll -= g_timing.GetUnk0x0c() * g_aiCarData[g_playerCar].m_rollRate * g_aiRecords[record].m_steer;
            }
        }
        else
        {
            if (g_objects[object].m_speed < 0.0f)
                g_objects[object].m_turnSpeed += g_aiRecords[record].m_steer * 0.004f;
            else
                g_objects[object].m_turnSpeed -= factor * change;
            float& roll = g_objectTypes[g_objects[object].m_type].m_roll;
            roll += g_timing.GetUnk0x0c() * g_aiCarData[g_playerCar].m_rollRate * g_aiRecords[record].m_steer;
            g_objects[object].m_speed -= drag * time * 0.5f;
        }
        float part = g_objects[object].m_turnSpeed;
        part *= time;
        float sideSpeed = (float)(cos(part) * g_objects[object].m_sideSpeed -
                                  sin(part) * g_objects[object].m_speed);
        if (g_tyreLevel)
            g_objects[object].m_sideSpeed = sideSpeed;
        else
            g_objects[object].m_sideSpeed = sideSpeed * 0.8f;
    }
    else
    {
        if (g_aiRecords[record].m_slideStart == 0.0f)
            g_aiRecords[record].m_slideStart = direction;
        g_aiRecords[record].m_slideTime += time;
        if (g_aiRecords[record].m_slideTime > 1.0f)
            g_aiRecords[record].m_slideTime = 1.0f;
        float total = (float)sqrt(g_objects[object].m_speed * g_objects[object].m_speed +
                                  g_objects[object].m_sideSpeed * g_objects[object].m_sideSpeed);
        if (total > 1.0f)
        {
            change = (float)sin(total * PI * 0.004f) *
                     (g_aiRecords[record].m_slideTime * g_aiRecords[record].m_steer * 0.17999999f);
            if (record < OPPONENT_COUNT)
                change *= 0.5f;
            else
                change *= 1.25f;
            if (g_objects[object].m_speed < 0.0f && g_isStopped)
                g_objects[object].m_turnSpeed = change;
            else
                g_objects[object].m_turnSpeed = -change;
            g_aiRecords[record].m_slideTurn += g_timing.GetUnk0x0c() * change;
            if (record < OPPONENT_COUNT)
            {
                if (g_aiRecords[record].m_steer == 0.0f)
                {
                    value = g_objects[object].m_sideSpeed;
                    g_objects[object].m_sideSpeed = value - (value * 2.0f) * time;
                    value = g_objects[object].m_speed;
                    g_objects[object].m_speed = value - (value * 2.0f) * time;
                }
                else
                {
                    value = g_objects[object].m_sideSpeed;
                    g_objects[object].m_sideSpeed = value - value * time;
                    value = g_objects[object].m_speed;
                    g_objects[object].m_speed = value - value * time;
                }
            }
            else
            {
                value = g_objects[object].m_sideSpeed;
                g_objects[object].m_sideSpeed = value - (value * 3.0f) * time;
                value = g_objects[object].m_speed;
                g_objects[object].m_speed = value - (value * 3.0f) * time;
            }
        }
        else
        {
            g_objects[object].m_sideSpeed = 0.0f;
            g_objects[object].m_speed = 0.0f;
            g_objects[object].m_turnSpeed = 0.0f;
        }
    }
    g_aiRecords[record].m_steer *= -1.0f;
}

// FUNCTION: SPEL 0x004187f0
int GetGear()
{
    return g_gear;
}

// Steers a car that drives slowly.
// FUNCTION: SPEL 0x00418800
void SteerSlowly(int object, float steer)
{
    Object& car = g_objects[object];
    float time = g_timing.GetUnk0x0c();
    float change = time * car.m_turnSpeed * 3.0f;
    float turn;
    if (car.m_speed < 0.0f)
        turn = g_timing.GetUnk0x0c() * steer * -0.05f;
    else
        turn = g_timing.GetUnk0x0c() * steer * 0.05f;
    g_objects[object].m_turnSpeed -= change;
    g_objects[object].m_turnSpeed -= turn;
    float& sideSpeed = g_objects[object].m_sideSpeed;
    sideSpeed -= g_timing.GetUnk0x0c() * g_objects[object].m_sideSpeed * 4.0f;
}

// FUNCTION: SPEL 0x004188d0
void AccelerateSlowly(int object, float throttle, float brake)
{
    float change = g_timing.GetUnk0x0c() * throttle * 0.1f - g_timing.GetUnk0x0c() * brake * 0.1f;
    g_objects[object].m_speed += change;
    if (throttle == 0.0f && brake == 0.0f)
    {
        float& speed = g_objects[object].m_speed;
        speed -= g_timing.GetUnk0x0c() * g_objects[object].m_speed * 0.2f;
    }
}

// The angle between the direction of the tyres of an axle and the one in which they move.
// FUNCTION: SPEL 0x00418980
float GetSlipAngle(int object, int wheel, float steer)
{
    float rear = g_carData[g_playerCar].m_rearDistance;
    float angle;
    if (wheel < 2)
    {
        if (g_objects[object].m_speed == 0.0f)
            angle = 0.0f;
        else
            angle = steer * g_carData[g_playerCar].m_maxSteerAngle * 0.01f -
                    (float)atan((g_objects[object].m_sideSpeed -
                                 g_carData[g_playerCar].m_frontDistance * g_objects[object].m_turnSpeed) /
                                g_objects[object].m_speed);
    }
    else
    {
        if (g_objects[object].m_speed == 0.0f)
            angle = 0.0f;
        else
        {
            float turn = g_objects[object].m_turnSpeed;
            angle = -(float)atan((turn * rear + g_objects[object].m_sideSpeed) / g_objects[object].m_speed);
        }
    }
    if (g_objects[object].m_speed < 0.0f)
        angle = -angle;
    return angle;
}

// The weight on an axle. Wheels 0 and 1 are in front.
// FUNCTION: SPEL 0x00418a50
float GetAxleLoad(int wheel, int object)
{
    float mass = g_objects[object].m_inverseMass;
    mass = 1.0f / mass;
    float load;
    if (wheel < 2)
        load = mass * g_carData[g_playerCar].m_frontShare * 9.8f;
    else
    {
        load = mass * g_carData[g_playerCar].m_rearShare * 9.8f;
        if (g_handbrake)
            load *= 0.6f;
    }
    return load;
}

// The force with which the tyres of an axle push the car sideways.
// FUNCTION: SPEL 0x00418ac0
Vector3 GetTyreForce(int object, float slip, int wheel, float steer)
{
    Vector3 force(0.0f, 0.0f, 0.0f);
    float a, b, c;
    if (wheel == 0 || wheel == 1)
    {
        a = g_carData[g_playerCar].m_frontTyreA[g_tyreLevel];
        b = g_carData[g_playerCar].m_frontTyreB[g_tyreLevel];
        c = g_carData[g_playerCar].m_frontTyreC[g_tyreLevel];
    }
    else
    {
        a = g_carData[g_playerCar].m_rearTyreA[g_tyreLevel];
        b = g_carData[g_playerCar].m_rearTyreB[g_tyreLevel];
        c = g_carData[g_playerCar].m_rearTyreC[g_tyreLevel];
    }
    float angle = steer * g_carData[g_playerCar].m_maxSteerAngle * 0.01f;
    float load = GetAxleLoad(wheel, object) * 0.25f;
    force.x = ((float)sin(c * slip) * b + a * slip) * load * (float)cos(angle);
    return force;
}

// FUNCTION: SPEL 0x00418bd0
void AddAxleForces(int object, Vector3 front, Vector3 rear)
{
    Vector3 at(0.0f, 0.0f, 0.0f);
    at.z = g_carData[g_playerCar].m_frontDistance;
    g_objects[object].AddForce(front, at);
    at.z = -g_carData[g_playerCar].m_rearDistance;
    g_objects[object].AddForce(rear, at);
}

// FUNCTION: SPEL 0x00418cb0
void AddTyreForces(int object, float steer)
{
    float frontSlip = GetSlipAngle(object, 0, steer);
    Vector3 front = GetTyreForce(object, frontSlip, 0, steer);
    float rearSlip = GetSlipAngle(object, 2, steer);
    Vector3 rear = GetTyreForce(object, rearSlip, 2, steer);
    AddAxleForces(object, front, rear);
}

// FUNCTION: SPEL 0x00418d50
float GetTorque()
{
    float a = g_carData[g_playerCar].m_engineA[g_engineLevel];
    float b = g_carData[g_playerCar].m_engineB[g_engineLevel];
    float c = g_carData[g_playerCar].m_engineC[g_engineLevel];
    return (a * g_rpm + b) * g_rpm + c;
}

// The force of the engine and the brakes. The weight on the axle is not used.
// FUNCTION: SPEL 0x00418d90
Vector3 GetDriveForce(int object, int wheel, float throttle, float brake)
{
    Vector3 force(0.0f, 0.0f, 0.0f);
    GetAxleLoad(wheel, object);
    float drive = GetTorque() * g_carData[g_playerCar].m_gears[g_gearboxLevel][g_gear] * throttle *
                  (3.07f * 0.01f); // 0.0307f differs in the last bit
    float brakeForce = brake * g_carData[g_playerCar].m_maxBrakeForce * 0.01f;
    if (g_absLevel == 1)
        brakeForce *= 1.2f;
    else if (g_absLevel == 2)
        brakeForce *= 1.5f;
    float extra;
    if (g_turbo)
        extra = 4000.0f;
    else
        extra = 0.0f;
    if (g_hasExtraForce)
        extra += g_extraForce;
    force.z += drive;
    force.z += extra;
    force.z -= brakeForce;
    return force;
}

// What slows the player's car down: the wheels, the air and the slope of the road.
// FUNCTION: SPEL 0x00418e80
Vector3 GetResistance(int object)
{
    Vector3 rolling(0.0f, 0.0f, 0.0f);
    Vector3 slope(0.0f, 0.0f, 0.0f);
    Vector3 force;
    float inverseMass = g_objects[object].m_inverseMass;
    float mass = 1.0f / inverseMass;
    float friction = g_carData[g_playerCar].m_tyreFriction[g_tyreLevel];
    float speed = g_objects[object].m_speed;
    float square = speed * speed;
    force.z = square * g_carData[g_playerCar].m_airSurface * -0.456f;
    if (g_objects[object].m_speed > 1e-5f)
        rolling.z = friction * mass * -9.8f - square * friction * 2.8f;
    else if (g_objects[object].m_speed < -1e-5f)
        rolling.z = (square * 2.8f + mass * 9.8f) * friction;
    force.x = 0.0f;
    force.y = 0.0f;
    force.z += rolling.z;
    float up = g_objectTypes[g_objects[object].m_type].m_matrix._32;
    slope.z = up * mass * -9.8f;
    if (g_objects[object].m_speed > 5.0f)
    {
        float side = g_objectTypes[g_objects[object].m_type].m_matrix._12;
        slope.x = side * mass * -1.96f;
    }
    if (!g_handbrake)
    {
        force.x = slope.x;
        force.y = slope.y;
        force.z += slope.z;
    }
    return force;
}

// The handbrake slows the car down until it stands still.
// FUNCTION: SPEL 0x00419010
void AddDriveForces(int object, float throttle, float brake)
{
    Vector3 rear(0.0f, 0.0f, 0.0f);
    int rpm = (int)g_rpm;
    if (g_objects[object].m_speed < 0.0f)
        g_rpm = 4000.0f;
    Vector3 force = GetDriveForce(object, 0, throttle, brake);
    force += GetResistance(object);
    g_rpm = rpm;
    if (g_handbrake)
    {
        if (g_objects[object].m_speed > 0.0f)
        {
            if (g_objects[object].m_speed >= 10.0f)
                force.z -= 30000.0f;
            else
                force.z -= g_objects[object].m_speed * 1000.0f;
        }
        else if (g_objects[object].m_speed > -10.0f)
            force.z -= g_objects[object].m_speed * 1000.0f;
        else
            force.z += 30000.0f;
    }
    AddAxleForces(object, force, rear);
}

// The automatic gearbox: the lowest gear with which the engine stays below its top speed.
// FUNCTION: SPEL 0x00419190
void ChooseGear(int object)
{
    int count = 5 + (g_gearboxLevel != 0);
    float& speed = g_objects[object].m_speed;
    if (speed < 0.0f)
    {
        g_rpm = 800.0f;
        g_gear = 0;
        return;
    }
    float perHour = speed * 3600.0f;
    float perMinute = perHour * (1.0f / 60.0f);
    float around = PI * g_carData[g_playerCar].m_wheelRadius * 2.0f;
    float turns = perMinute / around * 3.07f;
    g_rpm = turns * g_gearRatios[0] * 0.666f;
    int gear = 0;
    float maxRpm = g_carData[g_playerCar].m_maxRpm[g_engineLevel];
    while (gear < count && g_rpm > maxRpm)
    {
        gear++;
        g_rpm = turns * g_gearRatios[gear] * 0.666f;
    }
    if (gear >= count)
    {
        g_gear = count - 1;
        g_rpm = turns * g_gearRatios[count - 1] * 0.666f;
    }
    else
        g_gear = gear;
    if (g_rpm < 800.0f)
        g_rpm = 800.0f;
}

// The brake lights are on when the car drives the other way than the driver wants.
// FUNCTION: SPEL 0x004192d0
void SetBrakeLight(float throttle, float brake)
{
    g_brakeLight = 0;
    if (throttle > 0.0f && g_objects[g_playerObject].m_speed < 0.0f)
        g_brakeLight = 1;
    if (brake > 0.0f && g_objects[g_playerObject].m_speed > 0.0f)
        g_brakeLight = 1;
}

// The forces on the player's car. Below 10 m/s it steers without the tyres.
// FUNCTION: SPEL 0x00419360
void AddForces(int object, float throttle, float brake, float steer)
{
    SetBrakeLight(throttle, brake);
    if (g_gameState == 8)
    {
        StopCar(object);
        return;
    }
    if (g_gameState != 0)
    {
        g_handbrake = 1;
        throttle = 0.0f;
        brake = 0.0f;
    }
    g_skid = 0;
    if (CountWheelsOnGround(object) >= 2)
    {
        float forward = g_objects[object].m_speed;
        float side = g_objects[object].m_sideSpeed;
        float square = side * side + forward * forward;
        float& speed = g_objects[object].m_speed;
        if (square < 100.0f)
        {
            if (square < 5.0f)
            {
                float factor = square * 0.2f;
                steer *= factor;
            }
            SteerSlowly(object, steer);
        }
        else
        {
            // Never true: the square is at least 100 here.
            if (square < 20.0f)
            {
                steer = (3.0f - square * 0.15f + 1.0f) * steer;
                speed -= g_timing.GetUnk0x0c() * g_objects[object].m_speed * 0.1f;
            }
            AddTyreForces(object, steer);
        }
        AddDriveForces(object, throttle, brake);
        ChooseGear(object);
        if (g_objects[object].m_speed < -15.0f)
            g_objects[object].m_speed = -15.0f;
        g_skid = (int)fabs(g_objects[object].m_sideSpeed * 0.5f);
        if (g_skid > 10)
            g_skid = 10;
        if (g_handbrake && fabs(g_objects[object].m_speed) > 1.0)
            g_skid = 10;
    }
    g_odometer += g_objects[object].m_speed;
}

// The force that a bonus gives the car.
// FUNCTION: SPEL 0x00419560
void SetExtraForce(float force)
{
    g_hasExtraForce = true;
    if (force > 50000.0f)
        g_extraForce = 50000.0f;
    else if (force < 0.0f)
        g_extraForce = 0.0f;
    else
        g_extraForce = force;
}

// FUNCTION: SPEL 0x004195b0
void ClearExtraForce()
{
    g_hasExtraForce = false;
}

// FUNCTION: SPEL 0x004195c0
bool HasExtraForce()
{
    return g_hasExtraForce;
}

// Where a sub-object of the object is, a wheel for example.
// FUNCTION: SPEL 0x00419680
Vector3 GetSubObjectPosition(int object, int index)
{
    return g_objectTypes[g_objects[object].GetSubObject(index)].m_position;
}

// The width of an object in meters.
// FUNCTION: SPEL 0x004196d0
float GetWidth(int object)
{
    int mesh = g_objects[object].GetMesh();
    return (g_meshes[mesh].m_bounds.m_corners[6].x - g_meshes[mesh].m_bounds.m_corners[0].x) * 0.1f;
}

// FUNCTION: SPEL 0x00419710
float GetLength(int object)
{
    int mesh = g_objects[object].GetMesh();
    return (g_meshes[mesh].m_bounds.m_corners[6].z - g_meshes[mesh].m_bounds.m_corners[0].z) * 0.1f;
}

// Whether a car faces the way that the lanes of the player go. On which side of the road it is does not
// matter. The parentheses give the order of the original.
// FUNCTION: SPEL 0x00419750
int IsOnOwnSide(int object)
{
    int chunk = g_objects[object].m_chunk;
    int waypoint;
    if (!g_direction)
    {
        if (g_isBritish != 1)
            waypoint = GetLaneWaypoint(chunk, 0, 1);
        else
            waypoint = GetLaneWaypoint(chunk, 0, 0);
    }
    else
    {
        if (g_isBritish != 1)
            waypoint = GetLaneWaypoint(chunk, 0, 0);
        else
            waypoint = GetLaneWaypoint(chunk, 0, 1);
    }
    int next = GetNextWaypoint(waypoint, 0);
    Vector3 position = g_waypoints[waypoint].m_position;
    Vector3 ahead = g_waypoints[next].m_position;
    Vector3 way;
    way.x = (ahead.x - position.x);
    way.z = (ahead.z - position.z);
    D3DMATRIX matrix = g_objectTypes[g_objects[object].m_type].m_matrix;
    float dot = (matrix._33 * way.z) + matrix._31 * way.x;
    if (dot < 0.0f)
        return 0;
    return 1;
}
