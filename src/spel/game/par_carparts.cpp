// The parts that fly off a car. Original file: RED\Game\prog\Par_CarParts.cpp. Only the constructor
// of the emitter names it; for the others the file is likely. CreateCarPartSystem is a name from a message,
// the other names are ours.
#include <stdlib.h>

#include "../dxdraw/initlib.h"
#include "../engine/animsys.h"
#include "../engine/collision.h"
#include "../engine/d3dev.h"
#include "../engine/mesh_list.h"
#include "../engine/timing.h"
#include "par_main.h"
#include "par_trash.h"
#include "plr_car.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\Par_CarParts.cpp"

// VTABLE: SPEL 0x004e06f8
class CCarPart : public CParticle
{
public:
    CCarPart(float lifeTime, float mass, Vector3* speed, Vector3* position);

    bool Move(float time, float ground);
    bool Update(float time, float ground);
    void Draw();
    virtual void DoDraw();
};

// Packed, as its base class is.
#pragma pack(push, 1)
// VTABLE: SPEL 0x004e06f0
class CCarPartEmitter : public CEmitter
{
public:
    CCarPartEmitter(int count, D3DMATRIX matrix, Vector3 velocity, Vector3* direction);

    Vector3 GetPartSpeed(Vector3* velocity);
    bool Update(float time, float ground);
    virtual bool DoUpdate(float time, float ground);
    void Draw(D3DMATRIX matrix);
    virtual void DoDraw(D3DMATRIX matrix);

    CCarPart* m_particles;
};
#pragma pack(pop)

// GLOBAL: SPEL 0x004e06d4
extern const float PART_MAX_LIFE = 1.0f;

// GLOBAL: SPEL 0x004e06d8
extern const float PART_MIN_LIFE = 0.5f;

// GLOBAL: SPEL 0x004e06dc
extern const float PART_MASS = 1.0f;

// GLOBAL: SPEL 0x004e06e0
extern const float PART_SPEED = 10.0f;

// GLOBAL: SPEL 0x004e06e4
extern const float PARTS_PER_FORCE = 0.0005f;

// GLOBAL: SPEL 0x004e06e8
extern const float PART_GRAVITY = 100.0f;

// GLOBAL: SPEL 0x004e06ec
extern const float PART_BOUNCE = 0.8f;

// GLOBAL: SPEL 0x005000f4
const char* g_partName = "Par_Damage";

// The velocity turned by a random angle, and up to 15 faster or slower to each side.
// FUNCTION: SPEL 0x00442ba0
Vector3 CCarPartEmitter::GetPartSpeed(Vector3* velocity)
{
    Vector3 speed;
    Vector3 normal = g_collision.m_normal;
    int spread = 100 - rand() % 200;
    speed.y = rand() % 20 + 20.0f;
    int turn = (int)normal.y;
    speed.x = (float)(Cosine(spread + turn) * velocity->x - Sine(spread + turn) * velocity->z) + 15.0f;
    speed.x -= rand() % 30;
    speed.z = (float)(Sine(spread + turn) * velocity->x + Cosine(spread + turn) * velocity->z) + 15.0f;
    speed.z -= rand() % 30;
    return speed;
}

// The result of the random number for the mesh of the later parts is not used.
// FUNCTION: SPEL 0x00442cc0
CCarPartEmitter::CCarPartEmitter(int count, D3DMATRIX matrix, Vector3 velocity, Vector3* direction)
    : CEmitter(matrix, velocity, direction)
{
    int list = g_animSystem.Find(g_partName);
    int frames = g_meshLists[list].m_count;
    Vector3 position;
    position.x = 0.0f;
    position.y = matrix._42;
    position.z = 0.0f;
    Vector3 speed;
    Vector3 random = GetPartSpeed(&velocity);
    speed.x = random.x;
    speed.y = random.y;
    speed.z = random.z;
    m_particles = new CCarPart(GetRandom(PART_MIN_LIFE, PART_MAX_LIFE), PART_MASS, &speed, &position);
    if (m_particles == 0)
        FatalError("(%s):%d Not enough memory to create initial CarPart Particle", SOURCE, 132);
    CCarPart* first = m_particles;
    int frame = (int)GetRandom(0.0f, (float)frames);
    first->SetFrame(frame);
    first->SetMeshList(list);
    for (int i = 0; i < count; i++)
    {
        random = GetPartSpeed(&velocity);
        speed.x = random.x;
        speed.y = random.y;
        speed.z = random.z;
        CCarPart* part = new CCarPart(GetRandom(PART_MIN_LIFE, PART_MAX_LIFE), PART_MASS, &speed, &position);
        if (part == 0)
            FatalError("(%s):%d Not enough memory to create CarPart Particle", SOURCE, 155);
        first->Add(part);
        GetRandom(0.0f, (float)frames);
        part->SetFrame(frame);
        part->SetMeshList(list);
    }
}

// FUNCTION: SPEL 0x00442f70
bool CCarPartEmitter::Update(float time, float ground)
{
    return DoUpdate(time, ground);
}

// FUNCTION: SPEL 0x00442f90
bool CCarPartEmitter::DoUpdate(float time, float ground)
{
    m_age += time;
    if (m_particles == 0)
        return false;
    CCarPart* particle = m_particles;
    while (particle)
    {
        if (!particle->Update(time, ground))
        {
            CCarPart* dead = particle;
            particle = (CCarPart*)particle->GetNext();
            m_particles = (CCarPart*)dead->Remove();
        }
        else
            particle = (CCarPart*)particle->GetNext();
    }
    return true;
}

// FUNCTION: SPEL 0x00443000
void CCarPartEmitter::Draw(D3DMATRIX matrix)
{
    DoDraw(matrix);
}

// FUNCTION: SPEL 0x00443020
void CCarPartEmitter::DoDraw(D3DMATRIX matrix)
{
    CCarPart* particle = m_particles;
    while (particle)
    {
        D3DMATRIX world = m_matrix;
        world._41 += particle->GetPosition()->x;
        world._42 = particle->GetPosition()->y;
        world._43 += particle->GetPosition()->z;
        D3DMATRIX rotated = GetRotatedMatrix(world, particle->GetRotation());
        g_d3dDevice.SetWorld(rotated);
        particle->Draw();
        particle = (CCarPart*)particle->GetNext();
    }
}

// FUNCTION: SPEL 0x00443120
CCarPart::CCarPart(float lifeTime, float mass, Vector3* speed, Vector3* position)
    : CParticle(lifeTime, mass, speed, position)
{
}

// FUNCTION: SPEL 0x00443150
bool CCarPart::Update(float time, float ground)
{
    return Move(time, ground);
}

// It falls, jumps up from the ground and slows down.
// FUNCTION: SPEL 0x00443170
bool CCarPart::Move(float time, float ground)
{
    m_age += time;
    if (m_age > m_lifeTime)
        return false;
    m_speed.y -= g_timing.GetUnk0x0c() * PART_GRAVITY;
    m_position.y += g_timing.GetUnk0x0c() * m_speed.y;
    if (m_position.y < ground)
    {
        m_speed.y = -(PART_BOUNCE * m_speed.y);
        m_position.y = ground;
    }
    m_speed.x -= g_timing.GetUnk0x0c() * m_speed.x;
    m_speed.z -= g_timing.GetUnk0x0c() * m_speed.z;
    m_position.x += g_timing.GetUnk0x0c() * m_speed.x;
    m_position.z += g_timing.GetUnk0x0c() * m_speed.z;
    float turn = (float)(rand() % 10);
    m_rotation.x += g_timing.GetUnk0x0c() * turn;
    turn = (float)(rand() % 10);
    m_rotation.y += g_timing.GetUnk0x0c() * turn;
    turn = (float)(rand() % 10);
    m_rotation.z += g_timing.GetUnk0x0c() * turn;
    return true;
}

// FUNCTION: SPEL 0x004432b0
void CCarPart::Draw()
{
    DoDraw();
}

// FUNCTION: SPEL 0x004432c0
void CCarPart::DoDraw()
{
    DrawMesh(g_meshItems[g_meshLists[m_meshList].m_items[m_frame]].m_mesh,
             g_meshItems[g_meshLists[m_meshList].m_items[m_frame]].m_texture);
}

// The harder the hit, the more parts. The brackets around GetSine in speed.z are needed for the match.
// FUNCTION: SPEL 0x00443300
CEmitter* CreateCarPartSystem(D3DMATRIX* matrix, Vector3* velocity, Vector3* angle)
{
    Vector3 speed;
    speed.x = (float)(GetCosine(angle->y) * velocity->x - GetSine(angle->y) * velocity->z);
    speed.y = 0.0f;
    speed.z = (float)(GetCosine(angle->y) * velocity->z + (GetSine(angle->y)) * velocity->x);
    Vector3 start = speed;
    if (speed.x == 0.0f && speed.z == 0.0f)
    {
        Vector3 none;
        none.x = none.y = none.z = 0.0f;
        start = none;
    }
    speed.x += PART_SPEED * start.x;
    speed.y = 0.0f;
    speed.z += PART_SPEED * start.z;
    Vector3 direction;
    direction.x = speed.x;
    direction.y = speed.y;
    direction.z = speed.z;
    NormalizeVector(&direction);
    int count = (int)(g_hitForce * PARTS_PER_FORCE);
    return new CCarPartEmitter(count, *matrix, speed, &direction);
}
