// Collisions of objects. Original file: RED\Engine\prog\obj_phys.CPP. The names are ours.
#include "../dxdraw/initlib.h"
#include "collision.h"
#include "math3d.h"
#include "object.h"

#define SOURCE "D:\\Work\\RED\\Engine\\prog\\obj_phys.CPP"

// GLOBAL: SPEL 0x00565b30
Collision g_collision;

// GLOBAL: SPEL 0x00565b58
float g_hitForce = 0.0f;

// The operators of the vectors in CollideWithRail call the constructor of a vector, as in the original,
// because of these functions: the compiler stops copying functions into a caller after so many of them.
inline float GetInverseMass(int object)
{
    return g_objects[object].m_inverseMass;
}

inline float GetInverseInertia(int object)
{
    return g_objects[object].m_inverseInertia;
}

inline float GetRestitution(int object)
{
    return g_objects[object].m_restitution;
}

inline void AddTurnSpeed(int object, float speed)
{
    g_objects[object].m_turnSpeed += speed;
}

inline void AddPitchSpeed(int object, float speed)
{
    g_objects[object].m_pitchSpeed += speed;
}

inline void SubtractRollSpeed(int object, float speed)
{
    g_objects[object].m_rollSpeed -= speed;
}

inline void SetUnk0xb4(int object, float value)
{
    g_objects[object].m_unk0xb4 = value;
}

// Turns a vector about the vertical axis. It leaves the height of the result unset.
// FUNCTION: SPEL 0x0047a650
Vector3 TurnVector(Vector3 vector, int angle)
{
    float sine = Sine(angle);
    float cosine = Cosine(angle);
    Vector3 result;
    result.x = vector.x * cosine - vector.z * sine;
    result.z = vector.x * sine + vector.z * cosine;
    return result;
}

// Not written yet. The comparison of HandleCollision needs it.
#pragma auto_inline(off) // else the compiler copies the empty stub into its callers
// STUB: SPEL 0x0047a6c0
void CollideWithObject(Collision* collision)
{
}
#pragma auto_inline(on)

// Pushes the object off the rail when it moves towards it.
// FUNCTION: SPEL 0x0047af10
void CollideWithRail(Collision* collision)
{
    int object = collision->m_object;
    Vector3 normal = collision->m_normal;
    Vector3 place = collision->m_place * 0.1f;
    Vector3 arm;
    arm.x = -place.z;
    arm.y = 0.0f;
    arm.z = place.x;
    // The parentheses give the order of the original.
    Vector3 velocity = arm * (g_objects[object].m_turnSpeed) + g_objects[object].GetVelocity();
    velocity.y = 0.0f;
    float lever = DotProduct(arm, normal);
    float impulse = DotProduct(velocity, normal);
    if (impulse > 0.0f)
        return;
    impulse = -(impulse * (GetRestitution(object) + 1.0f));
    if (GetInverseMass(object) == 0.0f && GetInverseInertia(object) == 0.0f)
        return;
    if (GetInverseMass(object) != 0.0f)
        impulse /= GetInverseMass(object);
    g_hitForce = impulse;

    Vector3 push = normal * (GetInverseMass(object) * impulse);
    float turn = GetInverseInertia(object) * impulse * lever * 0.34f;
    if (turn > 6.0f)
        turn = 6.0f;
    else if (turn < -6.0f)
        turn = -6.0f;
    g_objects[object].GetVelocity() += push;
    AddTurnSpeed(object, turn * 0.25f);
    AddPitchSpeed(object, GetInverseMass(object) * collision->m_normal.z * impulse * 16.0f);
    SubtractRollSpeed(object, GetInverseMass(object) * collision->m_normal.x * impulse * 16.0f);
    SetUnk0xb4(object, GetInverseMass(object) * impulse * 1.5f);
}

// FUNCTION: SPEL 0x0047b1e0
void HandleCollision()
{
    if (g_collision.m_isHit != 1)
        return;
    if (g_collision.m_isBetweenObjects == 0)
        CollideWithRail(&g_collision);
    else if (g_collision.m_isBetweenObjects == 1)
        CollideWithObject(&g_collision);
    else
        FatalError("%s[%d] : Unknown collision type [%d]\n", SOURCE, 241, g_collision.m_isBetweenObjects);
}

// FUNCTION: SPEL 0x0047b230
void RecordCollision(Box* box, Box* other, BoxHit* hit)
{
    if (hit->m_isHit != 1)
        return;
    g_collision.m_isHit = 1;
    if (!box->m_isObject)
    {
        if (!other->m_isObject)
            FatalError("%s[%d] : Two rails cannot collide\n", SOURCE, 257);
        g_collision.m_isBetweenObjects = 0;
        g_collision.m_object = other->m_object;
        g_collision.m_other = 0;
        g_collision.m_place = hit->m_place;
        GetEdgeNormal(&g_collision.m_normal, hit->m_edge, box, box->m_angle - other->m_angle);
    }
    else if (!other->m_isObject)
    {
        g_collision.m_isBetweenObjects = 0;
        g_collision.m_object = box->m_object;
        g_collision.m_other = 0;
        g_collision.m_place = hit->m_place;
        GetEdgeNormal(&g_collision.m_normal, hit->m_edge, box, 0);
        g_collision.m_normal = -g_collision.m_normal;
    }
    else
    {
        g_collision.m_isBetweenObjects = 1;
        g_collision.m_object = other->m_object;
        g_collision.m_other = box->m_object;
        g_collision.m_place = hit->m_place;
        GetEdgeNormal(&g_collision.m_normal, hit->m_edge, box, box->m_angle - other->m_angle);
    }
}

// FUNCTION: SPEL 0x0047b3c0
void ClearCollision()
{
    g_collision.m_isHit = 0;
}

// ClearCollision and IsCollision lie between obj_phys.cpp and Rd_main.cpp, so the file is a guess.
// FUNCTION: SPEL 0x0047b3d0
int IsCollision()
{
    return g_collision.m_isHit;
}
