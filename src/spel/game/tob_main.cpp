// The objects beside and on the road. Original file: RED\Game\prog\tob_main.cpp. Everything up to
// 0x0043eec0 and from 0x0043fca0 on lies in files whose names are not known; it is here because the
// table of this file with the functions for each type of object uses it. The names are ours.
//
// The number in a name is the type, the row of the table at 0x004fe390. It has two functions for a
// type: the handler, and one for a collision, which here only returns 1.
//
// D3DVAL is the cast to float of Direct3D. The values are floats already, but without it, or without some
// brackets that look like too many, the compiler puts the instructions in another order.
#include <iostream>

// GLOBAL: SPEL 0x0054d33d
// _Ios_init

// GLOBAL: SPEL 0x0054d33c
// _Wios_init

#include "../dxdraw/font.h"
#include "../dxdraw/initlib.h"
#include "../engine/animsys.h"
#include "../engine/camera.h"
#include "../engine/d3dev.h"
#include "../engine/d3dutils.h"
#include "../engine/ifc_main.h"
#include "../engine/math3d.h"
#include "../engine/mesh.h"
#include "../engine/mesh_list.h"
#include "../engine/obj_main.h"
#include "../engine/obj_mstx.h"
#include "../engine/obj_mstx_cache.h"
#include "../engine/object.h"
#include "../engine/rd_main.h"
#include "../engine/timing.h"
#include "../engine/waypoint.h"
#include "ai.h"
#include "anm_type.h"
#include "car_data.h"
#include "cm_main.h"
#include "events.h"
#include "gm_clock.h"
#include "particles.h"
#include "plr_car.h"
#include "plr_main.h"
#include "script.h"
#include "settings.h"
#include "snd_main.h"
#include "tob_main.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\tob_main.cpp"

int TouchesPlayer(int object, int* other);
int IsNear(int object, int other, float distance);
int HitObject(int object, float mass, float distance);
int FlyObject(int object, int, float height);
int RollObject(int object, int angle);
void RemoveSpeedCamera(int object);
void UpdateTrafficLights();
void UpdateType6();
void UpdateType8();
void SetObjectSource(int object, int type);
void MakeBody0(int object, Vector3 velocity);
void MakeBody13000(int object, Vector3 velocity);
void MakeBody1300(int object, Vector3 velocity);
void MakeBody400(int object, Vector3 velocity);
void MakeBody300(int object, Vector3 velocity);
void MakeBody300Too(int object, Vector3 velocity);
void init_ot_animation(int object);
void init_ot_start_anim(int object);
void MakeCop(int object); // 0x00414e60

// GLOBAL: SPEL 0x0054d334
bool g_isBonusInvulnerable = false;

// A script gives the field of view that the camera has to go to, and how slowly it goes there.
// GLOBAL: SPEL 0x004fe2a4
float g_wantedFieldOfView = 0.45f;

// GLOBAL: SPEL 0x004fe2a8
float g_fieldOfViewDelay = 1.0f;

// The speed cameras that the player has knocked down.
// GLOBAL: SPEL 0x0054d338
int g_camerasKnockedDown = 0;

// GLOBAL: SPEL 0x0054d340
int g_unk0x0054d340 = 0;

// GLOBAL: SPEL 0x0054d344
int g_unk0x0054d344 = 0;

// 0 red, 3 green, 2 amber. The colors are a guess from the order and the times. It is 0xffff
// until InitTrafficLights.
// GLOBAL: SPEL 0x004feaac
int g_trafficLight = 0xffff;

// FUNCTION: SPEL 0x0043cf70
int HandleType23(int object)
{
    int other = g_playerObject;
    switch (g_objects[object].m_state)
    {
    case 0:
        if (TouchesPlayer(object, &other))
        {
            StartBirds(object, g_playerObject);
            g_objects[object].m_state = 1;
        }
        break;
    case 1:
        if (!TouchesPlayer(object, &other))
            g_objects[object].m_state = 0;
        break;
    }
    return 1;
}

// FUNCTION: SPEL 0x0043d000
int CollideType23(int)
{
    return 1;
}

// Nothing calls these ten. They look like what a bonus gives, and what ends it.
// FUNCTION: SPEL 0x0043d040
void GiveMoney()
{
    AddMoney(1000);
}

// FUNCTION: SPEL 0x0043d050
void EndMoney()
{
}

// FUNCTION: SPEL 0x0043d060
void GiveRepair()
{
    SubtractUnk0x0054cff8(30);
}

// FUNCTION: SPEL 0x0043d070
void EndRepair()
{
}

// FUNCTION: SPEL 0x0043d080
void GiveUnk0x0054d00c()
{
    AddUnk0x0054d00c(10);
}

// FUNCTION: SPEL 0x0043d090
void EndUnk0x0054d00c()
{
}

// FUNCTION: SPEL 0x0043d0a0
void GiveTime()
{
    SetTimerLimit(0, GetTimer(0) + 10000);
}

// FUNCTION: SPEL 0x0043d0c0
void EndTime()
{
}

// FUNCTION: SPEL 0x0043d0d0
void GiveUnk0x0054d010()
{
    AddUnk0x0054d010(10);
}

// FUNCTION: SPEL 0x0043d0e0
void EndUnk0x0054d010()
{
}

// The operator [] of the array is needed for the match, here and where the time is set.
inline float GetTimeSincePickup(int object)
{
    return g_timing.GetUnk0x08() - g_objectArray[object].m_pickupTime;
}

// The name is that of the bonus in the script. Here the operator is needed as well.
// FUNCTION: SPEL 0x0043d120
int InitBonus(int object, const char* name)
{
    g_objectArray[object].SetName(name);
    g_objectArray[object].m_pickupTime = g_timing.GetUnk0x08();
    g_objectArray[object].m_respawnTime = -1.0f;
    g_objectArray[object].m_fadeOutTime = 1.0f;
    g_objectArray[object].m_hasEffect = 0.0f;
    g_objectArray[object].m_state = 0;
    g_bonusScript.CallInit(object, g_objectArray[object].GetName());
    return 1;
}

// FUNCTION: SPEL 0x0043d260
void TurnBonus(int object)
{
    g_objectTypes[g_objects[object].m_type].Turn(g_objects[object].GetTurnSpeed());
}

// A bonus. State 0 waits for the player, 1 is the moment that it is taken, 2 fades out, 3 is gone
// until it comes back. The effect can last longer than the fading.
// FUNCTION: SPEL 0x0043d2c0
int HandleBonus(int object)
{
    int other = g_playerObject;
    switch (g_objects[object].m_state)
    {
    case 0:
        if (TouchesPlayer(object, &other))
            g_objects[object].m_state = 1;
        else
        {
            TurnBonus(object);
            g_bonusScript.CallFrame(object, g_objects[object].GetName());
        }
        break;
    case 1:
        g_bonusScript.CallPickup(object, g_objects[object].GetName());
        g_objectArray[object].m_pickupTime = g_timing.GetUnk0x08();
        g_objects[object].m_hasEffect = 1.0f;
        g_objects[object].m_state = 2;
        break;
    case 2:
        if (GetTimeSincePickup(object) >= D3DVAL(g_objects[object].m_fadeOutTime))
        {
            g_objects[object].m_unk0x50 = 0;
            g_objects[object].m_state = 3;
        }
        else
            g_bonusScript.CallFadeOut(object, g_objects[object].GetName());
        break;
    case 3:
        if (g_objects[object].m_respawnTime >= 0.0f
            && GetTimeSincePickup(object) >= D3DVAL(g_objects[object].m_respawnTime))
        {
            g_objects[object].m_unk0x50 = 1;
            g_objects[object].m_state = 0;
        }
        break;
    }
    if (D3DVAL(g_objects[object].m_hasEffect) != 0.0f
        && GetTimeSincePickup(object) >= D3DVAL(g_objects[object].m_effectDuration))
    {
        g_bonusScript.CallTurnOff(object, g_objects[object].GetName());
        g_objects[object].m_hasEffect = 0.0f;
    }
    g_objectTypes[g_objects[object].m_type].UpdateMatrix();
    return 1;
}

// FUNCTION: SPEL 0x0043d4e0
int CollideType25(int)
{
    return 1;
}

inline void ExtendTimer(int index, float seconds)
{
    float limit = g_timers[CheckTimerIndex(index)].m_limit + seconds * 1000.0f;
    if (limit <= 0.0f)
        limit = 0.0f;
    CreateTimer(index, (int)limit, 1);
    ResetTimer(index);
}

// FUNCTION: SPEL 0x0043d4f0
void MakeInvulnerable(float seconds)
{
    g_isBonusInvulnerable = true;
    ExtendTimer(15, seconds);
}

// FUNCTION: SPEL 0x0043d550
void UpdateInvulnerable()
{
    if (g_isBonusInvulnerable == true && IsTimerExpired(15))
    {
        g_isBonusInvulnerable = false;
        SetTimerLimit(15, 0);
    }
}

// FUNCTION: SPEL 0x0043d580
void FreezeRacers(float seconds)
{
    SetFreezeWanted(true);
    ExtendTimer(16, seconds);
}

// FUNCTION: SPEL 0x0043d5e0
void UpdateFreezeRacers()
{
    if (AreRacersFrozen() && IsTimerExpired(16))
    {
        SetFreezeWanted(false);
        SetTimerLimit(16, 0);
    }
}

// FUNCTION: SPEL 0x0043d610
void FastForward(float seconds, float force)
{
    SetExtraForce(force);
    ExtendTimer(17, seconds);
}

// FUNCTION: SPEL 0x0043d670
void UpdateFastForward()
{
    if (HasExtraForce() && IsTimerExpired(17))
    {
        ClearExtraForce();
        SetTimerLimit(17, 0);
    }
}

// Ends the effects of the bonuses, and lets the field of view go to the one that is wanted.
// FUNCTION: SPEL 0x0043d6a0
void UpdateBonusEffects()
{
    UpdateInvulnerable();
    UpdateFreezeRacers();
    UpdateFastForward();
    if (g_wantedFieldOfView != g_unk0x0054cc62)
    {
        g_unk0x0054cc62 += g_timing.GetUnk0x0c() * (g_wantedFieldOfView - g_unk0x0054cc62) / g_fieldOfViewDelay;
        g_d3dDevice.SetProjection(GetProjectionMatrix(0.5f / g_unk0x0054cc62, 12500.0f, PI * g_unk0x0054cc62));
    }
}

// Like Object::GetMesh, but this one has to be inlined for the match.
inline int GetTypeMesh(ObjectType& type)
{
    switch (type.m_kind)
    {
    case 1:
        return type.m_mesh;
    case 2:
        return g_meshItems[g_meshLists[type.m_list].m_items[type.m_index]].m_mesh;
    }
    return type.m_mesh;
}

// The root of a square, but 1 for 0, so that one can divide by it.
inline float LengthOrOne(float square)
{
    if (square == 0.0f)
        return 1.0f;
    return sqrtf(square);
}

// Makes an object twice as large and lays the texture of its mesh so that it seems to mirror what is
// around it. Each corner gets the place in the picture for the direction in which the camera sees
// it mirrored. The numbers of the first corner are shown on the screen. Nothing that was found calls this.
// FUNCTION: SPEL 0x0043d790
void MapEnvironment(int object)
{
    int mesh = GetTypeMesh(g_objectTypes[g_objects[object].m_type]);
    g_objectTypes[g_objects[object].m_type].m_scale = Vector3(2.0f, 2.0f, 2.0f);
    D3DMATRIX matrix = g_objectTypes[g_objects[object].m_type].m_matrix;
    Vector3 position = g_objectTypes[g_objects[object].m_type].m_position;
    Vector3 camera = g_cameras[g_raceCameras.m_numbers[g_cameraKind]].m_position;
    for (int i = 0; i < g_meshes[mesh].m_vertexCount; i++)
    {
        Vector3 vertex(g_meshes[mesh].m_vertices[i].x, g_meshes[mesh].m_vertices[i].y,
                       g_meshes[mesh].m_vertices[i].z);
        vertex = RotateVector(vertex, matrix);
        if (i == 0)
            PrintText(0, 0, 240, "vertex x:%06f, y:%06f, z:%06f", vertex.x, vertex.y, vertex.z);
        Vector3 normal = GetAxisZ(matrix);
        vertex += position;
        if (i == 0)
            PrintText(0, 0, 260, "vertex x:%06f, y:%06f, z:%06f", vertex.x, vertex.y, vertex.z);
        Vector3 ray = vertex - camera;
        float length = sqrtf(ray.x * ray.x + ray.y * ray.y + ray.z * ray.z);
        Vector3 eye = ray / length;
        if (i == 0)
            PrintText(0, 0, 280, "eye x:%06f, y:%06f, z:%06f", eye.x, eye.y, eye.z);
        Vector3 reflection = normal * (2.0f * DotProduct(normal, eye)) - eye;
        Vector3 middle = reflection;
        if (i == 0)
            PrintText(0, 0, 300, "reflect x:%06f, y:%06f, z:%06f", reflection.x, reflection.y, reflection.z);
        middle.z += 1.0f;
        float size = 2.0f * LengthOrOne((middle.x * middle.x) + middle.y * middle.y + middle.z * middle.z);
        g_meshes[mesh].m_vertices[i].tu = middle.x / size + 0.5;
        g_meshes[mesh].m_vertices[i].tv = middle.y / size + 0.5;
    }
}

// FUNCTION: SPEL 0x0043dbe0
int HandleType27(int object)
{
    int other = g_playerObject;
    if (!g_objects[object].m_state && TouchesPlayer(object, &other))
        StartWheelDirt(g_playerObject, g_playerObject);
    return 1;
}

// FUNCTION: SPEL 0x0043dc30
int CollideType27(int)
{
    return 1;
}

// A speed camera that is knocked down no longer works, and counts for a bonus.
// FUNCTION: SPEL 0x0043dc70
int HandleSpeedCamera(int object)
{
    switch (g_objects[object].m_state)
    {
    case 0:
        if (HitObject(object, 8.0f, 0.0f))
        {
            RemoveSpeedCamera(object);
            PlayObjectSound(object, 0);
            g_message = 51;
            g_camerasKnockedDown++;
        }
        break;
    case 1:
        FlyObject(object, 1024, 4.0f);
        break;
    case 3:
        RollObject(object, 1024);
        break;
    }
    return 1;
}

// FUNCTION: SPEL 0x0043dd10
void RemoveSpeedCamera(int object)
{
    int chunk = g_objects[object].m_chunk;
    if (chunk < 0 || chunk > g_chunkCount)
        chunk = g_objects[g_playerObject].m_chunk;
    // The count uses the argument again: with a variable of its own the function does not match.
    for (object = 0; object < 20; object++)
    {
        int index = WrapChunk(chunk + object);
        int trigger = g_chunks[g_chunkOrder[index]].m_triggers[0];
        int oppositeTrigger = g_chunks[g_chunkOrder[index]].m_triggers[1];
        if (trigger == 1)
            g_chunks[g_chunkOrder[index]].m_triggers[0] = 0;
        if (oppositeTrigger == 1)
            g_chunks[g_chunkOrder[index]].m_triggers[1] = 0;
    }
}

// Lets an object fly up when the player's car, or what hangs behind it, touches it. The message calls it
// object_flyup_check_collision, but HitObject has the same message.
// FUNCTION: SPEL 0x0043ddf0
int FlyUpObject(int object, float mass)
{
    int other = g_playerObject;
    if (mass == 0.0f)
        FatalError("(object_flyup_check_collision) massa is zero\n");

    if (TouchesPlayer(object, &other))
    {
        Vector3 speed = g_objects[other].GetVelocity();
        int turn = 125 - rand() % 250;
        int angle = (int)g_objectTypes[g_objects[other].m_type].m_angle + turn;
        if (angle > g_sineCount)
            angle -= g_sineCount;
        g_objects[object].m_sideSpeed = Cosine(angle) * speed.x - Sine(angle) * speed.z * 1.5f;
        g_objects[object].m_speed = D3DVAL(Sine(angle) * speed.x) + Cosine(angle) * speed.z * 1.5f;
        g_objects[object].m_unk0xb4 = (speed.z + speed.x) / mass;
        g_objects[object].m_gravity = 1.0f;
        g_objects[object].m_state = 1;
        return 1;
    }
    return 0;
}

// Member by member: with += MoveFlyingObject does not match.
inline void Move(Vector3& position, const Vector3& move)
{
    position.x += move.x;
    position.y += move.y;
    position.z += move.z;
}

// Moves an object that flew up, until it does not bounce any more.
// FUNCTION: SPEL 0x0043df80
int MoveFlyingObject(int object, int angle, float height)
{
    int isDown = 0;
    g_objects[object].m_sideSpeed *= 0.98f;
    g_objects[object].m_speed *= 0.98f;
    g_objects[object].m_unk0xb4 -= D3DVAL(g_objects[object].m_gravity);
    Move(g_objectTypes[g_objects[object].m_type].m_position, g_objects[object].GetVelocity());
    UpdateChunk(object);

    int chunk = g_chunkOrder[g_objects[object].m_chunk];
    float ground = g_chunks[chunk].GetHeight((g_objectTypes[g_objects[object].m_type].m_position.x),
                                             (g_objectTypes[g_objects[object].m_type].m_position.z));
    int mesh = g_objects[object].GetMesh();
    float distance = g_objectTypes[g_objects[object].m_type].m_position.y - ground;
    if (distance * distance < g_meshes[mesh].m_bounds.m_radius * g_meshes[mesh].m_bounds.m_radius)
    {
        g_objects[object].m_unk0xb4 *= -0.6f;
        g_objectTypes[g_objects[object].m_type].m_position.y = ground + 1.0f;
        if (g_objects[object].m_unk0xb4 < 2.0)
        {
            g_objectTypes[g_objects[object].m_type].m_position.y = ground + height;
            g_objects[object].m_state = 2;
            g_objectTypes[g_objects[object].m_type].m_pitch = angle;
            g_objectTypes[g_objects[object].m_type].m_roll = 0.0f;
        }
        g_objects[object].m_gravity *= 0.5f;
        isDown = 1;
    }
    g_objectTypes[g_objects[object].m_type].m_pitch += 64.0f;
    g_objectTypes[g_objects[object].m_type].m_angle += 32.0f;
    g_objectTypes[g_objects[object].m_type].m_roll += 48.0f;
    g_objectTypes[g_objects[object].m_type].UpdateMatrix();
    return isDown;
}

inline int IsHit(int object, int* other, float distance)
{
    if (distance == 0.0f)
        return TouchesPlayer(object, other);
    return IsNear(object, *other, distance);
}

// Lets an object fly away when the player's car, or what hangs behind it, hits it. Without a
// distance the two have to touch.
// FUNCTION: SPEL 0x0043e240
int HitObject(int object, float mass, float distance)
{
    int other = g_playerObject;
    if (mass == 0.0f)
        FatalError("(object_flyup_check_collision) massa is zero\n");

    int isHit = IsHit(object, &other, distance);
    if (!isHit && g_objects[other].m_unk0x40 != -1)
    {
        other = g_objects[other].m_unk0x40;
        isHit = IsHit(object, &other, distance);
    }
    if (isHit)
    {
        Vector3 speed;
        speed.x = g_objects[other].m_sideSpeed * 3.0f;
        speed.z = g_objects[other].m_speed * 3.0f;
        speed.x /= mass;
        speed.z /= mass;
        int angle = (int)g_objectTypes[g_objects[other].m_type].m_angle;
        g_objects[object].m_sideSpeed = Cosine(angle) * speed.x - Sine(angle) * speed.z;
        g_objects[object].m_speed = Cosine(angle) * speed.z + Sine(angle) * speed.x;
        g_objects[object].m_unk0xb4 = (speed.z + speed.x) * 0.25f;
        g_objects[object].m_sideSpeed *= rand() % 256 / 512.0f + 0.75f;
        g_objects[object].m_unk0xb4 *= rand() % 256 / 512.0f + 0.75f;
        g_objects[object].m_speed *= rand() % 256 / 512.0f + 0.75f;

        angle = -(int)g_objectTypes[g_objects[object].m_type].m_angle;
        g_objects[object].m_pitchSpeed = Cosine(angle) * g_objects[object].m_sideSpeed
                                         - Sine(angle) * g_objects[object].m_speed;
        g_objects[object].m_rollSpeed = Sine(angle) * g_objects[object].m_sideSpeed
                                        + Cosine(angle) * g_objects[object].m_speed;
        g_objects[object].m_gravity = -45.0f;
        g_objects[object].m_state = 1;
        return 1;
    }
    return 0;
}

inline Vector3 GetDrag(int object, float factor)
{
    return -g_objects[object].GetVelocity() * factor;
}

// Moves an object that was hit, until it lies on the road. Here m_fadeOutTime is the acceleration of
// the fall, which HitObject sets to -45.
// FUNCTION: SPEL 0x0043e540
int FlyObject(int object, int, float height)
{
    int isDown = 0;
    Vector3 drag = GetDrag(object, 0.6f);
    g_objects[object].m_sideSpeed += g_timing.GetUnk0x0c() * drag.x;
    g_objects[object].m_speed += D3DVAL(g_timing.GetUnk0x0c() * drag.z);
    float& upSpeed = g_objects[object].m_unk0xb4;
    upSpeed += D3DVAL(g_timing.GetUnk0x0c() * g_objects[object].m_gravity);
    g_objectTypes[g_objects[object].m_type].m_position += g_objects[object].GetVelocity();
    UpdateChunk(object);

    int chunk = g_chunkOrder[g_objects[object].m_chunk];
    float ground = g_chunks[chunk].GetHeight((g_objectTypes[g_objects[object].m_type].m_position.x),
                                             (g_objectTypes[g_objects[object].m_type].m_position.z));
    int mesh = g_objects[object].GetMesh();
    float distance = g_objectTypes[g_objects[object].m_type].m_position.y - ground;
    if (distance * distance < g_meshes[mesh].m_bounds.m_radius * g_meshes[mesh].m_bounds.m_radius)
    {
        g_objects[object].m_unk0xb4 *= -0.7f;
        g_objects[object].m_pitchSpeed *= -1.0f;
        g_objects[object].m_rollSpeed *= -1.0f;
        g_objectTypes[g_objects[object].m_type].m_position.y = ground + height;
        if (g_objects[object].m_unk0xb4 < height)
        {
            g_objectTypes[g_objects[object].m_type].m_position.y = ground + height;
            g_objects[object].m_state = 3;
        }
        isDown = 1;
    }
    float& pitch = g_objectTypes[g_objects[object].m_type].m_pitch;
    pitch += g_timing.GetUnk0x0c() * g_objects[object].m_rollSpeed * 80.0f;
    float& roll = g_objectTypes[g_objects[object].m_type].m_roll;
    roll -= g_timing.GetUnk0x0c() * g_objects[object].m_pitchSpeed * 80.0f;
    g_objectTypes[g_objects[object].m_type].UpdateMatrix();
    return isDown;
}

// Lets an object that came down fall over, until it lies at the angle.
// FUNCTION: SPEL 0x0043e890
int RollObject(int object, int angle)
{
    Vector3 drag = GetDrag(object, 0.8f);
    g_objects[object].m_sideSpeed += g_timing.GetUnk0x0c() * drag.x;
    g_objects[object].m_speed += g_timing.GetUnk0x0c() * drag.z;
    g_objectTypes[g_objects[object].m_type].m_position.x += D3DVAL(g_objects[object].m_sideSpeed);
    g_objectTypes[g_objects[object].m_type].m_position.z += g_objects[object].m_speed;
    g_objects[object].m_pitchSpeed *= 1.15f;
    g_objects[object].m_rollSpeed *= 1.15f;
    float& pitch = g_objectTypes[g_objects[object].m_type].m_pitch;
    pitch += g_timing.GetUnk0x0c() * g_objects[object].m_rollSpeed * 50.0f;
    float& roll = g_objectTypes[g_objects[object].m_type].m_roll;
    roll -= g_timing.GetUnk0x0c() * g_objects[object].m_pitchSpeed * 50.0f;
    g_objectTypes[g_objects[object].m_type].UpdateMatrix();

    if (g_objectTypes[g_objects[object].m_type].m_pitch > angle || g_objectTypes[g_objects[object].m_type].m_roll > angle
        || g_objectTypes[g_objects[object].m_type].m_pitch < -angle
        || g_objectTypes[g_objects[object].m_type].m_roll < -angle)
    {
        if (g_objectTypes[g_objects[object].m_type].m_pitch > angle)
        {
            g_objectTypes[g_objects[object].m_type].m_pitch = angle;
            g_objectTypes[g_objects[object].m_type].m_roll = 0.0f;
        }
        if (g_objectTypes[g_objects[object].m_type].m_pitch < -angle)
        {
            g_objectTypes[g_objects[object].m_type].m_pitch = -angle;
            g_objectTypes[g_objects[object].m_type].m_roll = 0.0f;
        }
        if (g_objectTypes[g_objects[object].m_type].m_roll > angle)
        {
            g_objectTypes[g_objects[object].m_type].m_pitch = 0.0f;
            g_objectTypes[g_objects[object].m_type].m_roll = angle;
        }
        if (g_objectTypes[g_objects[object].m_type].m_roll < -angle)
        {
            g_objectTypes[g_objects[object].m_type].m_pitch = 0.0f;
            g_objectTypes[g_objects[object].m_type].m_roll = -angle;
        }
        g_objects[object].m_state = 2;
        return 1;
    }
    return 0;
}

// FUNCTION: SPEL 0x0043ec60
int HandleType18(int object)
{
    switch (g_objects[object].m_state)
    {
    case 0:
        if (HitObject(object, 8.0f, 1.0f))
            PlayObjectSound(object, 0);
        break;
    case 1:
        FlyObject(object, 1024, 4.0f);
        break;
    case 3:
        RollObject(object, 1024);
        break;
    }
    return 1;
}

// FUNCTION: SPEL 0x0043ece0
int CollideType18(int)
{
    return 1;
}

// FUNCTION: SPEL 0x0043ed20
int HandleType24(int object)
{
    int other = g_playerObject;
    switch (g_objects[object].m_state)
    {
    case 0:
        if (TouchesPlayer(object, &other))
        {
            StartLeafs(g_playerObject, g_playerObject);
            g_objects[object].m_state = 1;
        }
        break;
    case 1:
        if (!TouchesPlayer(object, &other))
            g_objects[object].m_state = 0;
        break;
    }
    return 1;
}

// FUNCTION: SPEL 0x0043edb0
int CollideType24(int)
{
    return 1;
}

// FUNCTION: SPEL 0x0043edf0
int HandleType20(int object)
{
    g_objects[object].GetVelocity() *= 0.9f;
    g_objects[object].m_turnSpeed *= 0.9f;
    int other = g_playerObject;
    switch (g_objects[object].m_state)
    {
    case 0:
        if (TouchesPlayer(object, &other))
        {
            StartMail(object, object);
            g_objects[object].m_state = 1;
        }
        break;
    case 1:
        if (!TouchesPlayer(object, &other))
            g_objects[object].m_state = 0;
        break;
    }
    return 1;
}

// FUNCTION: SPEL 0x0043eec0
int CollideType20(int)
{
    return 1;
}

// Whether the player's car, or what hangs behind it, touches the object.
// FUNCTION: SPEL 0x0043efc0
int TouchesPlayer(int object, int* other)
{
    if (DoObjectsTouch(object, g_playerObject))
    {
        *other = g_playerObject;
        return 1;
    }
    if (g_objects[g_playerObject].m_unk0x40 != -1 && DoObjectsTouch(object, g_objects[g_playerObject].m_unk0x40))
    {
        *other = g_objects[g_playerObject].m_unk0x40;
        return 1;
    }
    return 0;
}

// FUNCTION: SPEL 0x0043f040
int IsNear(int object, int other, float distance)
{
    g_objects[object].GetMesh();
    int mesh = g_objects[other].GetMesh();
    Vector3& otherPosition = g_objectTypes[g_objects[other].m_type].m_position;
    Vector3& position = g_objectTypes[g_objects[object].m_type].m_position;
    float x = position.x - otherPosition.x;
    float z = position.z - otherPosition.z;
    float reach = g_meshes[mesh].m_bounds.m_radius;
    reach += distance;
    if (x * x + z * z < reach * reach)
        return 1;
    return 0;
}

// FUNCTION: SPEL 0x0043f100
int HandleType1(int object)
{
    Log("Handle object %d with type play sample\n", object);
    PlayObjectSound(object, 1);
    return 1;
}

// FUNCTION: SPEL 0x0043f130
int HandleType10(int object)
{
    g_objects[object].GetVelocity() *= 0.9f;
    g_objects[object].m_turnSpeed *= 0.9f;
    return 1;
}

// FUNCTION: SPEL 0x0043f1a0
int HandleAnimation(int object)
{
    g_animTypes.Update(object);
    return 1;
}

// FUNCTION: SPEL 0x0043f1c0
int HandleStartLights(int object)
{
    if (g_startLights == 1 && g_animTypes.Update(object))
        g_startLights = 0;
    return 1;
}

// From degrees to steps of the table of sines.
inline float ToTableAngle(float degrees)
{
    return degrees * (g_sineScale * (1.0f / 360.0f));
}

// That these two were functions is a guess: PlaceObject only matches with them.
inline void SetName(int object, const std::string& name)
{
    g_objects[object].SetName(name);
}

inline void SetState(int object, int state)
{
    g_objects[object].m_state = state;
}

// Makes an object of a stage with the handlers and the body of its type. Objects with a texture of their own share
// it through the cache, when they have one of four types. GetAnim changes the extension of path into INI.
// FUNCTION: SPEL 0x0043f1f0
void PlaceObject(int type, const char* name, char* path, Vector3 angle, Vector3 position, int sample, int chunk,
                 int hasOwnTexture)
{
    int texture;
    int mesh;
    Vector3 velocity(0.0f, 0.0f, 0.0f);

    bool isLoaded = g_animSystem.IsLoaded(name);
    if (hasOwnTexture)
    {
        switch (type)
        {
        case 11:
        case 14:
            Log("%s[%d] : Cached object CACHE_PIPELINE_1 found\n", SOURCE, 287);
            if (!g_textureCache.IsFilled(0))
            {
                Log("%s[%d] : First time, filling the cache CACHE_PIPELINE_1 \n", SOURCE, 289);
                GetAnim(name, path, &mesh, &texture, hasOwnTexture, 1);
                g_textureCache.Fill(0, texture);
                Log("Texture cache CACHE_PIPELINE_1 filled\n");
            }
            else
            {
                Log("%s[%d] : Cache CACHE_PIPELINE_1 allready filled, loading only to sysmem\n", SOURCE, 294);
                GetAnim(name, path, &mesh, &texture, hasOwnTexture, 0);
                g_textureCache.Add(0, texture);
                Log("Added texture to cache CACHE_PIPELINE_1 \n");
            }
            break;
        case 16:
        case 17:
            Log("%s[%d] : Cached object CACHE_PIPELINE_2 found\n", SOURCE, 304);
            if (!g_textureCache.IsFilled(1))
            {
                Log("%s[%d] : First time, filling the cache CACHE_PIPELINE_2 \n", SOURCE, 306);
                GetAnim(name, path, &mesh, &texture, hasOwnTexture, 1);
                g_textureCache.Fill(1, texture);
                Log("Texture cache CACHE_PIPELINE_2 filled\n");
            }
            else
            {
                Log("%s[%d] : Cache CACHE_PIPELINE_2 allready filled, loading only to sysmem\n", SOURCE, 311);
                GetAnim(name, path, &mesh, &texture, hasOwnTexture, 0);
                g_textureCache.Add(1, texture);
                Log("Added texture to cache CACHE_PIPELINE_2 \n");
            }
            break;
        default:
            if (!isLoaded)
                GetAnim(name, path, &mesh, &texture, hasOwnTexture, 1);
            break;
        }
    }
    else if (!isLoaded)
        GetAnim(name, path, &mesh, &texture, 0, 1);
    if (!isLoaded && (mesh < 0 || texture < 0))
        FatalError("(%s):%d. Anim %s not found in etappe?.ini file", SOURCE, 342, name);

    angle.x = ToTableAngle(angle.x);
    angle.y = -ToTableAngle(angle.y);
    angle.z = ToTableAngle(angle.z);
    int (*handler)(int) = GetStaticHandler(type);
    int (*hit)(int) = GetStaticCollisionHandler(type);
    int object;
    Log("Creating object ");
    if (isLoaded)
    {
        Log("based on 3D anim\n");
        int list = g_animSystem.Find(name);
        object = CreateObjectFromList(position, angle, list, 0, handler, hit, 0, sample);
    }
    else
    {
        Log("based on mesh/texture\n");
        object = CreateObject(position, angle, mesh, texture, handler, hit, 0, sample);
    }
    g_objects[object].m_chunk = chunk;
    Log("Object created succesfully\n");

    switch (type)
    {
    case 2:
        SetObjectSound(object, "PION_HIT_CAR");
        break;
    case 7:
        SetObjectSound(object, "PAAL_HIT_CAR");
        break;
    case 3:
        SetObjectSound(object, "PAAL_HIT_CAR");
        break;
    case 1:
        SetObjectSource(object, sample);
        break;
    case 5:
    case 14:
    case 17:
        MakeBody0(object, velocity);
        break;
    case 8:
        MakeBody13000(object, velocity);
        break;
    case 9:
        MakeCop(object);
        break;
    case 10:
        MakeBody1300(object, velocity);
        break;
    case 12:
        init_ot_animation(object);
        break;
    case 13:
        Log("Loading start anim= [%s]\n", name);
        init_ot_start_anim(object);
        break;
    case 15:
        MakeBody0(object, velocity);
        init_ot_animation(object);
        break;
    case 18:
        SetObjectSound(object, "PAAL_HIT_GROUND");
        SetName(object, name);
        break;
    case 22:
        SetObjectSound(object, "PION_HIT_CAR");
        SetState(object, 0);
        break;
    case 21:
        MakeBody400(object, velocity);
        break;
    case 20:
        MakeBody300(object, velocity);
        break;
    case 19:
        MakeBody300Too(object, velocity);
        break;
    case 25:
        InitBonus(object, name);
        break;
    }
}

// FUNCTION: SPEL 0x0043f970
void SetObjectSource(int object, int type)
{
    Log("Adding object %d with type play sample!\n", type);
    if (type != -1)
    {
        int sample = g_sndEngine.m_sources.Add(type);
        g_objects[object].m_sample = sample;
        g_objects[object].m_unk0x64 = 1;
    }
}

// FUNCTION: SPEL 0x0043f9c0
void MakeBody0(int object, Vector3 velocity)
{
    SetObjectBody(object, velocity, 0.0f, 0.0f, 0.1f, 4.0f, 1.0f);
    AddMovingObject(object);
}

// FUNCTION: SPEL 0x0043fa10
void MakeBody13000(int object, Vector3 velocity)
{
    SetObjectBody(object, velocity, 0.0f, 13000.0f, 0.2f, 4.0f, 1.0f);
    AddMovingObject(object);
}

// FUNCTION: SPEL 0x0043fa60
void MakeBody1300(int object, Vector3 velocity)
{
    SetObjectBody(object, velocity, 0.0f, 1300.0f, 0.2f, 4.0f, 1.0f);
    AddMovingObject(object);
}

// FUNCTION: SPEL 0x0043fab0
void MakeBody400(int object, Vector3 velocity)
{
    SetObjectBody(object, velocity, 0.0f, 400.0f, 0.2f, 4.0f, 1.0f);
    AddMovingObject(object);
}

// Nothing calls this one.
// FUNCTION: SPEL 0x0043fb00
void MakeBody100(int object, Vector3 velocity)
{
    SetObjectBody(object, velocity, 0.0f, 100.0f, 0.2f, 4.0f, 1.0f);
    AddMovingObject(object);
}

// FUNCTION: SPEL 0x0043fb50
void MakeBody300(int object, Vector3 velocity)
{
    SetObjectBody(object, velocity, 0.0f, 300.0f, 0.2f, 4.0f, 1.0f);
    AddMovingObject(object);
}

// FUNCTION: SPEL 0x0043fba0
void MakeBody300Too(int object, Vector3 velocity)
{
    SetObjectBody(object, velocity, 0.0f, 300.0f, 0.2f, 4.0f, 1.0f);
    AddMovingObject(object);
}

// FUNCTION: SPEL 0x0043fbf0
void init_ot_animation(int object)
{
    Log("init_ot_animation\n");
    g_animTypes.AddObject(object);
    g_objects[object].m_unk0x64 = 1;
}

// FUNCTION: SPEL 0x0043fc30
void init_ot_start_anim(int object)
{
    Log("init_ot_start_anim\n");
    g_animTypes.AddObject(object);
    g_objects[object].m_unk0x64 = 1;
    g_startLights = 0;
}

// FUNCTION: SPEL 0x0043fca0
int HandleType21(int object)
{
    g_objects[object].GetVelocity() *= 0.95f;
    g_objects[object].m_turnSpeed *= 0.95f;
    return 1;
}

// FUNCTION: SPEL 0x0043fd10
int CollideType21(int)
{
    return 1;
}

// FUNCTION: SPEL 0x0043fd50
int HandleType22(int object)
{
    switch (g_objects[object].m_state)
    {
    case 0:
        if (HitObject(object, 3.5f, 0.0f))
        {
            StartPaper(object, g_playerObject);
            PlayObjectSound(object, 0);
        }
        break;
    case 1:
        FlyObject(object, 1024, 4.2f);
        break;
    case 3:
        RollObject(object, 1024);
        break;
    }
    return 1;
}

// FUNCTION: SPEL 0x0043fde0
int CollideType22(int)
{
    return 1;
}

// FUNCTION: SPEL 0x0043fe20
int HandleType2(int object)
{
    switch (g_objects[object].m_state)
    {
    case 0:
        if (HitObject(object, 4.0f, 0.0f))
            PlayObjectSound(object, 0);
        break;
    case 1:
        FlyObject(object, 1024, 2.0f);
        break;
    case 3:
        RollObject(object, 1024);
        break;
    }
    return 1;
}

// FUNCTION: SPEL 0x0043fed0
int HandleTrafficLight(int object)
{
    switch (g_trafficLight)
    {
    case 3:
        g_objectTypes[g_objects[object].m_type].m_index = 0;
        break;
    case 2:
        g_objectTypes[g_objects[object].m_type].m_index = 1;
        break;
    case 0:
        g_objectTypes[g_objects[object].m_type].m_index = 2;
        break;
    }
    UpdateTrafficLights();
    return 1;
}

// FUNCTION: SPEL 0x0043ff90
void UpdateTrafficLights()
{
    if (IsTimerExpired(1))
    {
        switch (g_trafficLight)
        {
        case 3:
            SetTimerLimit(1, 500);
            g_trafficLight = 2;
            break;
        case 2:
            SetTimerLimit(1, 5000);
            g_trafficLight = 0;
            break;
        case 0:
            SetTimerLimit(1, 5000);
            g_trafficLight = 3;
            break;
        }
    }
}

// FUNCTION: SPEL 0x00440000
void InitTrafficLights()
{
    CreateTimer(1, 5000, 1);
    ResetTimer(1);
    g_trafficLight = 0;
}

// FUNCTION: SPEL 0x00440060
int HandleType19(int object)
{
    g_objects[object].GetVelocity() *= 0.9f;
    g_objects[object].m_turnSpeed *= 0.9f;
    int other = g_playerObject;
    switch (g_objects[object].m_state)
    {
    case 0:
        if (TouchesPlayer(object, &other))
        {
            StartTrash(object, object);
            g_objects[object].m_state = 1;
        }
        break;
    case 1:
        if (!TouchesPlayer(object, &other))
            g_objects[object].m_state = 0;
        break;
    }
    return 1;
}

// FUNCTION: SPEL 0x00440130
int CollideType19(int)
{
    return 1;
}

// FUNCTION: SPEL 0x00440170
int HandleType26(int object)
{
    int other = g_playerObject;
    if (!g_objects[object].m_state && TouchesPlayer(object, &other))
        StartWheelWater(g_playerObject, g_playerObject);
    return 1;
}

// FUNCTION: SPEL 0x004401c0
int CollideType26(int)
{
    return 1;
}

// Both cases show the same picture, so the object does not blink.
// FUNCTION: SPEL 0x00440200
int HandleType6(int object)
{
    switch (g_unk0x0054d340)
    {
    case 0:
        g_objectTypes[g_objects[object].m_type].m_index = 0;
        break;
    case 1:
        g_objectTypes[g_objects[object].m_type].m_index = 0;
        break;
    }
    UpdateType6();
    return 1;
}

// FUNCTION: SPEL 0x00440250
void UpdateType6()
{
    if (IsTimerExpired(5))
    {
        if (!g_unk0x0054d340)
        {
            g_unk0x0054d340 = 1;
            SetTimerLimit(5, 1000);
        }
        else
        {
            g_unk0x0054d340 = 0;
            SetTimerLimit(5, 500);
        }
    }
}

// FUNCTION: SPEL 0x004402a0
void InitType6()
{
    CreateTimer(5, 500, 1);
    ResetTimer(5);
}

// FUNCTION: SPEL 0x004402f0
int HandleType8(int object)
{
    g_objects[object].GetVelocity() *= 0.95f;
    g_objects[object].m_turnSpeed *= 0.95f;
    switch (g_unk0x0054d344)
    {
    case 1:
        g_objectTypes[g_objects[object].m_type].m_index = 0;
        break;
    case 0:
        g_objectTypes[g_objects[object].m_type].m_index = 1;
        break;
    }
    UpdateType8();
    return 1;
}

// FUNCTION: SPEL 0x004403b0
void UpdateType8()
{
    if (IsTimerExpired(7))
    {
        if (!g_unk0x0054d344)
        {
            g_unk0x0054d344 = 1;
            SetTimerLimit(7, 1000);
        }
        else
        {
            g_unk0x0054d344 = 0;
            SetTimerLimit(7, 500);
        }
    }
}

// FUNCTION: SPEL 0x00440400
void InitType8()
{
    CreateTimer(7, 500, 1);
    ResetTimer(7);
}

// FUNCTION: SPEL 0x00440450
int HandleType3(int object)
{
    switch (g_objects[object].m_state)
    {
    case 0:
        if (HitObject(object, 4.2f, 0.0f))
            PlayObjectSound(object, 0);
        break;
    case 1:
        FlyObject(object, 1024, 2.0f);
        break;
    case 3:
        RollObject(object, 1024);
        break;
    }
    return 1;
}
