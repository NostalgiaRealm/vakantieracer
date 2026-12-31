// Help for the particle systems, and the trash that flies up. Original file:
// RED\Game\prog\Par_Trash.cpp. Only the function at 0x0044a0c0 names it.
// The first functions lie between par_spark.cpp and this one, so the file is a guess for them.
// CTrashEmitter and CreateTrashSystem are names from messages of the original, the other names are
// ours.
#include <math.h>
#include <stdlib.h>

#include "../dxdraw/initlib.h"
#include "../engine/animsys.h"
#include "../engine/d3dev.h"
#include "../engine/mesh_list.h"
#include "../engine/timing.h"
#include "par_main.h"
#include "par_trash.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\Par_Trash.cpp"

void SetLog(int target, int enabled); // 0x00491450

// VTABLE: SPEL 0x004e079c
class CTrash : public CParticle
{
public:
    CTrash(float lifeTime, float mass, Vector3* speed, Vector3* position);

    bool Move(float time, float ground);
    bool Update(float time, float ground);
    void Draw();
    virtual void DoDraw();
};

// Packed, as its base class is.
#pragma pack(push, 1)
// VTABLE: SPEL 0x004e0794
class CTrashEmitter : public CEmitter
{
public:
    CTrashEmitter(int count, D3DMATRIX matrix, Vector3 velocity, Vector3* direction);

    bool Update(float time, float ground);
    virtual bool DoUpdate(float time, float ground);
    void Draw(D3DMATRIX matrix);
    virtual void DoDraw(D3DMATRIX matrix);

    CTrash* m_particles;
};
#pragma pack(pop)

// FUNCTION: SPEL 0x004494c0
float GetRandom(float low, float high)
{
    float part = rand() * (1.0f / RAND_MAX);
    return part * (high - low) + low;
}

// FUNCTION: SPEL 0x004494f0
bool CanAddEmitter(CEmitter* emitters)
{
    int count = 0;
    while (emitters)
    {
        count++;
        emitters = emitters->GetNext();
    }
    return count < 100;
}

// FUNCTION: SPEL 0x00449520
float GetLength(Vector3* vector)
{
    return Magnitude(*vector);
}

// FUNCTION: SPEL 0x00449550
void NormalizeVector(Vector3* vector)
{
    float length = GetLength(vector);
    if (length == 0.0f)
        length = 1.0f;
    vector->x /= length;
    vector->y /= length;
    vector->z /= length;
}

// FUNCTION: SPEL 0x00449590
void CopyVector(Vector3* source, Vector3* destination)
{
    destination->x = source->x;
    destination->y = source->y;
    destination->z = source->z;
}

// FUNCTION: SPEL 0x004495b0
void SetIdentity(D3DMATRIX* matrix)
{
    matrix->_12 = matrix->_13 = matrix->_14 = matrix->_21 = matrix->_23 = matrix->_24 = 0.0f;
    matrix->_31 = matrix->_32 = matrix->_34 = matrix->_41 = matrix->_42 = matrix->_43 = 0.0f;
    matrix->_11 = matrix->_22 = matrix->_33 = matrix->_44 = 1.0f;
}

// The last column does not count: it is taken as 0, 0, 0, 1.
// FUNCTION: SPEL 0x004495f0
void MultiplyMatrix(D3DMATRIX* result, D3DMATRIX* first, D3DMATRIX* second)
{
    float* to = (float*)result;
    float* a = (float*)first;
    float* b = (float*)second;
    to[0] = a[0] * b[0] + a[4] * b[1] + a[8] * b[2];
    to[1] = a[1] * b[0] + a[5] * b[1] + a[9] * b[2];
    to[2] = a[2] * b[0] + a[6] * b[1] + a[10] * b[2];
    to[3] = 0.0f;
    to[4] = a[0] * b[4] + a[4] * b[5] + a[8] * b[6];
    to[5] = a[1] * b[4] + a[5] * b[5] + a[9] * b[6];
    to[6] = a[2] * b[4] + a[6] * b[5] + a[10] * b[6];
    to[7] = 0.0f;
    to[8] = a[0] * b[8] + a[4] * b[9] + a[8] * b[10];
    to[9] = a[1] * b[8] + a[5] * b[9] + a[9] * b[10];
    to[10] = a[2] * b[8] + a[6] * b[9] + a[10] * b[10];
    to[11] = 0.0f;
    to[12] = a[0] * b[12] + a[4] * b[13] + a[8] * b[14] + a[12];
    to[13] = a[1] * b[12] + a[5] * b[13] + a[9] * b[14] + a[13];
    to[14] = a[2] * b[12] + a[6] * b[13] + a[10] * b[14] + a[14];
    to[15] = 1.0f;
}

// FUNCTION: SPEL 0x00449750
void SetRotationX(D3DMATRIX* matrix, float angle)
{
    SetIdentity(matrix);
    float cosine = (float)cos(angle);
    matrix->_22 = cosine;
    float sine = (float)sin(angle);
    matrix->_23 = sine;
    matrix->_32 = -sine;
    matrix->_33 = cosine;
}

// FUNCTION: SPEL 0x00449780
void SetRotationY(D3DMATRIX* matrix, float angle)
{
    SetIdentity(matrix);
    float cosine = (float)cos(angle);
    matrix->_11 = cosine;
    float sine = (float)sin(angle);
    matrix->_13 = -sine;
    matrix->_31 = sine;
    matrix->_33 = cosine;
}

// FUNCTION: SPEL 0x004497b0
void SetRotationZ(D3DMATRIX* matrix, float angle)
{
    SetIdentity(matrix);
    float cosine = (float)cos(angle);
    matrix->_11 = cosine;
    float sine = (float)sin(angle);
    matrix->_12 = sine;
    matrix->_21 = -sine;
    matrix->_22 = cosine;
}

// A turn around any axis. Nothing calls it.
// FUNCTION: SPEL 0x004497e0
void SetRotation(D3DMATRIX* matrix, Vector3* direction, float angle)
{
    float cosine = (float)cos(angle);
    float sine = (float)sin(angle);
    Vector3 axis = *direction / Magnitude(*direction);
    matrix->_11 = (axis.x * axis.x) * (1.0f - cosine) + cosine;
    matrix->_12 = (axis.x * axis.y) * (1.0f - cosine) - axis.z * sine;
    matrix->_13 = (axis.x * axis.z) * (1.0f - cosine) + axis.y * sine;
    matrix->_21 = (axis.y * axis.x) * (1.0f - cosine) + axis.z * sine;
    matrix->_22 = (axis.y * axis.y) * (1.0f - cosine) + cosine;
    matrix->_23 = (axis.y * axis.z) * (1.0f - cosine) - axis.x * sine;
    matrix->_31 = (axis.z * axis.x) * (1.0f - cosine) - axis.y * sine;
    matrix->_32 = (axis.z * axis.y) * (1.0f - cosine) + axis.x * sine;
    matrix->_33 = (axis.z * axis.z) * (1.0f - cosine) + cosine;
    matrix->_14 = matrix->_24 = matrix->_34 = 0.0f;
    matrix->_41 = matrix->_42 = matrix->_43 = 0.0f;
    matrix->_44 = 1.0f;
}

// The matrix with a turn around the three axes before it.
// FUNCTION: SPEL 0x00449910
D3DMATRIX GetRotatedMatrix(D3DMATRIX matrix, Vector3* rotation)
{
    D3DMATRIX old = matrix;
    D3DMATRIX all;
    SetIdentity(&all);
    if (rotation->x == 0.0f && rotation->y == 0.0f && rotation->z == 0.0f)
        return old;
    D3DMATRIX turn;
    SetRotationX(&turn, rotation->x);
    D3DMATRIX part;
    MultiplyMatrix(&part, &all, &turn);
    SetRotationY(&turn, rotation->y);
    MultiplyMatrix(&all, &part, &turn);
    SetRotationZ(&turn, rotation->z);
    MultiplyMatrix(&part, &all, &turn);
    MultiplyMatrix(&all, &old, &part);
    return all;
}

// Meant to do the same, but MultiplyMatrix gets one matrix as source and as result here, and reads values
// that it has already replaced. Nothing calls it.
// FUNCTION: SPEL 0x00449a50
D3DMATRIX TurnMatrix(D3DMATRIX matrix, Vector3* rotation)
{
    D3DMATRIX result = matrix;
    D3DMATRIX all;
    SetIdentity(&all);
    if (rotation->x != 0.0f || rotation->y != 0.0f || rotation->z != 0.0f)
    {
        D3DMATRIX turn;
        SetRotationX(&turn, rotation->x);
        MultiplyMatrix(&all, &all, &turn);
        SetRotationY(&turn, rotation->y);
        MultiplyMatrix(&all, &all, &turn);
        SetRotationZ(&turn, rotation->z);
        MultiplyMatrix(&all, &all, &turn);
        MultiplyMatrix(&result, &result, &all);
    }
    return result;
}

// The brackets around the casts are needed for the match.
// FUNCTION: SPEL 0x00449b60
CEmitter* CreateTrashSystem(D3DMATRIX matrix, Vector3 velocity, Vector3 angle)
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
    int count = (int)(35.0f - g_timing.GetUnk0x0c() * (1.0f / 0.00325f));
    return new CTrashEmitter(count, matrix, speed, &direction);
}

// FUNCTION: SPEL 0x00449ce0
CTrashEmitter::CTrashEmitter(int count, D3DMATRIX matrix, Vector3 velocity, Vector3* direction)
    : CEmitter(matrix, velocity, direction)
{
    int list = g_animSystem.Find("par_trash");
    int frames = g_meshLists[list].m_count;
    Vector3 position;
    Vector3 speed;
    position.x = GetRandom(-m_radius, m_radius);
    float height = matrix._42 + 0.12f;
    position.y = height;
    position.z = GetRandom(-m_radius, m_radius);
    speed.x = position.x * 2.0f;
    speed.y = GetRandom(70.0f, 100.0f);
    speed.z = position.z * 2.0f;
    CTrash* first = new CTrash(GetRandom(4.0f, 8.0f), 1.0f, &speed, &position);
    m_particles = first;
    first->SetFrame((int)GetRandom(0.0f, (float)frames));
    first->SetMeshList(list);
    for (int i = 1; i < count; i++)
    {
        position.x = GetRandom(-m_radius, m_radius);
        position.y = height;
        position.z = GetRandom(-m_radius, m_radius);
        speed.x = position.x * 2.0f;
        speed.y = GetRandom(70.0f, 100.0f);
        speed.z = position.z * 2.0f;
        CTrash* particle = new CTrash(GetRandom(4.0f, 8.0f), 1.0f, &speed, &position);
        first->Add(particle);
        particle->SetFrame((int)GetRandom(0.0f, (float)frames));
        particle->SetMeshList(list);
    }
}

// FUNCTION: SPEL 0x00449fa0
bool CTrashEmitter::Update(float time, float ground)
{
    return DoUpdate(time, ground);
}

// FUNCTION: SPEL 0x00449fc0
bool CTrashEmitter::DoUpdate(float time, float ground)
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
    CTrash* particle = m_particles;
    while (particle)
    {
        if (!particle->Update(time, ground))
        {
            CTrash* dead = particle;
            particle = (CTrash*)particle->GetNext();
            m_particles = (CTrash*)dead->Remove();
        }
        else
            particle = (CTrash*)particle->GetNext();
    }
    return true;
}

// FUNCTION: SPEL 0x0044a0a0
void CTrashEmitter::Draw(D3DMATRIX matrix)
{
    DoDraw(matrix);
}

// FUNCTION: SPEL 0x0044a0c0
void CTrashEmitter::DoDraw(D3DMATRIX matrix)
{
    try
    {
        CTrash* particle = m_particles;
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
            particle = (CTrash*)particle->GetNext();
        }
    }
    catch (const char* message)
    {
        SetLog(0, 1);
        Log("GD EXCEPTION: %s (File: %s, Line: %s)\r\n", message, SOURCE, 196);
        SetLog(0, 0);
    }
    catch (...)
    {
        SetLog(0, 1);
        Log("GD EXCEPTION: Unknown exception in CTrashEmitter->Draw(). (File: %s, Line: %s)\r\n", SOURCE, 204);
        SetLog(0, 0);
    }
}

// FUNCTION: SPEL 0x0044a250
CTrash::CTrash(float lifeTime, float mass, Vector3* speed, Vector3* position)
    : CParticle(lifeTime, mass, speed, position)
{
}

// FUNCTION: SPEL 0x0044a280
bool CTrash::Move(float time, float ground)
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

// FUNCTION: SPEL 0x0044a3f0
bool CTrash::Update(float time, float ground)
{
    return Move(time, ground);
}

// FUNCTION: SPEL 0x0044a410
void CTrash::Draw()
{
    DoDraw();
}

// FUNCTION: SPEL 0x0044a420
void CTrash::DoDraw()
{
    DrawMesh(g_meshItems[g_meshLists[m_meshList].m_items[m_frame]].m_mesh,
             g_meshItems[g_meshLists[m_meshList].m_items[m_frame]].m_texture);
}
