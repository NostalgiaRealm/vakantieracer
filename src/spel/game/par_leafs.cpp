// The leaves that fly up. Original file: RED\Game\prog\Par_Leafs.cpp. Only the function at
// 0x00445760 names it; for the others the file is likely. CLeafEmitter
// and CreateLeafSystem are names from messages of the original, the other names are ours.
#include "../dxdraw/initlib.h"
#include "../engine/animsys.h"
#include "../engine/d3dev.h"
#include "../engine/mesh_list.h"
#include "../engine/timing.h"
#include "par_main.h"
#include "par_trash.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\Par_Leafs.cpp"

void SetLog(int target, int enabled); // 0x00491450

// VTABLE: SPEL 0x004e073c
class CLeaf : public CParticle
{
public:
    CLeaf(float lifeTime, float mass, Vector3* speed, Vector3* position);

    bool Move(float time, float ground);
    bool Update(float time, float ground);
    void Draw();
    virtual void DoDraw();
};

// Packed, as its base class is.
#pragma pack(push, 1)
// VTABLE: SPEL 0x004e0734
class CLeafEmitter : public CEmitter
{
public:
    CLeafEmitter(int count, D3DMATRIX matrix, Vector3 velocity, Vector3* direction);

    bool Update(float time, float ground);
    virtual bool DoUpdate(float time, float ground);
    void Draw(D3DMATRIX matrix);
    virtual void DoDraw(D3DMATRIX matrix);

    CLeaf* m_particles;
};
#pragma pack(pop)

// The order of the code only matches with the brackets around the casts.
// FUNCTION: SPEL 0x00445150
CEmitter* CreateLeafSystem(D3DMATRIX matrix, Vector3 velocity, Vector3 angle)
{
    Vector3 speed;
    speed.x = ((float)(GetCosine(angle.y) * velocity.x - GetSine(angle.y) * velocity.z));
    speed.y = 0.0f;
    speed.z = ((float)(GetCosine(angle.y) * velocity.z + GetSine(angle.y) * velocity.x));
    velocity = speed;
    speed.x += velocity.x * 10.0f;
    speed.z += velocity.z * 10.0f;
    Vector3 direction;
    direction.x = speed.x;
    direction.y = speed.y;
    direction.z = speed.z;
    NormalizeVector(&direction);
    return new CLeafEmitter((int)(40.0f - g_timing.GetUnk0x0c() * (1.0f / 0.00325f)), matrix, speed, &direction);
}

// The leaves go to both sides in turn.
// FUNCTION: SPEL 0x004452a0
CLeafEmitter::CLeafEmitter(int count, D3DMATRIX matrix, Vector3 velocity, Vector3* direction)
    : CEmitter(matrix, velocity, direction)
{
    int list = g_animSystem.Find("par_Leaf");
    int frames = g_meshLists[list].m_count;
    direction->z = direction->x = -direction->z;
    Vector3 position;
    Vector3 speed;
    position.x = GetRandom(-m_radius, m_radius);
    float height = matrix._42 + 0.12f;
    position.y = height;
    position.z = GetRandom(-m_radius, m_radius);
    speed.x = position.x * 2.0f;
    speed.y = GetRandom(5.0f, 10.0f);
    speed.z = position.z * 2.0f;
    CLeaf* first = new CLeaf(GetRandom(4.0f, 8.0f), 1.0f, &speed, &position);
    m_particles = first;
    first->SetFrame((int)GetRandom(0.0f, (float)frames));
    first->SetMeshList(list);
    for (int i = 1; i < count; i++)
    {
        position.x = GetRandom(-m_radius, m_radius);
        position.y = height;
        position.z = GetRandom(-m_radius, m_radius);
        if (i % 2)
        {
            speed.x = GetRandom(position.x * 20.0f, position.x * 40.0f) * direction->x;
            speed.y = GetRandom(7.5f, 10.0f);
            speed.z = GetRandom(position.z * 20.0f, position.z * 40.0f) * direction->z;
        }
        else
        {
            speed.x = -(GetRandom(position.x * 20.0f, position.x * 40.0f) * direction->x);
            speed.y = GetRandom(7.5f, 10.0f);
            speed.z = -(GetRandom(position.z * 20.0f, position.z * 40.0f) * direction->z);
        }
        CLeaf* particle = new CLeaf(GetRandom(4.0f, 8.0f), 1.0f, &speed, &position);
        first->Add(particle);
        particle->SetFrame((int)GetRandom(0.0f, (float)frames));
        particle->SetMeshList(list);
    }
}

// FUNCTION: SPEL 0x00445640
bool CLeafEmitter::Update(float time, float ground)
{
    return DoUpdate(time, ground);
}

// FUNCTION: SPEL 0x00445660
bool CLeafEmitter::DoUpdate(float time, float ground)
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
    m_speed.x = direction.x * (length - time * 100.0f);
    m_speed.z = direction.z * (length - time * 100.0f);
    CLeaf* particle = m_particles;
    while (particle)
    {
        if (!particle->Update(time, m_matrix._42))
        {
            CLeaf* dead = particle;
            particle = (CLeaf*)particle->GetNext();
            m_particles = (CLeaf*)dead->Remove();
        }
        else
            particle = (CLeaf*)particle->GetNext();
    }
    return true;
}

// FUNCTION: SPEL 0x00445740
void CLeafEmitter::Draw(D3DMATRIX matrix)
{
    DoDraw(matrix);
}

// FUNCTION: SPEL 0x00445760
void CLeafEmitter::DoDraw(D3DMATRIX matrix)
{
    try
    {
        CLeaf* particle = m_particles;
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
            particle = (CLeaf*)particle->GetNext();
        }
    }
    catch (const char* message)
    {
        SetLog(0, 1);
        Log("GD EXCEPTION: %s (File: %s, Line: %s)\r\n", message, SOURCE, 205);
        SetLog(0, 0);
    }
    catch (...)
    {
        SetLog(0, 1);
        Log("GD EXCEPTION: Unknown exception in CLeafEmitter->Draw(). (File: %s, Line: %s)\r\n", SOURCE, 213);
        SetLog(0, 0);
    }
}

// FUNCTION: SPEL 0x004458f0
CLeaf::CLeaf(float lifeTime, float mass, Vector3* speed, Vector3* position)
    : CParticle(lifeTime, mass, speed, position)
{
}

// FUNCTION: SPEL 0x00445920
bool CLeaf::Move(float time, float ground)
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
    m_rotation.x += GetRandom(-0.1f, 0.5f);
    m_rotation.y += GetRandom(-0.1f, 0.5f);
    m_rotation.z += GetRandom(-0.1f, 0.5f);
    return true;
}

// FUNCTION: SPEL 0x00445a40
bool CLeaf::Update(float time, float ground)
{
    return Move(time, ground);
}

// FUNCTION: SPEL 0x00445a60
void CLeaf::Draw()
{
    DoDraw();
}

// FUNCTION: SPEL 0x00445a70
void CLeaf::DoDraw()
{
    DrawMesh(g_meshItems[g_meshLists[m_meshList].m_items[m_frame]].m_mesh,
             g_meshItems[g_meshLists[m_meshList].m_items[m_frame]].m_texture);
}
