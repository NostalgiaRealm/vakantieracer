// The pieces of dirt that fly up. Original file: RED\Game\prog\Par_Dirtpieces.cpp. Only the
// function at 0x004441a0 names it; for the others the file is likely.
// CDirtpieceEmitter and CreateDirtpieceSystem are names from messages of the original, the other names
// are ours.
#include <math.h>

#include "../dxdraw/initlib.h"
#include "../engine/animsys.h"
#include "../engine/d3dev.h"
#include "../engine/d3dutils.h"
#include "../engine/mesh_list.h"
#include "../engine/object.h"
#include "../engine/timing.h"
#include "par_main.h"
#include "par_trash.h"
#include "plr_car.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\Par_Dirtpieces.cpp"

void SetLog(int target, int enabled); // 0x00491450

// VTABLE: SPEL 0x004e0728
class CDirtpiece : public CParticle
{
public:
    CDirtpiece(float lifeTime, float mass, Vector3* speed, Vector3* position);

    bool Move(float time, float ground);
    bool Update(float time, float ground);
    void Draw();
    virtual void DoDraw();

    Vector3 m_scale;
    Vector3 m_carVelocity; // of the player when it was made
};

// Packed, as its base class is.
#pragma pack(push, 1)
// VTABLE: SPEL 0x004e071c
class CDirtpieceEmitter : public CEmitter
{
public:
    CDirtpieceEmitter(int count, D3DMATRIX matrix, Vector3 velocity, Vector3* direction);

    bool Update(float time, float ground);
    virtual bool DoUpdate(float time, float ground);
    void Draw(D3DMATRIX matrix);
    virtual void DoDraw(D3DMATRIX matrix);

    CDirtpiece* m_particles;
};
#pragma pack(pop)

// The order of the code only matches with the brackets around the casts.
// FUNCTION: SPEL 0x00443ca0
CEmitter* CreateDirtpieceSystem(D3DMATRIX matrix, Vector3 velocity, Vector3 angle)
{
    Vector3 speed;
    speed.x = ((float)(GetCosine(angle.y) * velocity.x - GetSine(angle.y) * velocity.z));
    speed.y = 0.0f;
    speed.z = ((float)(GetCosine(angle.y) * velocity.z + GetSine(angle.y) * velocity.x));
    velocity = speed;
    speed.x += velocity.x * 10.0f;
    speed.z += velocity.z * 10.0f;
    Vector3 direction;
    direction.x = velocity.x;
    direction.y = velocity.y;
    direction.z = velocity.z;
    int count = (int)(15.0f - g_timing.GetUnk0x0c() * (1.0f / 0.00325f));
    if (count < 1)
        count = 1;
    return new CDirtpieceEmitter(count, matrix, speed, &direction);
}

// FUNCTION: SPEL 0x00443e00
CDirtpieceEmitter::CDirtpieceEmitter(int count, D3DMATRIX matrix, Vector3 velocity, Vector3* direction)
    : CEmitter(matrix, velocity, direction)
{
    int list = g_animSystem.Find("par_dirtpieces");
    int frames = g_meshLists[list].m_count;
    m_radius = 2.7f;
    Vector3 carVelocity = g_objects[g_playerObject].GetVelocity();
    CDirtpiece* first;
    for (int i = 0; i < count; i++)
    {
        Vector3 position;
        position.x = GetRandom(-m_radius, m_radius);
        position.y = matrix._42;
        position.z = GetRandom(-m_radius, m_radius);
        Vector3 speed;
        speed.x = position.x * 4.0f;
        speed.y = GetRandom((float)fabs(carVelocity.z * 0.4f), (float)fabs(carVelocity.z));
        speed.z = position.z * 4.0f;
        CDirtpiece* particle = new CDirtpiece(GetRandom(2.0f, 8.0f), 1.0f, &speed, &position);
        particle->m_scale = Vector3(1.0f, 1.0f, 1.0f);
        particle->m_carVelocity = carVelocity;
        if (i == 0)
        {
            m_particles = particle;
            first = particle;
        }
        else
            first->Add(particle);
        particle->SetFrame((int)GetRandom(0.0f, (float)frames));
        particle->SetMeshList(list);
    }
}

// FUNCTION: SPEL 0x00444080
bool CDirtpieceEmitter::Update(float time, float ground)
{
    return DoUpdate(time, ground);
}

// FUNCTION: SPEL 0x004440a0
bool CDirtpieceEmitter::DoUpdate(float time, float ground)
{
    m_age += time;
    if (m_particles == 0)
        return false;
    m_matrix(3, 0) += m_speed.x * time;
    m_matrix(3, 1) += m_speed.y * time;
    m_matrix(3, 2) += m_speed.z * time;
    Vector3 direction;
    CopyVector(&m_speed, &direction);
    NormalizeVector(&direction);
    float length = GetLength(&m_speed);
    m_speed.x = direction.x * (length - time * 150.0f);
    m_speed.z = direction.z * (length - time * 150.0f);
    CDirtpiece* particle = m_particles;
    while (particle)
    {
        if (!particle->Update(time, m_matrix._42))
        {
            CDirtpiece* dead = particle;
            particle = (CDirtpiece*)particle->GetNext();
            m_particles = (CDirtpiece*)dead->Remove();
        }
        else
            particle = (CDirtpiece*)particle->GetNext();
    }
    return true;
}

// FUNCTION: SPEL 0x00444180
void CDirtpieceEmitter::Draw(D3DMATRIX matrix)
{
    DoDraw(matrix);
}

// FUNCTION: SPEL 0x004441a0
void CDirtpieceEmitter::DoDraw(D3DMATRIX matrix)
{
    try
    {
        CDirtpiece* particle = m_particles;
        while (particle)
        {
            Vector3 position;
            position.x = particle->GetPosition()->x;
            position.y = particle->GetPosition()->y;
            position.z = particle->GetPosition()->z;
            D3DMATRIX world = m_matrix;
            world._41 += position.x;
            world._42 = position.y;
            world._43 += position.z;
            ScaleMatrix(world, particle->m_scale);
            D3DMATRIX rotated = GetRotatedMatrix(world, particle->GetRotation());
            g_d3dDevice.SetWorld(rotated);
            particle->Draw();
            particle = (CDirtpiece*)particle->GetNext();
        }
    }
    catch (const char* message)
    {
        SetLog(0, 1);
        Log("GD EXCEPTION: %s (File: %s, Line: %s)\r\n", message, SOURCE, 241);
        SetLog(0, 0);
    }
    catch (...)
    {
        SetLog(0, 1);
        Log("GD EXCEPTION: Unknown exception in CDirtpieceEmitter->Draw(). (File: %s, Line: %s)\r\n", SOURCE, 249);
        SetLog(0, 0);
    }
}

// FUNCTION: SPEL 0x00444360
CDirtpiece::CDirtpiece(float lifeTime, float mass, Vector3* speed, Vector3* position)
    : CParticle(lifeTime, mass, speed, position)
{
}

// FUNCTION: SPEL 0x00444390
bool CDirtpiece::Move(float time, float ground)
{
    m_age += time;
    if (m_age > m_lifeTime)
        return false;
    if (ground + 0.11f >= m_position.y)
    {
        if (fabs(m_speed.y) < 3.0)
        {
            m_rotation.x = 0.0f;
            m_rotation.z = 0.0f;
            m_position.y = ground + 0.1f;
            m_speed.x = 0.0f;
            m_speed.y = 0.0f;
            m_speed.z = 0.0f;
            return true;
        }
        m_position.y = ground + 0.12f;
        m_speed.y = -(GetRandom(0.5f, 0.9f) * m_speed.y);
        return true;
    }
    Vector3 force;
    force.x = m_force.x;
    force.y = m_force.y - m_mass * 150.0f;
    force.z = m_force.z;
    m_speed.x += force.x / m_mass * time;
    m_speed.y += force.y / m_mass * time;
    m_speed.z += force.z / m_mass * time;
    m_position.x += m_speed.x * time;
    m_position.y += m_speed.y * time;
    m_position.z += m_speed.z * time;
    m_rotation.x += GetRandom(-0.05f, 0.25f);
    m_rotation.y += GetRandom(-0.05f, 0.25f);
    m_rotation.z += GetRandom(-0.05f, 0.25f);
    return true;
}

// FUNCTION: SPEL 0x00444500
bool CDirtpiece::Update(float time, float ground)
{
    return Move(time, ground);
}

// FUNCTION: SPEL 0x00444520
void CDirtpiece::Draw()
{
    DoDraw();
}

// FUNCTION: SPEL 0x00444530
void CDirtpiece::DoDraw()
{
    DrawMesh(g_meshItems[g_meshLists[m_meshList].m_items[m_frame]].m_mesh,
             g_meshItems[g_meshLists[m_meshList].m_items[m_frame]].m_texture);
}
