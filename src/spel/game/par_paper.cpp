// The paper that flies up. Original file: RED\Game\prog\Par_Paper.cpp. Only the function at
// 0x004483e0 names it; for the others the file is likely. CPaperEmitter
// and CreatePaperSystem are names from messages of the original, the other names are ours.
#include "../dxdraw/initlib.h"
#include "../engine/animsys.h"
#include "../engine/d3dev.h"
#include "../engine/mesh_list.h"
#include "../engine/timing.h"
#include "par_main.h"
#include "par_trash.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\Par_Paper.cpp"

void SetLog(int target, int enabled); // 0x00491450

// VTABLE: SPEL 0x004e0778
class CPaper : public CParticle
{
public:
    CPaper(float lifeTime, float mass, Vector3* speed, Vector3* position);

    bool Move(float time, float ground);
    bool Update(float time, float ground);
    void Draw();
    virtual void DoDraw();
};

// Packed, as its base class is.
#pragma pack(push, 1)
// VTABLE: SPEL 0x004e0770
class CPaperEmitter : public CEmitter
{
public:
    CPaperEmitter(int count, D3DMATRIX matrix, Vector3 velocity, Vector3* direction);

    bool Update(float time, float ground);
    virtual bool DoUpdate(float time, float ground);
    void Draw(D3DMATRIX matrix);
    virtual void DoDraw(D3DMATRIX matrix);

    CPaper* m_particles;
};
#pragma pack(pop)

// The order of the code only matches with the brackets around the casts.
// FUNCTION: SPEL 0x00447eb0
CEmitter* CreatePaperSystem(D3DMATRIX matrix, Vector3 velocity, Vector3 angle)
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
    return new CPaperEmitter((int)(35.0f - g_timing.GetUnk0x0c() * (1.0f / 0.00325f)), matrix, speed, &direction);
}

// FUNCTION: SPEL 0x00447ff0
CPaperEmitter::CPaperEmitter(int count, D3DMATRIX matrix, Vector3 velocity, Vector3* direction)
    : CEmitter(matrix, velocity, direction)
{
    int list = g_animSystem.Find("par_paper");
    int frames = g_meshLists[list].m_count;
    Vector3 position;
    Vector3 speed;
    position.x = GetRandom(-m_radius, m_radius);
    float height = matrix._42 + 0.12f;
    position.y = height;
    position.z = GetRandom(-m_radius, m_radius);
    speed.x = position.x * 4.0f;
    speed.y = GetRandom(20.0f, 30.0f);
    speed.z = position.z * 4.0f;
    CPaper* first = new CPaper(GetRandom(4.0f, 8.0f), 1.0f, &speed, &position);
    m_particles = first;
    first->SetFrame((int)GetRandom(0.0f, (float)frames));
    first->SetMeshList(list);
    for (int i = 1; i < count; i++)
    {
        position.x = GetRandom(-m_radius, m_radius);
        position.y = height;
        position.z = GetRandom(-m_radius, m_radius);
        speed.x = position.x * 4.0f;
        speed.y = GetRandom(20.0f, 30.0f);
        speed.z = position.z * 4.0f;
        CPaper* particle = new CPaper(GetRandom(4.0f, 8.0f), 1.0f, &speed, &position);
        first->Add(particle);
        particle->SetFrame((int)GetRandom(0.0f, (float)frames));
        particle->SetMeshList(list);
    }
}

// FUNCTION: SPEL 0x004482c0
bool CPaperEmitter::Update(float time, float ground)
{
    return DoUpdate(time, ground);
}

// FUNCTION: SPEL 0x004482e0
bool CPaperEmitter::DoUpdate(float time, float ground)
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
    CPaper* particle = m_particles;
    while (particle)
    {
        if (!particle->Update(time, m_matrix._42))
        {
            CPaper* dead = particle;
            particle = (CPaper*)particle->GetNext();
            m_particles = (CPaper*)dead->Remove();
        }
        else
            particle = (CPaper*)particle->GetNext();
    }
    return true;
}

// FUNCTION: SPEL 0x004483c0
void CPaperEmitter::Draw(D3DMATRIX matrix)
{
    DoDraw(matrix);
}

// FUNCTION: SPEL 0x004483e0
void CPaperEmitter::DoDraw(D3DMATRIX matrix)
{
    try
    {
        CPaper* particle = m_particles;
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
            D3DMATRIX rotated = GetRotatedMatrix(world, particle->GetRotation());
            g_d3dDevice.SetWorld(rotated);
            particle->Draw();
            particle = (CPaper*)particle->GetNext();
        }
    }
    catch (const char* message)
    {
        SetLog(0, 1);
        Log("GD EXCEPTION: %s (File: %s, Line: %s)\r\n", message, SOURCE, 189);
        SetLog(0, 0);
    }
    catch (...)
    {
        SetLog(0, 1);
        Log("GD EXCEPTION: Unknown exception in CPaperEmitter->Draw(). (File: %s, Line: %s)\r\n", SOURCE, 197);
        SetLog(0, 0);
    }
}

// FUNCTION: SPEL 0x00448570
CPaper::CPaper(float lifeTime, float mass, Vector3* speed, Vector3* position)
    : CParticle(lifeTime, mass, speed, position)
{
}

// FUNCTION: SPEL 0x004485a0
bool CPaper::Move(float time, float ground)
{
    m_age += time;
    if (m_age > m_lifeTime)
        return false;
    if (ground + 0.11f >= m_position.y)
    {
        m_position.y = ground + 0.1f;
        m_rotation.x = 0.0f;
        m_rotation.z = 0.0f;
        return true;
    }
    Vector3 force;
    force.x = m_force.x;
    force.y = m_force.y - m_mass * 9.81f;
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

// FUNCTION: SPEL 0x004486c0
bool CPaper::Update(float time, float ground)
{
    return Move(time, ground);
}

// FUNCTION: SPEL 0x004486e0
void CPaper::Draw()
{
    DoDraw();
}

// FUNCTION: SPEL 0x004486f0
void CPaper::DoDraw()
{
    DrawMesh(g_meshItems[g_meshLists[m_meshList].m_items[m_frame]].m_mesh,
             g_meshItems[g_meshLists[m_meshList].m_items[m_frame]].m_texture);
}
