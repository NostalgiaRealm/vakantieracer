// The water that is thrown up. The functions lie between Par_Trash.cpp and prt_main.cpp, so the file
// is a guess. CreateWaterSystem is a name from a message of the original, the other names are ours.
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

// VTABLE: SPEL 0x004e07ac
class CWater : public CParticle
{
public:
    CWater(float lifeTime, float mass, Vector3* speed, Vector3* position);

    bool Move(float time, float ground);
    bool Update(float time, float ground);
    void Draw();
    virtual void DoDraw();

    Vector3 m_scale;
};

// Packed, as its base class is.
#pragma pack(push, 1)
// VTABLE: SPEL 0x004e07a4
class CWaterEmitter : public CEmitter
{
public:
    CWaterEmitter(int count, D3DMATRIX matrix, Vector3 velocity, Vector3* direction);

    bool Update(float time, float ground);
    virtual bool DoUpdate(float time, float ground);
    void Draw(D3DMATRIX matrix);
    virtual void DoDraw(D3DMATRIX matrix);

    CWater* m_particles;
};
#pragma pack(pop)

// The order of the code only matches with the brackets around the casts.
// FUNCTION: SPEL 0x0044a460
CEmitter* CreateWaterSystem(D3DMATRIX matrix, Vector3 velocity, Vector3 angle)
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
    int count = (int)(20.0f - g_timing.GetUnk0x0c() * (1.0f / 0.00325f));
    if (count < 1)
        count = 1;
    return new CWaterEmitter(count, matrix, speed, &direction);
}

// FUNCTION: SPEL 0x0044a5f0
CWaterEmitter::CWaterEmitter(int count, D3DMATRIX matrix, Vector3 velocity, Vector3* direction)
    : CEmitter(matrix, velocity, direction)
{
    int list = g_animSystem.Find("par_water");
    int frames = g_meshLists[list].m_count;
    m_radius = 0.7f;
    CWater* first;
    for (int i = 0; i < count; i++)
    {
        Vector3 position;
        position.x = GetRandom(-m_radius, m_radius);
        position.y = matrix._42;
        position.z = GetRandom(-m_radius, m_radius);
        Vector3 speed;
        speed.x = position.x * 2.0f;
        speed.y = GetRandom(1.0f, 2.0f);
        speed.z = position.z * 2.0f;
        CWater* particle = new CWater(GetRandom(1.0f, 2.0f), 1.0f, &speed, &position);
        particle->m_scale = Vector3(1.0f, 1.0f, GetRandom(3.0f, 4.0f));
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

// FUNCTION: SPEL 0x0044a810
bool CWaterEmitter::Update(float time, float ground)
{
    return DoUpdate(time, ground);
}

// FUNCTION: SPEL 0x0044a830
bool CWaterEmitter::DoUpdate(float time, float ground)
{
    m_age += time;
    if (m_particles == 0)
        return false;
    Vector3 direction;
    CopyVector(&m_speed, &direction);
    NormalizeVector(&direction);
    float length = GetLength(&m_speed);
    m_speed.x = direction.x * (length - time * 50.0f);
    m_speed.z = direction.z * (length - time * 50.0f);
    CWater* particle = m_particles;
    while (particle)
    {
        if (!particle->Update(time, ground))
        {
            CWater* dead = particle;
            particle = (CWater*)particle->GetNext();
            m_particles = (CWater*)dead->Remove();
        }
        else
            particle = (CWater*)particle->GetNext();
    }
    return true;
}

// FUNCTION: SPEL 0x0044a8f0
void CWaterEmitter::Draw(D3DMATRIX matrix)
{
    DoDraw(matrix);
}

// FUNCTION: SPEL 0x0044a910
void CWaterEmitter::DoDraw(D3DMATRIX matrix)
{
    try
    {
        CWater* particle = m_particles;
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
            particle = (CWater*)particle->GetNext();
        }
    }
    catch (const char* message)
    {
    }
    catch (...)
    {
    }
}

// FUNCTION: SPEL 0x0044aa60
CWater::CWater(float lifeTime, float mass, Vector3* speed, Vector3* position)
    : CParticle(lifeTime, mass, speed, position)
{
}

// FUNCTION: SPEL 0x0044aa90
bool CWater::Move(float time, float ground)
{
    m_age += time;
    if (m_age > m_lifeTime)
        return false;
    Vector3 velocity = g_objects[g_playerObject].GetVelocity();
    velocity.z = (float)fabs(velocity.z);
    m_scale.x = GetRandom(velocity.z * 0.03f, velocity.z * 0.05f);
    m_scale.y = 1.0f;
    m_scale.z = GetRandom(velocity.z * 0.14f, velocity.z * 0.18f);
    if (m_scale.x < 0.1f)
        m_scale.x = 0.1f;
    if (m_scale.z < 0.1f)
        m_scale.z = 0.1f;
    return true;
}

// FUNCTION: SPEL 0x0044ab80
bool CWater::Update(float time, float ground)
{
    return Move(time, ground);
}

// FUNCTION: SPEL 0x0044aba0
void CWater::Draw()
{
    DoDraw();
}

// FUNCTION: SPEL 0x0044abb0
void CWater::DoDraw()
{
    DrawMesh(g_meshItems[g_meshLists[m_meshList].m_items[m_frame]].m_mesh,
             g_meshItems[g_meshLists[m_meshList].m_items[m_frame]].m_texture);
}
