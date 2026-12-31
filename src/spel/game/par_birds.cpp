// The birds that fly up in front of a car. Original file: RED\Game\prog\Par_Birds.cpp. Only the
// function at 0x00442850 names it; for the others the file is likely.
// CBirdEmitter and CreateBirdSystem are names from messages of the original, the other names are ours.
#include "../dxdraw/initlib.h"
#include "../engine/animsys.h"
#include "../engine/d3dev.h"
#include "../engine/mesh_list.h"
#include "../engine/timing.h"
#include "par_main.h"
#include "par_trash.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\Par_Birds.cpp"

void SetLog(int target, int enabled); // 0x00491450

// VTABLE: SPEL 0x004e06c8
class CBird : public CParticle
{
public:
    CBird(float lifeTime, float mass, Vector3* speed, Vector3* position);

    bool Move(float time, float ground);
    bool Update(float time, float ground);
    void Draw();
    virtual void DoDraw();

    float m_frameTime;
    int m_isBackwards;
};

// Packed, as its base class is.
#pragma pack(push, 1)
// VTABLE: SPEL 0x004e06c0
class CBirdEmitter : public CEmitter
{
public:
    CBirdEmitter(int count, D3DMATRIX matrix, Vector3 velocity, Vector3* direction);

    virtual bool DoUpdate(float time, float ground);
    void Draw(D3DMATRIX matrix);
    virtual void DoDraw(D3DMATRIX matrix);

    CBird* m_particles;
};
#pragma pack(pop)

// The velocity and the angle are those of the car. The longer a frame takes, the fewer birds.
// FUNCTION: SPEL 0x004423f0
CEmitter* CreateBirdSystem(D3DMATRIX matrix, Vector3 velocity, Vector3 angle)
{
    Vector3 speed;
    speed.x = (float)(GetCosine(angle.y) * velocity.x - GetSine(angle.y) * velocity.z);
    speed.y = 5.0f;
    speed.z = (float)(GetCosine(angle.y) * velocity.z + GetSine(angle.y) * velocity.x);
    speed.x *= 11.0f;
    speed.z *= 11.0f;
    Vector3 direction;
    direction.x = speed.x;
    direction.y = speed.y;
    direction.z = speed.z;
    NormalizeVector(&direction);
    return new CBirdEmitter((int)(35.0f - g_timing.GetUnk0x0c() * (1.0f / 0.00325f)), matrix, speed, &direction);
}

// FUNCTION: SPEL 0x00442520
CBirdEmitter::CBirdEmitter(int count, D3DMATRIX matrix, Vector3 velocity, Vector3* direction)
    : CEmitter(matrix, velocity, direction)
{
    Vector3 position;
    Vector3 speed;
    m_radius = 20.0f;
    position.x = GetRandom(-m_radius, m_radius);
    float height = matrix._42 + 0.12f;
    position.y = height;
    position.z = GetRandom(-m_radius, m_radius);
    speed.x = position.x * 4.0f;
    speed.y = GetRandom(20.0f, 30.0f);
    speed.z = position.z * 4.0f;
    CBird* first = new CBird(GetRandom(4.0f, 8.0f), 1.0f, &speed, &position);
    m_particles = first;
    for (int i = 1; i < count; i++)
    {
        position.x = GetRandom(-m_radius, m_radius);
        position.y = height;
        position.z = GetRandom(-m_radius, m_radius);
        speed.x = position.x * 4.0f;
        speed.y = GetRandom(20.0f, 30.0f);
        speed.z = position.z * 4.0f;
        first->Add(new CBird(GetRandom(4.0f, 8.0f), 1.0f, &speed, &position));
    }
}

// FUNCTION: SPEL 0x00442790
bool CBirdEmitter::DoUpdate(float time, float ground)
{
    m_age += time;
    if (m_particles == 0)
        return false;
    m_matrix(3, 0) += m_speed.x * time;
    m_matrix(3, 1) += m_speed.y * time;
    m_matrix(3, 2) += m_speed.z * time;
    CBird* particle = m_particles;
    while (particle)
    {
        if (!particle->Update(time, m_matrix._42))
        {
            CBird* dead = particle;
            particle = (CBird*)particle->GetNext();
            m_particles = (CBird*)dead->Remove();
        }
        else
            particle = (CBird*)particle->GetNext();
    }
    return true;
}

// FUNCTION: SPEL 0x00442830
void CBirdEmitter::Draw(D3DMATRIX matrix)
{
    DoDraw(matrix);
}

// FUNCTION: SPEL 0x00442850
void CBirdEmitter::DoDraw(D3DMATRIX matrix)
{
    try
    {
        CBird* particle = m_particles;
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
            g_d3dDevice.SetWorld(world);
            particle->Draw();
            particle = (CBird*)particle->GetNext();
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
        Log("GD EXCEPTION: Unknown exception in CBirdEmitter->Draw(). (File: %s, Line: %s)\r\n", SOURCE, 189);
        SetLog(0, 0);
    }
}

// FUNCTION: SPEL 0x004429b0
CBird::CBird(float lifeTime, float mass, Vector3* speed, Vector3* position)
    : CParticle(lifeTime, mass, speed, position)
{
    m_meshList = g_animSystem.Find("par_Bird");
    m_frame = (int)GetRandom(0.0f, (float)g_meshLists[m_meshList].m_count);
    m_frameTime = GetRandom(0.0f, 0.1f);
    m_isBackwards = (int)GetRandom(0.0f, 1.0f);
}

// Goes through the meshes of the animation, forwards and backwards.
// FUNCTION: SPEL 0x00442a70
bool CBird::Move(float time, float ground)
{
    if (m_frameTime > 0.025f)
    {
        if (m_isBackwards)
        {
            if (m_frame > 0)
                m_frame--;
            else
            {
                m_frame++;
                m_isBackwards = 0;
            }
        }
        else
        {
            if (m_frame < g_meshLists[m_meshList].m_count - 1)
                m_frame++;
            else
            {
                m_frame--;
                m_isBackwards = 1;
            }
        }
        m_frameTime = 0.0f;
    }
    m_frameTime += time;
    m_age += time;
    if (m_age > m_lifeTime)
        return false;
    m_position.x += time * m_speed.x;
    m_position.y += time * m_speed.y;
    m_position.z += time * m_speed.z;
    return true;
}

// FUNCTION: SPEL 0x00442b30
bool CBird::Update(float time, float ground)
{
    return Move(time, ground);
}

// FUNCTION: SPEL 0x00442b50
void CBird::Draw()
{
    DoDraw();
}

// FUNCTION: SPEL 0x00442b60
void CBird::DoDraw()
{
    DrawMesh(g_meshItems[g_meshLists[m_meshList].m_items[m_frame]].m_mesh,
             g_meshItems[g_meshLists[m_meshList].m_items[m_frame]].m_texture);
}
