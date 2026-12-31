// The sparks that fly off when a car hits something. Original file: RED\Game\prog\par_spark.cpp.
// Only the functions at 0x00448fb0 and 0x004492d0 name it. The functions before them lie between
// Par_Paper.cpp and this one, so for these the file is likely. CSparkEmitter, CSparkParticle and
// CreateSparkSystem are names from messages of the original, the other names are ours.
#include <iostream>

// GLOBAL: SPEL 0x0055addd
// _Ios_init

// GLOBAL: SPEL 0x0055addc
// _Wios_init

#include "../dxdraw/initlib.h"
#include "../engine/animsys.h"
#include "../engine/collision.h"
#include "../engine/d3dev.h"
#include "../engine/material.h"
#include "../engine/math3d.h"
#include "../engine/object.h"
#include "../engine/timing.h"
#include "par_main.h"
#include "par_trash.h"
#include "plr_car.h"
#include "settings.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\par_spark.cpp"

void SetLog(int target, int enabled); // 0x00491450

// VTABLE: SPEL 0x004e0788
class CSparkParticle : public CParticle
{
public:
    CSparkParticle(float lifeTime, float mass, Vector3* speed, Vector3* position);

    virtual bool DoUpdate(float time);
    bool Update(float time);
    void Draw();
    virtual void DoDraw();
    float GetGravity();

private:
    float m_gravity;
};

// Packed, as its base class is.
#pragma pack(push, 1)
// VTABLE: SPEL 0x004e0780
class CSparkEmitter : public CEmitter
{
public:
    CSparkEmitter(int count, D3DMATRIX matrix, Vector3 velocity, Vector3* direction);

    virtual bool DoUpdate(float time, float ground);
    void Draw(D3DMATRIX matrix);
    virtual void DoDraw(D3DMATRIX matrix);

private:
    CSparkParticle* m_particles;
};
#pragma pack(pop)

// D3DLVERTEX without a constructor: with one, the array gets a loop that the original does not have.
struct SparkVertex
{
    float x, y, z;
    DWORD reserved;
    DWORD color;
    DWORD specular;
    float tu, tv;
};

// As in par_trash.h, but for a whole angle. With the ones of math3d.h, which return a float, it does not match.
inline double GetSine(int angle)
{
    return g_sines[angle & g_sineMask];
}

inline double GetCosine(int angle)
{
    return g_cosines[angle & g_sineMask];
}

inline Vector3 GetNormalized(const Vector3& vector)
{
    float length = (float)sqrt(vector.x * vector.x + vector.y * vector.y + vector.z * vector.z);
    return vector / length;
}

// Turns it around the y axis and leaves the height out.
inline Vector3 GetTurned(const Vector3& vector, int angle)
{
    Vector3 result;
    result.x = (float)(GetCosine(angle) * vector.x - GetSine(angle) * vector.z);
    result.y = 0.0f;
    result.z = (float)(GetSine(angle) * vector.x + GetCosine(angle) * vector.z);
    return result;
}

// The brackets change the order of the code. With the operator of the vector it does not match.
inline void AddVector(Vector3* vector, const Vector3& other)
{
    vector->x += other.x;
    vector->y += other.y;
    vector->z = (vector->z) + other.z;
}

// The sparks start at the car, at the place of the last collision. The normalized speed is not used.
// FUNCTION: SPEL 0x004487b0
CEmitter* CreateSparkSystem(D3DMATRIX matrix, Vector3 velocity, Vector3 angle)
{
    Vector3 speed;
    speed.x = ((float)(GetCosine(angle.y) * velocity.x - GetSine(angle.y) * velocity.z));
    speed.y = 0.0f;
    speed.z = ((float)(GetCosine(angle.y) * velocity.z + GetSine(angle.y) * velocity.x));
    velocity = speed;
    GetNormalized(speed);
    speed.x += velocity.x * 5.0f;
    speed.y = 0.0f;
    speed.z += velocity.z * 5.0f;
    Vector3 position = g_playerMotion.m_position;
    Vector3 place = g_collision.m_place;
    int turn = (int)g_objectTypes[g_objects[g_collision.m_object].m_type].m_angle;
    AddVector(&position, GetTurned(place, turn));
    position.y += 5.0f;
    if (position.x < 0.01f && position.z < 0.01f)
    {
        position.x = 8.0f;
        position.z = -16.0f;
    }
    matrix._41 = position.x;
    matrix._42 = position.y;
    matrix._43 = position.z;
    Vector3 direction;
    direction.x = 1.0f;
    direction.y = 1.0f;
    direction.z = 1.0f;
    return new CSparkEmitter((int)(80.0f - g_timing.GetUnk0x0c() * (1.0f / 0.00325f)), matrix, speed, &direction);
}

// Each spark starts where the one before it ends up a quarter of a second later.
// FUNCTION: SPEL 0x00448a80
CSparkEmitter::CSparkEmitter(int count, D3DMATRIX matrix, Vector3 velocity, Vector3* direction)
    : CEmitter(matrix, velocity, direction)
{
    m_radius = 1.0f;
    m_texture = g_animSystem.FindTexture("S_SFX.PCX");
    Vector3 position;
    Vector3 speed;
    position.x = GetRandom(-m_radius, m_radius);
    position.y = 0.0f;
    position.z = GetRandom(-m_radius, m_radius);
    speed.x = GetRandom(position.x * -15.0f, position.x * 15.0f) * direction->x;
    speed.y = GetRandom(2.0f, 5.0f) * direction->y;
    speed.z = GetRandom(position.z * -15.0f, position.z * 15.0f) * direction->z;
    CSparkParticle* first = new CSparkParticle(GetRandom(0.0f, 1.0f), GetRandom(0.5f, 2.0f), &speed, &position);
    m_particles = first;
    position.x += speed.x * 0.25f;
    position.y += speed.y * 0.25f;
    position.z += speed.z * 0.25f;
    speed.y += first->GetGravity() * 0.25f;
    first->Add(new CSparkParticle(m_particles->GetLifeTime(), GetRandom(0.5f, 2.0f), &speed, &position));
    CSparkParticle* second = (CSparkParticle*)first->GetNext();
    for (int i = 2; i <= count / 2; i++)
    {
        position.x = GetRandom(-m_radius, m_radius);
        position.y = 0.0f;
        position.z = GetRandom(-m_radius, m_radius);
        speed.x = GetRandom(position.x * -15.0f, position.x * 15.0f) * direction->x;
        speed.y = GetRandom(2.0f, 5.0f) * direction->y;
        speed.z = GetRandom(position.z * -15.0f, position.z * 15.0f) * direction->z;
        second->Add(new CSparkParticle(GetRandom(0.0f, 1.0f), GetRandom(0.5f, 2.0f), &speed, &position));
        first = (CSparkParticle*)second->GetNext();
        position.x += speed.x * 0.25f;
        position.y += speed.y * 0.25f;
        position.z += speed.z * 0.25f;
        speed.y += first->GetGravity() * 0.25f;
        first->Add(new CSparkParticle(first->GetLifeTime(), GetRandom(0.5f, 2.0f), &speed, &position));
        second = (CSparkParticle*)first->GetNext();
    }
}

// FUNCTION: SPEL 0x00448ef0
bool CSparkEmitter::DoUpdate(float time, float ground)
{
    m_age += time;
    if (m_particles == 0)
        return false;
    m_matrix(3, 0) += m_speed.x * time;
    m_matrix(3, 1) += m_speed.y * time;
    m_matrix(3, 2) += m_speed.z * time;
    CSparkParticle* particle = m_particles;
    while (particle)
    {
        if (!particle->Update(time))
        {
            CSparkParticle* dead = particle;
            particle = (CSparkParticle*)particle->GetNext();
            m_particles = (CSparkParticle*)dead->Remove();
        }
        else
            particle = (CSparkParticle*)particle->GetNext();
    }
    return true;
}

// FUNCTION: SPEL 0x00448f90
void CSparkEmitter::Draw(D3DMATRIX matrix)
{
    DoDraw(matrix);
}

// Every other spark is only the end of the one before it.
// FUNCTION: SPEL 0x00448fb0
void CSparkEmitter::DoDraw(D3DMATRIX matrix)
{
    try
    {
        if (g_unk0x0054cbc2)
        {
            g_materials[g_defaultMaterial]->SetTexture(m_texture);
            g_d3dDevice.SetTexture(m_texture);
        }
        CSparkParticle* particle = m_particles;
        while (particle)
        {
            D3DMATRIX world = m_matrix;
            g_d3dDevice.SetWorld(world);
            particle->Draw();
            particle = (CSparkParticle*)particle->GetNext();
            if (particle)
                particle = (CSparkParticle*)particle->GetNext();
        }
    }
    catch (const char* message)
    {
        SetLog(0, 1);
        Log("GD EXCEPTION: %s (File: %s, Line: %s)\r\n", message, SOURCE, 247);
        SetLog(0, 0);
    }
    catch (...)
    {
        SetLog(0, 1);
        Log("GD EXCEPTION: Unknown exception in CSparkEmitter->Draw(). (File: %s, Line: %s)\r\n", SOURCE, 255);
        SetLog(0, 0);
    }
}

// FUNCTION: SPEL 0x00449180
CSparkParticle::CSparkParticle(float lifeTime, float mass, Vector3* speed, Vector3* position)
    : CParticle(lifeTime, mass, speed, position)
{
    m_unk0x40 = 1.0f;
    m_unk0x44 = 1.0f;
    m_unk0x48 = 1.0f;
    m_alpha = 1.0f;
    m_gravity = -10.0f;
}

// FUNCTION: SPEL 0x004491d0
bool CSparkParticle::DoUpdate(float time)
{
    m_age += time;
    if (m_age > m_lifeTime)
        return false;
    Vector3 force;
    force.x = m_force.x;
    force.y = m_force.y + m_gravity * m_mass;
    force.z = m_force.z;
    m_speed.x += force.x / m_mass * time;
    m_speed.y += force.y / m_mass * time;
    m_speed.z += force.z / m_mass * time;
    m_position.x += m_speed.x * time;
    m_position.y += m_speed.y * time;
    m_position.z += m_speed.z * time;
    if (m_age > m_lifeTime * 0.5)
    {
        float half = m_lifeTime * 0.5f;
        m_alpha = 1.0f - (m_age - half) / half;
    }
    return true;
}

// FUNCTION: SPEL 0x004492b0
bool CSparkParticle::Update(float time)
{
    return DoUpdate(time);
}

// FUNCTION: SPEL 0x004492c0
void CSparkParticle::Draw()
{
    DoDraw();
}

// Does not match yet, only because the original has the text of SOURCE three times and our build has it once.
// FUNCTION: SPEL 0x004492d0
void CSparkParticle::DoDraw()
{
    try
    {
        SparkVertex vertices[4];
        CParticle* next = GetNext();
        vertices[0].x = next->m_position.x;
        vertices[0].y = next->m_position.y;
        vertices[0].z = next->m_position.z;
        vertices[0].color = 0xffff0000;
        vertices[0].tu = 0.98828125f;
        vertices[0].tv = 0.98828125f;
        vertices[1].x = next->m_position.x + 0.5f;
        vertices[1].y = next->m_position.y;
        vertices[1].z = next->m_position.z;
        vertices[1].color = 0xffffff00;
        vertices[1].tu = 0.98828125f;
        vertices[1].tv = 0.98828125f;
        if (next)
        {
            vertices[2].x = m_position.x;
            vertices[2].y = m_position.y;
            vertices[2].z = m_position.z;
            vertices[2].color = (int)(m_alpha * 255.0f) << 24;
            vertices[2].tu = 0.98828125f;
            vertices[2].tv = 0.98828125f;
            vertices[3].x = vertices[0].x;
            vertices[3].y = vertices[0].y;
            vertices[3].z = vertices[0].z;
            vertices[3].color = 0xffff0000;
            vertices[3].tu = 0.98828125f;
            vertices[3].tv = 0.98828125f;
            if (GetDevice()->DrawPrimitive(D3DPT_TRIANGLESTRIP, D3DVT_LVERTEX, vertices, 4, 0))
                FatalError("%s (%d) DramPrimitive error\n", SOURCE, 368);
        }
    }
    catch (const char* message)
    {
        SetLog(0, 1);
        Log("GD EXCEPTION: %s (File: %s, Line: %s)\r\n", message, SOURCE, 376);
        SetLog(0, 0);
    }
    catch (...)
    {
        SetLog(0, 1);
        Log("GD EXCEPTION: Unknown exception in CSparkParticle->DoDraw(). (File: %s, Line: %s)\r\n", SOURCE, 384);
        SetLog(0, 0);
    }
}

// FUNCTION: SPEL 0x00449480
float CSparkParticle::GetGravity()
{
    return m_gravity;
}
