// The mail that flies up. Original file: RED\Game\prog\Par_Mail.cpp. Only the function at 0x00445f80
// names it; for the others the file is likely. CMailEmitter and
// CreateMailSystem are names from messages of the original, the other names are ours.
#include "../dxdraw/initlib.h"
#include "../engine/animsys.h"
#include "../engine/d3dev.h"
#include "../engine/mesh_list.h"
#include "../engine/timing.h"
#include "par_main.h"
#include "par_trash.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\Par_Mail.cpp"

void SetLog(int target, int enabled); // 0x00491450

// VTABLE: SPEL 0x004e0754
class CLetter : public CParticle
{
public:
    CLetter(float lifeTime, float mass, Vector3* speed, Vector3* position);

    bool Move(float time, float ground);
    bool Update(float time, float ground);
    void Draw();
    virtual void DoDraw();
};

// Packed, as its base class is.
#pragma pack(push, 1)
// VTABLE: SPEL 0x004e0748
class CMailEmitter : public CEmitter
{
public:
    CMailEmitter(int count, D3DMATRIX matrix, Vector3 velocity, Vector3* direction);

    bool Update(float time, float ground);
    virtual bool DoUpdate(float time, float ground);
    void Draw(D3DMATRIX matrix);
    virtual void DoDraw(D3DMATRIX matrix);

    CLetter* m_particles;
};
#pragma pack(pop)

// FUNCTION: SPEL 0x00445ab0
CEmitter* CreateMailSystem(D3DMATRIX matrix, Vector3 velocity, Vector3 angle)
{
    Vector3 speed;
    speed.x = (float)(GetCosine(angle.y) * velocity.x - GetSine(angle.y) * velocity.z);
    speed.y = 0.0f;
    speed.z = (float)(GetCosine(angle.y) * velocity.z + GetSine(angle.y) * velocity.x);
    Vector3 direction;
    direction.x = speed.x;
    direction.y = speed.y;
    direction.z = speed.z;
    NormalizeVector(&direction);
    return new CMailEmitter((int)(40.0f - g_timing.GetUnk0x0c() * (1.0f / 0.00325f)), matrix, speed, &direction);
}

// FUNCTION: SPEL 0x00445bd0
CMailEmitter::CMailEmitter(int count, D3DMATRIX matrix, Vector3 velocity, Vector3* direction)
    : CEmitter(matrix, velocity, direction)
{
    int list = g_animSystem.Find("par_mail");
    int frames = g_meshLists[list].m_count;
    Vector3 position;
    Vector3 speed;
    position.x = GetRandom(-m_radius, m_radius);
    float height = matrix._42 + 0.12f;
    position.y = height;
    position.z = GetRandom(-m_radius, m_radius);
    speed.x = position.x * 2.0f;
    speed.y = GetRandom(20.0f, 30.0f);
    speed.z = position.z * 2.0f;
    CLetter* first = new CLetter(GetRandom(4.0f, 8.0f), 1.0f, &speed, &position);
    m_particles = first;
    first->SetFrame((int)GetRandom(0.0f, (float)frames));
    first->SetMeshList(list);
    for (int i = 1; i < count; i++)
    {
        position.x = GetRandom(-m_radius, m_radius);
        position.y = height;
        position.z = GetRandom(-m_radius, m_radius);
        speed.x = position.x * 2.0f;
        speed.y = GetRandom(20.0f, 30.0f);
        speed.z = position.z * 2.0f;
        CLetter* particle = new CLetter(GetRandom(4.0f, 8.0f), 1.0f, &speed, &position);
        first->Add(particle);
        particle->SetFrame((int)GetRandom(0.0f, (float)frames));
        particle->SetMeshList(list);
    }
}

// FUNCTION: SPEL 0x00445e90
bool CMailEmitter::Update(float time, float ground)
{
    return DoUpdate(time, ground);
}

// FUNCTION: SPEL 0x00445eb0
bool CMailEmitter::DoUpdate(float time, float ground)
{
    m_age += time;
    if (m_particles == 0)
        return false;
    m_matrix(3, 0) += m_speed.x * time;
    m_matrix(3, 1) += m_speed.y * time;
    m_matrix(3, 2) += m_speed.z * time;
    m_speed.x *= 0.99f;
    m_speed.z *= 0.99f;
    CLetter* particle = m_particles;
    while (particle)
    {
        if (!particle->Update(time, m_matrix._42))
        {
            CLetter* dead = particle;
            particle = (CLetter*)particle->GetNext();
            m_particles = (CLetter*)dead->Remove();
        }
        else
            particle = (CLetter*)particle->GetNext();
    }
    return true;
}

// FUNCTION: SPEL 0x00445f60
void CMailEmitter::Draw(D3DMATRIX matrix)
{
    DoDraw(matrix);
}

// FUNCTION: SPEL 0x00445f80
void CMailEmitter::DoDraw(D3DMATRIX matrix)
{
    try
    {
        CLetter* particle = m_particles;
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
            particle = (CLetter*)particle->GetNext();
        }
    }
    catch (const char* message)
    {
        SetLog(0, 1);
        Log("GD EXCEPTION: %s (File: %s, Line: %s)\r\n", message, SOURCE, 181);
        SetLog(0, 0);
    }
    catch (...)
    {
        SetLog(0, 1);
        Log("GD EXCEPTION: Unknown exception in CMailEmitter->Draw(). (File: %s, Line: %s)\r\n", SOURCE, 189);
        SetLog(0, 0);
    }
}

// FUNCTION: SPEL 0x00446110
CLetter::CLetter(float lifeTime, float mass, Vector3* speed, Vector3* position)
    : CParticle(lifeTime, mass, speed, position)
{
}

// FUNCTION: SPEL 0x00446140
bool CLetter::Move(float time, float ground)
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
    force.y = m_force.y - m_mass * 20.0f;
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

// FUNCTION: SPEL 0x00446260
bool CLetter::Update(float time, float ground)
{
    return Move(time, ground);
}

// FUNCTION: SPEL 0x00446280
void CLetter::Draw()
{
    DoDraw();
}

// FUNCTION: SPEL 0x00446290
void CLetter::DoDraw()
{
    DrawMesh(g_meshItems[g_meshLists[m_meshList].m_items[m_frame]].m_mesh,
             g_meshItems[g_meshLists[m_meshList].m_items[m_frame]].m_texture);
}
