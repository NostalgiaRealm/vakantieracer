// Trailers: caravans and the like behind a car. Original file: RED\Game\prog\car_trailer.cpp. The ones
// before 0x00420420 lie between car_snd.cpp and it, so for these the file is a guess. The names are
// ours.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include <iostream>

// GLOBAL: SPEL 0x00519a49
// _Ios_init

// GLOBAL: SPEL 0x00519a48
// _Wios_init

#include <math.h>

#include "../dxdraw/initlib.h"
#include "../engine/animsys.h"
#include "../engine/d3dutils.h"
#include "../engine/ifc_main.h"
#include "../engine/math3d.h"
#include "../engine/mesh.h"
#include "../engine/obj_main.h"
#include "../engine/object.h"
#include "../engine/timing.h"
#include "car_trailer.h"
#include "car_whl.h"
#include "plr_car.h"
#include "settings.h"
#include "vehicles.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\car_trailer.cpp"

Vector3 GetTyreForce(int object, float slip, int wheel, float steer); // 0x00418ac0
float GetWidth(int object);                                           // 0x004196d0
float GetLength(int object);                                          // 0x00419710
void SetShadow(int object);                                           // 0x00419c80
int DropOnGround(int object);                                         // 0x0041c9b0
bool IsObjectClear(int object);                                       // 0x0047e540
void GetTrailerForce(MotionState* state, int object);
int HandleTrailer(int object);

// GLOBAL: SPEL 0x00519a50
Trailer g_trailerRecords[TRAILER_COUNT];

// FUNCTION: SPEL 0x0041ec40
bool Trailer::SetObject(int object)
{
    if (object < 0)
        return false;
    m_object = object;
    return true;
}

// FUNCTION: SPEL 0x0041ec60
bool Trailer::SetPuller(int object)
{
    if (object < 0)
        return false;
    m_puller = object;
    return true;
}

// Hangs the trailer behind the object in front. It does not use the last two values. Not equal: one
// instruction comes earlier than in the original.
// FUNCTION: SPEL 0x0041ec80
int Trailer::Attach(int object, int puller, float spring, float damper)
{
    SetObject(object);
    SetPuller(puller);
    int mesh = g_objects[m_object].GetMesh();
    m_ownHitch.x = (g_meshes[mesh].m_bounds.m_corners[6].x + g_meshes[mesh].m_bounds.m_corners[0].x) * 0.5f;
    m_ownHitch.y = g_meshes[mesh].m_bounds.m_corners[6].y;
    m_ownHitch.z = g_meshes[mesh].m_bounds.m_corners[6].z + 0.1f;
    mesh = g_objects[m_puller].GetMesh();
    m_pullerHitch.x = (g_meshes[mesh].m_bounds.m_corners[6].x + g_meshes[mesh].m_bounds.m_corners[0].x) * 0.5f;
    m_pullerHitch.y = g_meshes[mesh].m_bounds.m_corners[0].y;
    m_pullerHitch.z = g_meshes[mesh].m_bounds.m_corners[0].z - 0.1f;
    Snap(m_puller);
    m_damper = 8000.0f;
    m_spring = 16000.0f;
    g_objects[m_puller].m_unk0x40 = object;
    g_objects[object].m_unk0x44 = m_puller;
    g_objects[object].m_unk0x40 = -1;
    g_objects[object].m_unk0x64 = 1;
    EnableBlending();
    D3DLVERTEX vertex = g_meshes[g_objectTypes[g_objects[object].GetSubObject(8)].m_mesh].GetVertex(0);
    m_shadowAlpha = RGBA_GETALPHA(vertex.color);
    return 0;
}

// FUNCTION: SPEL 0x0041ee80
void Trailer::Detach()
{
    g_objects[m_puller].m_unk0x40 = -1;
    g_objects[m_object].m_unk0x44 = -1;
    m_object = -1;
    m_puller = -1;
    m_damper = 0.0f;
    m_spring = 0.0f;
    m_pullerHitch = Vector3(0.0f, 0.0f, 0.0f);
    m_ownHitch = Vector3(0.0f, 0.0f, 0.0f);
    m_isHitched = false;
    m_looseTime = 0.0f;
}

// The handler of a trailer. One that hangs too far from its hitch comes loose, and snaps back after a
// while. One that stands at more than a right angle is turned back. The parentheses, and the speeds that are
// reached through their vector, give the order of the original. Not equal: two addresses are added up in the
// other order.
// FUNCTION: SPEL 0x0041ef00
int Trailer::Handle()
{
    if (g_objectTypes[g_objects[m_object].m_type].m_angle >= 4096.0f)
        g_objectTypes[g_objects[m_object].m_type].m_angle -= 4096.0f;
    if (g_objectTypes[g_objects[m_object].m_type].m_angle < 0.0f)
        g_objectTypes[g_objects[m_object].m_type].m_angle += 4096.0f;
    if (g_objectTypes[g_objects[m_puller].m_type].m_angle >= 4096.0f)
        g_objectTypes[g_objects[m_puller].m_type].m_angle -= 4096.0f;
    if (g_objectTypes[g_objects[m_puller].m_type].m_angle < 0.0f)
        g_objectTypes[g_objects[m_puller].m_type].m_angle += 4096.0f;
    if (m_isHitched)
    {
        Vector3 own = RotateVector(m_ownHitch, g_objectTypes[g_objects[m_object].m_type].m_matrix);
        own += g_objectTypes[g_objects[m_object].m_type].m_position;
        Vector3 other = RotateVector(m_pullerHitch, g_objectTypes[g_objects[m_puller].m_type].m_matrix);
        other += g_objectTypes[g_objects[m_puller].m_type].m_position;
        float dx = own.x - other.x;
        float dz = (own.z - other.z);
        float square = (dx * dx) + dz * dz;
        float distance = (float)sqrt(square);
        float angle = g_objectTypes[g_objects[m_object].m_type].m_angle -
                      g_objectTypes[g_objects[m_puller].m_type].m_angle;
        if (angle < -2048.0f)
            angle += 4096.0f;
        if (angle > 2048.0f)
            angle -= 4096.0f;
        if (distance > 15.0f)
        {
            if (distance > 25.0f)
            {
                m_isHitched = false;
                g_objects[m_object].m_unk0x18 |= 8;
                if ((g_objects[m_object].m_turnSpeed) > 2.0f)
                    g_objects[m_object].m_turnSpeed = 2.0f;
                else if (g_objects[m_object].m_turnSpeed < -2.0f)
                    g_objects[m_object].m_turnSpeed = -2.0f;
                return 0;
            }
            g_objects[m_object].m_unk0x18 |= 8;
        }
        if (fabs(angle) > 1024.0)
        {
            if (g_objects[m_puller].m_speed < 0.0f)
            {
                if (angle > 1024.0f)
                    g_objects[m_object].GetTurnSpeed().y -= g_timing.GetUnk0x0c() * (angle - 1024.0f) * 0.5f;
                if (angle < -1024.0f)
                    g_objects[m_object].m_turnSpeed += g_timing.GetUnk0x0c() * fabs(angle + 1024.0f) * 0.5;
                Vector3 drag;
                drag.x = 0.0f;
                drag.y = 0.0f;
                drag.z = g_objects[m_puller].m_speed * 2000.0f;
                g_objects[m_puller].AddForce(-drag, m_pullerHitch);
            }
            else
            {
                if (angle > 1024.0f)
                    g_objects[m_object].GetTurnSpeed().y -= g_timing.GetUnk0x0c() * (angle - 1024.0f) * 0.05f;
                if (angle < -1024.0f)
                    g_objects[m_object].m_turnSpeed += g_timing.GetUnk0x0c() * fabs(angle + 1024.0f) * 0.05f;
            }
        }
        if (fabs(g_objects[m_object].m_speed) > 1.0 && m_puller == g_playerObject)
        {
            float mass = 1.0f / (g_objects[m_object].m_inverseMass);
            if (g_objects[m_puller].m_speed < 0.0f)
            {
                Vector3 force = GetForce();
                g_objects[m_puller].AddForce(Vector3(-(Sine(angle) * mass * -0.49f), 0.0f, -force.z), m_pullerHitch);
            }
            else
            {
                float turn = g_objectTypes[g_objects[m_object].m_type].m_angle -
                             g_objectTypes[g_objects[m_puller].m_type].m_angle;
                Vector3 drag;
                drag.z = Cosine(turn) * mass * 1.96f;
                drag.x = Sine(turn) * mass * -0.98f;
                g_objects[m_puller].AddForce(Vector3(-drag.x, 0.0f, -drag.z), m_pullerHitch);
            }
        }
        StopGhost();
    }
    else
    {
        g_objects[m_object].GetVelocity().x -= g_timing.GetUnk0x0c() * g_objects[m_object].m_sideSpeed * 2.0f;
        g_objects[m_object].GetVelocity().z -= g_timing.GetUnk0x0c() * g_objects[m_object].m_speed;
        g_objects[m_object].GetTurnSpeed().y -= g_timing.GetUnk0x0c() * g_objects[m_object].m_turnSpeed * 5.0f;
        if (m_looseTime > 2.0f)
        {
            Snap(m_puller);
            g_objects[m_object].m_unk0x18 |= 8;
            m_looseTime = 0.0f;
        }
        else
            m_looseTime += g_timing.GetUnk0x0c();
    }
    if (!(g_objects[m_object].m_unk0x18 & 4))
        Pull();
    HandleSteeredWheels(m_object, 1);
    Fade();
    return 0;
}

// Puts the trailer behind the object, in line with it. The parentheses around the
// lengths and the turn speed give the order of the original.
// FUNCTION: SPEL 0x0041f720
void Trailer::Snap(int puller)
{
    g_objects[m_object].m_unk0x44 = puller;
    g_objects[puller].m_unk0x40 = m_object;
    float pullerLength = ((float)sqrt(m_pullerHitch.x * m_pullerHitch.x + m_pullerHitch.z * m_pullerHitch.z));
    float ownLength = ((float)sqrt(m_ownHitch.x * m_ownHitch.x + m_ownHitch.z * m_ownHitch.z));
    float length = pullerLength + ownLength;
    g_objects[m_object].m_chunk = g_objects[puller].m_chunk;
    g_objectTypes[g_objects[m_object].m_type].GetAngles() = g_objectTypes[g_objects[puller].m_type].GetAngles();
    g_objectTypes[g_objects[m_object].m_type].m_position = g_objectTypes[g_objects[puller].m_type].m_position;
    g_objects[m_object].GetVelocity() = g_objects[puller].GetVelocity();
    g_objects[m_object].m_turnSpeed = (g_objects[puller].m_turnSpeed);
    g_objectTypes[g_objects[m_object].m_type].m_position.x +=
        Sine(g_objectTypes[g_objects[m_object].m_type].m_angle) * length;
    g_objectTypes[g_objects[m_object].m_type].m_position.z -=
        Cosine(g_objectTypes[g_objects[m_object].m_type].m_angle) * length;
    g_objectTypes[g_objects[m_object].m_type].UpdateMatrix();
    m_isHitched = true;
    g_objectTypes[g_objects[m_object].GetSubObject(4)].m_isVisible = true;
    g_objectTypes[g_objects[m_object].GetSubObject(5)].m_isVisible = true;
    g_objectTypes[g_objects[m_object].GetSubObject(6)].m_isVisible = true;
    g_objectTypes[g_objects[m_object].GetSubObject(7)].m_isVisible = true;
}

// Lets the trailer touch things again when it can be seen well enough and touches nothing.
// FUNCTION: SPEL 0x0041fa10
void Trailer::StopGhost()
{
    int alpha = g_objects[m_object].GetVertexColor() >> 24;
    if (alpha >= 128 && (g_objects[m_object].m_unk0x18 & 8) && IsObjectClear(m_object) == true)
        g_objects[m_object].m_unk0x18 ^= 8;
}

// FUNCTION: SPEL 0x0041fa80
void Trailer::Pull()
{
    if (m_isHitched)
        g_objects[m_object].AddForce(GetForce(), m_ownHitch);
}

// The force of the hitch on the trailer, seen from the trailer: a spring between the two hitches and a
// damper, with a limit. The parentheses around the turn speeds give the order of the original.
// FUNCTION: SPEL 0x0041faf0
Vector3 Trailer::GetForce()
{
    Vector3 own = RotateVector(m_ownHitch, g_objectTypes[g_objects[m_object].m_type].m_matrix);
    own += g_objectTypes[g_objects[m_object].m_type].m_position;
    Vector3 other = RotateVector(m_pullerHitch, g_objectTypes[g_objects[m_puller].m_type].m_matrix);
    other += g_objectTypes[g_objects[m_puller].m_type].m_position;
    Vector3 distance = own - other;

    // The speed that the hitch gets from the turning goes into own as well.
    own.x = m_ownHitch.z * -0.1f;
    own.y = 0.0f;
    own.z = m_ownHitch.x * 0.1f;
    own = (g_objects[m_object].m_turnSpeed) * own;
    Vector3 speed = g_objects[m_object].GetVelocity() + own;
    speed = RotateVector(speed, g_objectTypes[g_objects[m_object].m_type].m_matrix);
    own.x = m_pullerHitch.z * -0.1f;
    own.y = 0.0f;
    own.z = m_pullerHitch.x * 0.1f;
    own = (g_objects[m_puller].m_turnSpeed) * own;
    Vector3 otherSpeed = g_objects[m_puller].GetVelocity() + own;
    otherSpeed = RotateVector(otherSpeed, g_objectTypes[g_objects[m_puller].m_type].m_matrix);
    Vector3 difference = speed - otherSpeed;

    difference = RotateVector(difference, TransposeMatrix(g_objectTypes[g_objects[m_object].m_type].m_matrix));
    distance = RotateVector(distance, TransposeMatrix(g_objectTypes[g_objects[m_object].m_type].m_matrix));
    Vector3 force = -difference * m_damper - distance * m_spring;
    if (force.x > 40000.0f)
        force.x = 40000.0f;
    else if (force.x < -40000.0f)
        force.x = -40000.0f;
    if (force.z > 80000.0f)
        force.z = 80000.0f;
    else if (force.z < -80000.0f)
        force.z = -80000.0f;
    return force;
}

// FUNCTION: SPEL 0x0041fff0
void Trailer::EnableBlending()
{
    for (int i = 0; i < g_objects[m_object].m_subObjectCount; i++)
    {
        if (g_alphaBlending)
        {
            int& mode = g_objectTypes[g_objects[m_object].GetSubObject(i)].m_shadeMode;
            if (mode != 2 && mode != 1)
                mode = 3;
        }
    }
}

// A trailer that nothing may touch is half visible. One that came loose loses four of its parts, probably
// its lights, and disappears.
// FUNCTION: SPEL 0x00420070
void Trailer::Fade()
{
    unsigned int color = g_objects[m_object].GetVertexColor();
    int red = RGBA_GETRED(color);
    int green = RGBA_GETGREEN(color);
    int blue = RGBA_GETBLUE(color);
    int alpha = RGBA_GETALPHA(color);
    if ((g_objects[m_object].m_unk0x18 & 8) && m_isHitched == true)
    {
        if (alpha > 128)
        {
            alpha = (float)alpha - g_timing.GetUnk0x0c() * 128.0f;
            if (alpha < 128)
                alpha = 128;
        }
        else if (alpha < 128)
        {
            alpha = alpha + g_timing.GetUnk0x0c() * 128.0f;
            if (alpha > 128)
                alpha = 128;
        }
        g_objects[m_object].SetVertexColor(RGBA_MAKE(red, green, blue, alpha));
        SetShadowAlpha(alpha);
    }
    else if (m_isHitched == true)
    {
        alpha = alpha + g_timing.GetUnk0x0c() * 128.0f;
        if (alpha >= 255)
        {
            alpha = 255;
            SetShadow(m_object);
        }
        g_objects[m_object].SetVertexColor(RGBA_MAKE(red, green, blue, alpha));
        SetShadowAlpha(alpha);
    }
    else
    {
        g_objectTypes[g_objects[m_object].GetSubObject(4)].m_isVisible = false;
        g_objectTypes[g_objects[m_object].GetSubObject(5)].m_isVisible = false;
        g_objectTypes[g_objects[m_object].GetSubObject(6)].m_isVisible = false;
        g_objectTypes[g_objects[m_object].GetSubObject(7)].m_isVisible = false;
        if (m_looseTime > 0.0f)
        {
            g_objects[m_object].m_unk0x3c = -1;
            alpha = (float)alpha - g_timing.GetUnk0x0c() * 128.0f;
            if (alpha < 0)
                alpha = 0;
            g_objects[m_object].SetVertexColor(RGBA_MAKE(red, green, blue, alpha));
            SetShadowAlpha(alpha);
        }
    }
}

// FUNCTION: SPEL 0x004202f0
void Trailer::SetShadowAlpha(int alpha)
{
    if (alpha > m_shadowAlpha)
        alpha = m_shadowAlpha;
    int mesh = g_objectTypes[g_objects[m_object].GetSubObject(8)].m_mesh;
    D3DLVERTEX vertex = g_meshes[mesh].GetVertex(0);
    if (alpha != vertex.color >> 24)
    {
        unsigned int color = RGBA_SETALPHA(vertex.color, alpha);
        g_meshes[mesh].SetColor(color);
    }
}

// FUNCTION: SPEL 0x00420420
Vector3 Trailer::GetTyrePosition(int index)
{
    if (m_object == -1)
        FatalError("(%s):%d Tyre position requested from unitialized trailer", SOURCE, 903);
    if (index < 0 || index > 1)
        FatalError("(%s):%d Illegal tyre index (%d) requested", SOURCE, 910, index);
    Vector3 position = g_objectTypes[g_objects[m_object].GetSubObject(index + 2)].m_position;
    return position;
}

// These three are functions, because MakeTrailer gets other code without them.
inline Trailer& GetTrailer(int trailer)
{
    return g_trailerRecords[trailer];
}

inline void SetVisible(int type, bool isVisible)
{
    g_objectTypes[type].m_isVisible = isVisible;
}

inline void SetShadeMode(int type, int mode)
{
    g_objectTypes[type].m_shadeMode = mode;
}

// Makes the trailer with this name in the file with the cars and hangs it behind the object. When all
// trailers are used it writes behind the array. The text is not used.
// FUNCTION: SPEL 0x004204b0
int MakeTrailer(int object, std::string name)
{
    Vector3 velocity(0.0f, 0.0f, 0.0f);
    std::string text;
    float mass = (float)g_vehicles.Get(name.c_str()).GetMass();
    int trailer = 0;
    while (g_trailerRecords[trailer].m_object != -1 && trailer < TRAILER_COUNT)
        trailer++;
    int list = g_animSystem.Find(g_vehicles.Get(name).m_model.c_str());
    int index =
        CreateObjectFromList(g_objectTypes[g_objects[object].m_type].m_position,
                             g_objectTypes[g_objects[object].m_type].GetAngles(), list, 0, HandleTrailer, 0, 0, 0);
    if (index <= -1)
        return -1;
    g_objects[index].m_unk0x18 = 0x1f;
    g_objects[index].m_chunk = g_objects[object].m_chunk;
    g_objects[index].m_handler = DropOnGround;
    g_objects[index].m_getForce = GetTrailerForce;
    AlignWithRoad(index, g_objects[object].m_chunk, 1);
    int length = (int)(GetLength(index) * 10.0f);
    int width = (int)(GetWidth(index) * 10.0f);
    SetObjectBody(index, velocity, 0.0f, mass, 0.2f, (float)length, (float)width);
    AddMovingObject(index);
    SetShadow(index);
    int type = g_vehicles.Get(name.c_str()).GetType();
    InitWheels(type, index);
    SetVisible(g_objects[index].GetSubObject(0), false);
    SetVisible(g_objects[index].GetSubObject(1), false);
    if (g_alphaBlending && g_unk0x0054cbc2)
        SetShadeMode(g_objects[index].m_type, 3);
    GetTrailer(trailer).Attach(index, object, 16000.0f, 8000.0f);
    return index;
}

// FUNCTION: SPEL 0x004208f0
int FindTrailer(int object)
{
    if (object != -1)
    {
        for (int i = 0; i < TRAILER_COUNT; i++)
        {
            if (g_trailerRecords[i].m_object == object)
                return i;
        }
    }
    return -1;
}

// FUNCTION: SPEL 0x00420920
void AddTrailerTyreForce(int object)
{
    Vector3 position(0.0f, 0.0f, 0.0f);
    int trailer = FindTrailer(object);
    if (trailer == -1)
        FatalError("%s:%d The given object %d is not a trailer object", SOURCE, 1069, trailer);
    float side = g_objects[object].m_sideSpeed;
    float speed = g_objects[object].m_speed;
    if (speed * speed + side * side > 100.0f)
    {
        float slip;
        if (fabs(speed) < 0.1f)
            slip = 0.0f;
        else
            slip = -(float)atan(side / speed);
        g_objects[object].AddForce(GetTyreForce(object, slip, 0, 0.0f), position);
    }
}

// The force on the trailer when it is at the place and has the speed of the state. That the integrator
// calls it is a guess from the text of the message.
// FUNCTION: SPEL 0x00420a30
void GetTrailerForce(MotionState* state, int object)
{
    int trailer = FindTrailer(object);
    if (trailer == -1)
        FatalError("(%s):%d RK4 TrailerCallback function called for non trailer object", SOURCE, 1121);
    if (g_trailerRecords[trailer].m_isHitched == true)
    {
        Vector3 position = g_objectTypes[g_objects[object].m_type].m_position;
        Vector3 velocity = g_objects[object].GetVelocity();
        float angle = g_objectTypes[g_objects[object].m_type].m_angle;
        g_objectTypes[g_objects[object].m_type].m_position = state->m_position;
        g_objects[object].GetVelocity() = state->m_velocity;
        g_objectTypes[g_objects[object].m_type].m_angle = state->m_angle;
        g_objects[object].m_forceX = 0.0f;
        g_objects[object].m_forceZ = 0.0f;
        g_trailerRecords[trailer].Pull();
        // The three numbers one by one give other code.
        state->m_force = *(Vector3*)&g_objects[object].m_forceX;
        g_objectTypes[g_objects[object].m_type].m_position = position;
        g_objects[object].GetVelocity() = velocity;
        g_objectTypes[g_objects[object].m_type].m_angle = angle;
    }
    else
    {
        state->m_force.x = 0.0f;
        state->m_force.y = 0.0f;
        state->m_force.z = 0.0f;
    }
}

// FUNCTION: SPEL 0x00420c20
int HandleTrailer(int object)
{
    int trailer = FindTrailer(object);
    if (trailer == -1)
        FatalError("(%s):%d Object with index %d is not a trailer object", SOURCE, 1178, object);
    g_trailerRecords[trailer].Handle();
    return 0;
}

// SYNTHETIC: SPEL 0x0041ec30
// Trailer::~Trailer
