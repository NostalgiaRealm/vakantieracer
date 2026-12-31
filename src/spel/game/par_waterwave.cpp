// The drops of a wave of water. The functions lie between Par_Trash.cpp and prt_main.cpp, so the
// file is a guess. CreateWaterwaveSystem is a name from a message of the original, the other names
// are ours.
#include <math.h>

#include "../engine/animsys.h"
#include "../engine/d3dev.h"
#include "../engine/d3dutils.h"
#include "../engine/mesh_list.h"
#include "../engine/object.h"
#include "../engine/timing.h"
#include "par_main.h"
#include "par_trash.h"
#include "plr_car.h"

// VTABLE: SPEL 0x004e07cc
class CWaterdrop : public CParticle
{
public:
    CWaterdrop(float lifeTime, float mass, Vector3* speed, Vector3* position);

    bool Move(float time, float ground);
    bool Update(float time, float ground);
    void Draw();
    virtual void DoDraw();

    Vector3 m_scale;
    Vector3 m_carVelocity; // of the player when it was made
};

// Packed, as its base class is.
#pragma pack(push, 1)
// VTABLE: SPEL 0x004e07c4
class CWaterwaveEmitter : public CEmitter
{
public:
    CWaterwaveEmitter(int count, D3DMATRIX matrix, Vector3 velocity, Vector3* direction, int isLeft);

    bool Update(float time, float ground);
    virtual bool DoUpdate(float time, float ground);
    void Draw(D3DMATRIX matrix);
    virtual void DoDraw(D3DMATRIX matrix);

    CWaterdrop* m_particles;
};
#pragma pack(pop)

// Nothing reads isLeft. The order of the code only matches with the brackets around the casts.
// FUNCTION: SPEL 0x0044ac20
CEmitter* CreateWaterwaveSystem(D3DMATRIX matrix, Vector3 velocity, Vector3 angle, int isLeft)
{
    Vector3 speed;
    speed.x = ((float)(GetCosine(angle.y) * velocity.x - GetSine(angle.y) * velocity.z));
    speed.y = 0.0f;
    speed.z = ((float)(GetCosine(angle.y) * velocity.z + GetSine(angle.y) * velocity.x));
    velocity = speed;
    speed.x += velocity.x * 5.0f;
    speed.y = 0.0f;
    speed.z += velocity.z * 5.0f;
    Vector3 direction;
    direction.x = speed.x;
    direction.y = speed.y;
    direction.z = speed.z;
    NormalizeVector(&direction);
    int count = (int)(25.0f - g_timing.GetUnk0x0c() * (1.0f / 0.00325f));
    if (count < 1)
        count = 1;
    return new CWaterwaveEmitter(count, matrix, speed, &direction, isLeft);
}

// FUNCTION: SPEL 0x0044adb0
CWaterwaveEmitter::CWaterwaveEmitter(int count, D3DMATRIX matrix, Vector3 velocity, Vector3* direction, int isLeft)
    : CEmitter(matrix, velocity, direction)
{
    int list = g_animSystem.Find("par_waterdrops");
    int frames = g_meshLists[list].m_count;
    m_radius = 3.7f;
    m_count = 0.4f;
    Vector3 carVelocity = g_objects[g_playerObject].GetVelocity();
    CWaterdrop* first;
    for (int i = 0; i < count; i++)
    {
        Vector3 position;
        position.x = GetRandom(-m_radius, m_radius);
        position.y = matrix._42;
        position.z = GetRandom(-m_radius, m_radius);
        Vector3 speed;
        speed.x = position.x * 2.0f;
        speed.y = GetRandom((float)fabs(carVelocity.z * 1.8f), (float)fabs(carVelocity.z * 2.5f));
        speed.z = position.z * 2.0f;
        CWaterdrop* particle =
            new CWaterdrop(GetRandom(carVelocity.z * 0.05f, carVelocity.z * 0.06f), 1.0f, &speed, &position);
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

// FUNCTION: SPEL 0x0044b050
bool CWaterwaveEmitter::Update(float time, float ground)
{
    return DoUpdate(time, ground);
}

// FUNCTION: SPEL 0x0044b070
bool CWaterwaveEmitter::DoUpdate(float time, float ground)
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
    m_speed.x = direction.x * (length - time * 50.0f);
    m_speed.z = direction.z * (length - time * 50.0f);
    CWaterdrop* particle = m_particles;
    while (particle)
    {
        if (!particle->Update(time, ground))
        {
            CWaterdrop* dead = particle;
            particle = (CWaterdrop*)particle->GetNext();
            m_particles = (CWaterdrop*)dead->Remove();
        }
        else
            particle = (CWaterdrop*)particle->GetNext();
    }
    return true;
}

// FUNCTION: SPEL 0x0044b150
void CWaterwaveEmitter::Draw(D3DMATRIX matrix)
{
    DoDraw(matrix);
}

// FUNCTION: SPEL 0x0044b170
void CWaterwaveEmitter::DoDraw(D3DMATRIX matrix)
{
    try
    {
        CWaterdrop* particle = m_particles;
        while (particle)
        {
            D3DMATRIX world = m_matrix;
            world._41 += particle->GetPosition()->x;
            world._42 = particle->GetPosition()->y;
            world._43 += particle->GetPosition()->z;
            ScaleMatrix(world, particle->m_scale);
            D3DMATRIX rotated = GetRotatedMatrix(world, particle->GetRotation());
            g_d3dDevice.SetWorld(rotated);
            particle->Draw();
            particle = (CWaterdrop*)particle->GetNext();
        }
    }
    catch (const char* message)
    {
    }
    catch (...)
    {
    }
}

// FUNCTION: SPEL 0x0044b2c0
CWaterdrop::CWaterdrop(float lifeTime, float mass, Vector3* speed, Vector3* position)
    : CParticle(lifeTime, mass, speed, position)
{
}

// FUNCTION: SPEL 0x0044b2f0
bool CWaterdrop::Move(float time, float ground)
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
        m_speed.y = -(GetRandom(1.5f, 2.9f) * m_speed.y);
        return true;
    }
    Vector3 force;
    force.x = m_force.x;
    force.y = m_force.y - m_mass * 160.0f;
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

// FUNCTION: SPEL 0x0044b460
bool CWaterdrop::Update(float time, float ground)
{
    return Move(time, ground);
}

// FUNCTION: SPEL 0x0044b480
void CWaterdrop::Draw()
{
    DoDraw();
}

// FUNCTION: SPEL 0x0044b490
void CWaterdrop::DoDraw()
{
    DrawMesh(g_meshItems[g_meshLists[m_meshList].m_items[m_frame]].m_mesh,
             g_meshItems[g_meshLists[m_meshList].m_items[m_frame]].m_texture);
}
