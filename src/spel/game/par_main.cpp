// The particle systems. Original file: RED\Game\prog\Par_Main.cpp. See the header for the names.
#include <new>

#include "../engine/animsys.h"
#include "../engine/d3dev.h"
#include "../engine/ifc_main.h"
#include "../engine/mesh_list.h"
#include "../engine/obj_main.h"
#include "par_main.h"
#include "par_trash.h"
#include "plr_car.h"
#include "settings.h"

// What throwing a text needs.
// GLOBAL: SPEL 0x004e4de8
// _TI2PAD

#define SOURCE "D:\\Work\\RED\\Game\\prog\\Par_Main.cpp"

void SetLog(int target, int enabled); // 0x00491450
CEmitter* CreateSparkSystem(D3DMATRIX matrix, Vector3 velocity, Vector3 angle);
CEmitter* CreateLeafSystem(D3DMATRIX matrix, Vector3 velocity, Vector3 angle);
CEmitter* CreateMailSystem(D3DMATRIX matrix, Vector3 velocity, Vector3 angle);
CEmitter* CreatePaperSystem(D3DMATRIX matrix, Vector3 velocity, Vector3 angle);
CEmitter* CreateTrashSystem(D3DMATRIX matrix, Vector3 velocity, Vector3 angle);
CEmitter* CreateBirdSystem(D3DMATRIX matrix, Vector3 velocity, Vector3 angle);
CEmitter* CreateDirtSystem(D3DMATRIX matrix, Vector3 velocity, Vector3 angle);
CEmitter* CreateDirtpieceSystem(D3DMATRIX matrix, Vector3 velocity, Vector3 angle);
CEmitter* CreateWaterSystem(D3DMATRIX matrix, Vector3 velocity, Vector3 angle);
CEmitter* CreateWaterwaveSystem(D3DMATRIX matrix, Vector3 velocity, Vector3 angle, int isLeft);
CEmitter* CreateCarPartSystem(D3DMATRIX* matrix, Vector3* velocity, Vector3* angle);

// The first emitter.
// GLOBAL: SPEL 0x0055ada8
CEmitter* g_emitters = 0;

// How many systems of each kind were made. Nothing reads these.
// GLOBAL: SPEL 0x0055adac
int g_leafSystemCount = 0;

// GLOBAL: SPEL 0x0055adb0
int g_mailSystemCount = 0;

// GLOBAL: SPEL 0x0055adb4
int g_sparkSystemCount = 0;

// GLOBAL: SPEL 0x0055adb8
int g_trashSystemCount = 0;

// GLOBAL: SPEL 0x0055adbc
int g_particleSystemCount = 0;

// GLOBAL: SPEL 0x0055adc0
int g_birdSystemCount = 0;

// GLOBAL: SPEL 0x0055adc4
int g_paperSystemCount = 0;

// GLOBAL: SPEL 0x0055adc8
int g_carPartSystemCount = 0;

// GLOBAL: SPEL 0x0055adcc
int g_dirtSystemCount = 0;

// GLOBAL: SPEL 0x0055add0
int g_dirtpieceSystemCount = 0;

// GLOBAL: SPEL 0x0055add4
int g_waterSystemCount = 0;

// GLOBAL: SPEL 0x0055add8
int g_waterwaveSystemCount = 0;

// The line is a number, but the texts of all messages in the catch blocks ask for a string.
// Kind 0 is the system without a class of its own. Does not match yet, only because the original has the
// text of SOURCE more than once and our build has it once.
// FUNCTION: SPEL 0x004462d0
bool CreateParticleSystem(int kind, D3DMATRIX matrix, Vector3 velocity, Vector3 angle)
{
    bool isAdded = true;
    try
    {
        if (!g_particles)
            return false;
        if (!CanAddEmitter(g_emitters))
            return false;
        CEmitter* emitter;
        switch (kind)
        {
        case 0:
        {
            Vector3 speed;
            speed.x = (float)(GetCosine(angle.y) * velocity.x - (GetSine(angle.y)) * velocity.z);
            speed.y = 0.0f;
            speed.z = (float)((GetSine(angle.y)) * velocity.x + GetCosine(angle.y) * velocity.z);
            Vector3 direction;
            direction.x = speed.x;
            direction.y = 0.0f;
            direction.z = speed.z;
            NormalizeVector(&direction);
            if (g_emitters)
                g_emitters->Add(1, matrix, speed);
            else
            {
                g_emitters = new CEmitter(10, matrix, speed, &direction);
                ShowError(g_emitters != 0, "%s (%d) Not enough mem for new particle.", SOURCE, 90);
            }
            g_particleSystemCount++;
            break;
        }
        case PARTICLES_SPARK:
            emitter = CreateSparkSystem(matrix, velocity, angle);
            if (emitter)
            {
                if (!g_emitters)
                    g_emitters = emitter;
                else if (!g_emitters->Add(emitter))
                    isAdded = false;
                g_sparkSystemCount++;
            }
            else
            {
                isAdded = false;
                throw "CreateSparkSystem failed";
            }
            break;
        case PARTICLES_LEAF:
            emitter = CreateLeafSystem(matrix, velocity, angle);
            if (emitter)
            {
                if (!g_emitters)
                    g_emitters = emitter;
                else if (!g_emitters->Add(emitter))
                    isAdded = false;
                g_leafSystemCount++;
            }
            else
            {
                isAdded = false;
                throw "CreateLeafSystem failed";
            }
            break;
        case PARTICLES_MAIL:
            emitter = CreateMailSystem(matrix, velocity, angle);
            if (emitter)
            {
                if (!g_emitters)
                    g_emitters = emitter;
                else if (!g_emitters->Add(emitter))
                    isAdded = false;
                g_mailSystemCount++;
            }
            else
            {
                isAdded = false;
                throw "CreateMailSystem failed";
            }
            break;
        case PARTICLES_PAPER:
            emitter = CreatePaperSystem(matrix, velocity, angle);
            if (emitter)
            {
                if (!g_emitters)
                    g_emitters = emitter;
                else if (!g_emitters->Add(emitter))
                    isAdded = false;
                g_paperSystemCount++;
            }
            else
            {
                isAdded = false;
                throw "CreatePaperSystem failed";
            }
            break;
        case PARTICLES_TRASH:
            emitter = CreateTrashSystem(matrix, velocity, angle);
            if (emitter)
            {
                if (!g_emitters)
                    g_emitters = emitter;
                else if (!g_emitters->Add(emitter))
                    isAdded = false;
                g_trashSystemCount++;
            }
            else
            {
                isAdded = false;
                throw "CreateTrashSystem failed";
            }
            break;
        case PARTICLES_BIRD:
            emitter = CreateBirdSystem(matrix, velocity, angle);
            if (emitter)
            {
                if (!g_emitters)
                    g_emitters = emitter;
                else if (!g_emitters->Add(emitter))
                    isAdded = false;
                g_birdSystemCount++;
            }
            else
            {
                isAdded = false;
                throw "CreateBirdSystem failed";
            }
            break;
        case PARTICLES_DIRT:
            emitter = CreateDirtSystem(matrix, velocity, angle);
            if (emitter)
            {
                if (!g_emitters)
                    g_emitters = emitter;
                else if (!g_emitters->Add(emitter))
                    isAdded = false;
                g_dirtSystemCount++;
            }
            else
            {
                isAdded = false;
                throw "CreateDirtSystem failed";
            }
            break;
        case PARTICLES_DIRTPIECE:
            emitter = CreateDirtpieceSystem(matrix, velocity, angle);
            if (emitter)
            {
                if (!g_emitters)
                    g_emitters = emitter;
                else if (!g_emitters->Add(emitter))
                    isAdded = false;
                g_dirtpieceSystemCount++;
            }
            else
            {
                isAdded = false;
                throw "CreateDirtpieceSystem failed";
            }
            break;
        case PARTICLES_WATER:
            emitter = CreateWaterSystem(matrix, velocity, angle);
            if (emitter)
            {
                if (!g_emitters)
                    g_emitters = emitter;
                else if (!g_emitters->Add(emitter))
                    isAdded = false;
                g_waterSystemCount++;
            }
            else
            {
                isAdded = false;
                throw "CreateWaterSystem failed";
            }
            break;
        case PARTICLES_WAVE_LEFT:
            emitter = CreateWaterwaveSystem(matrix, velocity, angle, 1);
            if (emitter)
            {
                if (!g_emitters)
                    g_emitters = emitter;
                else if (!g_emitters->Add(emitter))
                    isAdded = false;
                g_waterwaveSystemCount++;
            }
            else
            {
                isAdded = false;
                throw "CreateWaterwaveSystem failed";
            }
            break;
        case PARTICLES_WAVE_RIGHT:
            emitter = CreateWaterwaveSystem(matrix, velocity, angle, 0);
            if (emitter)
            {
                if (!g_emitters)
                    g_emitters = emitter;
                else if (!g_emitters->Add(emitter))
                    isAdded = false;
                g_waterwaveSystemCount++;
            }
            else
            {
                isAdded = false;
                throw "CreateWaterwaveSystem failed";
            }
            break;
        case PARTICLES_CAR_PART:
            if (g_hitForce > 30.0f)
            {
                emitter = CreateCarPartSystem(&matrix, &velocity, &angle);
                if (emitter)
                {
                    if (!g_emitters)
                        g_emitters = emitter;
                    else if (!g_emitters->Add(emitter))
                        isAdded = false;
                    g_carPartSystemCount++;
                }
                else
                {
                    isAdded = false;
                    throw "CreateCarPartSystem failed";
                }
                break;
            }
        default:
            isAdded = false;
        }
    }
    catch (const char* message)
    {
        SetLog(0, 1);
        Log("GD EXCEPTION: %s (File: %s, Line: %s)\r\n", message, SOURCE, 477);
        SetLog(0, 0);
    }
    catch (...)
    {
        SetLog(0, 1);
        Log("GD EXCEPTION: Unknown exception in CreateParticleSystem (File: %s, Line: %s)\r\n", SOURCE, 485);
        SetLog(0, 0);
    }
    return isAdded;
}

// FUNCTION: SPEL 0x00446d80
void UpdateParticleSystems(float time, D3DMATRIX matrix)
{
    CEmitter* emitter = g_emitters;
    int count = 0; // nothing reads it, but the original counts too
    try
    {
        while (emitter)
        {
            count++;
            if (!emitter->Update(time, matrix._42))
            {
                CEmitter* finished = emitter;
                emitter = emitter->GetNext();
                g_emitters = finished->Remove();
            }
            else
                emitter = emitter->GetNext();
        }
    }
    catch (const char* message)
    {
        SetLog(0, 1);
        Log("GD EXCEPTION: %s (File: %s, Line: %s)\r\n", message, SOURCE, 554);
        SetLog(0, 0);
    }
    catch (...)
    {
        SetLog(0, 1);
        Log("GD EXCEPTION: Unknown exception in UpdateParticleSystems (File: %s, Line: %s)\r\n", SOURCE, 562);
        SetLog(0, 0);
    }
}

// FUNCTION: SPEL 0x00446e60
void DrawParticleSystems(D3DMATRIX matrix)
{
    try
    {
        if (g_unk0x0054cbc2 && g_alphaBlending)
        {
            GetDevice()->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, 1);
            GetDevice()->SetRenderState(D3DRENDERSTATE_SRCBLEND, g_blends[1].m_source);
            GetDevice()->SetRenderState(D3DRENDERSTATE_DESTBLEND, g_blends[1].m_destination);
        }
        CEmitter* emitter = g_emitters;
        while (emitter)
        {
            emitter->Draw(matrix);
            emitter = emitter->GetNext();
        }
        if (g_unk0x0054cbc2 && g_alphaBlending)
            GetDevice()->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, 0);
    }
    catch (const char* message)
    {
        SetLog(0, 1);
        Log("GD EXCEPTION: %s (File: %s, Line: %s)\r\n", message, SOURCE, 602);
        SetLog(0, 0);
    }
    catch (...)
    {
        SetLog(0, 1);
        Log("GD EXCEPTION: Unknown exception in DrawParticleSystems (File: %s, Line: %s)\r\n", SOURCE, 610);
        SetLog(0, 0);
    }
}

// FUNCTION: SPEL 0x00446f90
void DeleteParticleSystems()
{
    try
    {
        while (g_emitters)
            g_emitters = g_emitters->Remove();
    }
    catch (const char* message)
    {
        SetLog(0, 1);
        Log("GD EXCEPTION: %s (File: %s, Line: %s)\r\n", message, SOURCE, 629);
        SetLog(0, 0);
    }
    catch (...)
    {
        SetLog(0, 1);
        Log("GD EXCEPTION: Unknown exception in DeleteParticleSystems (File: %s, Line: %s)\r\n", SOURCE, 637);
        SetLog(0, 0);
    }
}

// FUNCTION: SPEL 0x00447050
CParticle::CParticle(float lifeTime, float mass, Vector3* speed, Vector3* position)
{
    m_age = 0.0f;
    m_lifeTime = lifeTime;
    m_mass = mass;
    m_position.x = position->x;
    m_position.y = position->y;
    m_position.z = position->z;
    m_force.x = 0.0f;
    m_force.y = 0.0f;
    m_force.z = 0.0f;
    m_speed.x = speed->x;
    m_speed.y = speed->y;
    m_speed.z = speed->z;
    m_rotation.x = 0.0f;
    m_rotation.y = 0.0f;
    m_rotation.z = 0.0f;
    m_unk0x40 = 1.0f;
    m_unk0x44 = 1.0f;
    m_unk0x48 = 1.0f;
    m_alpha = 1.0f;
    m_unk0x50 = 1.0f;
    m_unk0x54 = 1.0f;
    m_unk0x58 = 1.0f;
    m_unk0x5c = 0;
    m_meshList = 0;
    m_next = 0;
    m_previous = 0;
}

// FUNCTION: SPEL 0x004470e0
CParticle::~CParticle() {}

// FUNCTION: SPEL 0x004470f0
void CParticle::Add(float lifeTime, float mass, Vector3* speed, Vector3* position)
{
    CParticle* next = m_next;
    m_next = new CParticle(lifeTime, mass, speed, position);
    ShowError(m_next != 0, "%s (%d) Not enough mem for new particle.", SOURCE, 696);
    m_next->m_previous = this;
    m_next->m_next = next;
    if (next)
        next->m_previous = m_next;
}

// FUNCTION: SPEL 0x00447170
void CParticle::Add(CParticle* particle)
{
    ShowError(particle != 0, "%s (%d) Can not insert particle (NULL)", SOURCE, 709);
    if (particle)
    {
        particle->m_next = m_next;
        particle->m_previous = this;
        m_next = particle;
        if (particle->m_next)
            particle->m_next->SetPrevious(particle);
    }
}

// Deletes the particle and returns the first one that is left.
// FUNCTION: SPEL 0x004471c0
CParticle* CParticle::Remove()
{
    CParticle* first;
    if (m_previous)
    {
        m_previous->m_next = m_next;
        first = this;
        while (first->m_previous)
            first = first->m_previous;
    }
    else
        first = m_next;
    if (m_next)
        m_next->m_previous = m_previous;
    delete this;
    return first;
}

// FUNCTION: SPEL 0x00447210
Vector3* CParticle::GetPosition()
{
    return &m_position;
}

// FUNCTION: SPEL 0x00447220
Vector3* CParticle::GetRotation()
{
    return &m_rotation;
}

// FUNCTION: SPEL 0x00447230
Vector3* CParticle::GetSpeed()
{
    return &m_speed;
}

// FUNCTION: SPEL 0x00447240
float CParticle::GetLifeTime()
{
    return m_lifeTime;
}

// FUNCTION: SPEL 0x00447250
CParticle* CParticle::GetNext()
{
    return m_next;
}

// FUNCTION: SPEL 0x00447260
CParticle* CParticle::GetPrevious()
{
    return m_previous;
}

// FUNCTION: SPEL 0x00447270
void CParticle::SetNext(CParticle* particle)
{
    m_next = particle;
}

// FUNCTION: SPEL 0x00447280
void CParticle::SetPrevious(CParticle* particle)
{
    m_previous = particle;
}

// FUNCTION: SPEL 0x00447290
void CParticle::SetMeshList(int list)
{
    m_meshList = list;
}

// FUNCTION: SPEL 0x004472a0
void CParticle::SetFrame(int frame)
{
    m_frame = frame;
}

// Falls, and bounces on the ground. False when its time is over.
// FUNCTION: SPEL 0x004472b0
bool CParticle::DoUpdate(float time)
{
    m_age += time;
    if (m_age > m_lifeTime)
        return false;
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
    if (m_position.y <= 0.0f)
    {
        m_position.y = 0.0f;
        m_speed.y *= -0.75f;
    }
    if (m_age > m_lifeTime * 0.5)
    {
        float half = m_lifeTime * 0.5f;
        m_alpha = 1.0f - (m_age - half) / half;
    }
    return true;
}

// FUNCTION: SPEL 0x004473b0
bool CParticle::Update(float time)
{
    return DoUpdate(time);
}

// FUNCTION: SPEL 0x004473c0
void CParticle::Reset()
{
    m_age = 0.0f;
    m_lifeTime = GetRandom(2.0f, 5.0f);
    m_mass = 1.0f;
    m_position.x = 0.0f;
    m_position.y = 0.0f;
    m_position.z = 0.0f;
    m_force.x = 0.0f;
    m_force.y = 0.0f;
    m_force.z = 0.0f;
    m_speed.x = GetRandom(-5.0f, 5.0f);
    m_speed.y = GetRandom(10.0f, 20.0f);
    m_speed.z = GetRandom(-5.0f, 5.0f);
    m_rotation.x = 0.0f;
    m_rotation.y = 0.0f;
    m_rotation.z = 0.0f;
    m_unk0x40 = GetRandom(0.5f, 1.0f);
    m_unk0x44 = GetRandom(0.5f, 1.0f);
    m_unk0x48 = GetRandom(0.5f, 1.0f);
    m_alpha = 1.0f;
    m_unk0x50 = 1.0f;
    m_unk0x54 = 1.0f;
    m_unk0x58 = 1.0f;
    m_unk0x5c = 0;
    m_meshList = 0;
    MessageBeep(MB_OK);
}

// FUNCTION: SPEL 0x00447480
void CParticle::Draw()
{
    DoDraw();
}

// FUNCTION: SPEL 0x00447490
void CParticle::DoDraw()
{
    MeshList* list = &g_meshLists[g_animSystem.Find("par_spark")];
    DrawMesh(g_meshItems[list->m_items[0]].m_mesh);
}

// FUNCTION: SPEL 0x004474d0
CEmitter::CEmitter(int count, D3DMATRIX matrix, Vector3 speed, Vector3* direction)
{
    m_age = 0.0f;
    m_lifeTime = 9.0f;
    m_unk0x04 = false;
    m_count = (float)count;
    m_matrix = matrix;
    m_unk0x4d.x = 0.0f;
    m_unk0x4d.y = 0.0f;
    m_unk0x4d.z = 0.0f;
    m_speed.x = speed.x;
    m_speed.y = speed.y;
    m_speed.z = speed.z;
    m_direction.x = direction->x;
    m_direction.y = direction->y;
    m_direction.z = direction->z;
    m_unk0x75 = 0.0f;
    m_unk0x79 = 1.0f;
    m_unk0x7d = 0.0f;
    m_unk0x81 = 1.0f;
    m_unk0x85 = 1.0f;
    m_unk0x89 = 1.0f;
    m_unk0x8d = 1.0f;
    m_radius = 5.0f;
    m_texture = 0;
    m_unk0x9d = 0;
    Vector3 particleSpeed(0.0f, 10.0f, 0.0f);
    Vector3 particlePosition(0.0f, 0.0f, 0.0f);
    m_particles = new CParticle(GetRandom(1.0f, 3.0f), GetRandom(0.5f, 2.0f), &particleSpeed, &particlePosition);
    ShowError(m_particles != 0, "%s (%d) Not enough mem for new Particle", SOURCE, 1045);
    CParticle* particle = m_particles;
    for (int i = 1; i < count; i++)
    {
        particleSpeed.x = GetRandom(-5.0f, 5.0f);
        particleSpeed.y = GetRandom(10.0f, 20.0f);
        particleSpeed.z = GetRandom(-5.0f, 5.0f);
        particlePosition.x = GetRandom(-m_radius, m_radius);
        particlePosition.z = GetRandom(-m_radius, m_radius);
        particle->Add(GetRandom(1.0f, 3.0f), GetRandom(0.5f, 2.0f), &particleSpeed, &particlePosition);
    }
}

// FUNCTION: SPEL 0x00447710
CEmitter::CEmitter(D3DMATRIX matrix, Vector3 speed, Vector3* direction)
{
    m_next = 0;
    m_previous = 0;
    m_age = 0.0f;
    m_lifeTime = 9.0f;
    m_unk0x04 = false;
    m_count = 10.0f;
    m_matrix = matrix;
    m_unk0x4d.x = 0.0f;
    m_unk0x4d.y = 0.0f;
    m_unk0x4d.z = 0.0f;
    m_speed.x = speed.x;
    m_speed.y = speed.y;
    m_speed.z = speed.z;
    m_direction.x = direction->x;
    m_direction.y = direction->y;
    m_direction.z = direction->z;
    m_unk0x75 = 0.0f;
    m_unk0x79 = 1.0f;
    m_unk0x7d = 0.0f;
    m_unk0x81 = 1.0f;
    m_unk0x85 = 1.0f;
    m_unk0x89 = 1.0f;
    m_unk0x8d = 1.0f;
    m_radius = 5.0f;
    m_texture = 0;
    m_unk0x9d = 0;
}

// FUNCTION: SPEL 0x004477c0
CEmitter::~CEmitter() {}

// FUNCTION: SPEL 0x004477d0
void CEmitter::Add(int count, D3DMATRIX matrix, Vector3 speed)
{
    Vector3 direction;
    direction.x = speed.x;
    direction.y = speed.y;
    direction.z = speed.z;
    NormalizeVector(&direction);
    CEmitter* next = m_next;
    m_next = new CEmitter(count, matrix, speed, &direction);
    ShowError(m_next != 0, "%s (%d) Not enough mem for new Emitter.", SOURCE, 1117);
    m_next->m_previous = this;
    m_next->m_next = next;
    if (next)
        next->m_previous = m_next;
}

// <new> is needed: it tells the compiler that delete throws nothing.
// FUNCTION: SPEL 0x004478f0
CEmitter* CEmitter::Remove()
{
    CEmitter* first = 0;
    try
    {
        RemoveParticles();
        if (m_previous)
        {
            m_previous->m_next = m_next;
            first = this;
            while (first->m_previous)
                first = first->m_previous;
        }
        else
            first = m_next;
        if (m_next)
            m_next->m_previous = m_previous;
        delete this;
    }
    catch (const char* message)
    {
        SetLog(0, 1);
        Log("GD EXCEPTION: %s (File: %s, Line: %s)\r\n", message, SOURCE, 1159);
        SetLog(0, 0);
    }
    catch (...)
    {
        SetLog(0, 1);
        Log("GD EXCEPTION: Unknown exception in CEmitter.Remove (File: %s, Line: %s)\r\n", SOURCE, 1167);
        SetLog(0, 0);
    }
    return first;
}

// FUNCTION: SPEL 0x00447a10
void CEmitter::RemoveParticles() {}

// This one and the rest lie between Par_Main.cpp and Par_Paper.cpp.
// FUNCTION: SPEL 0x00447a20
CEmitter* CEmitter::GetNext()
{
    return m_next;
}

// FUNCTION: SPEL 0x00447a30
CEmitter* CEmitter::GetPrevious()
{
    return m_previous;
}

// FUNCTION: SPEL 0x00447a40
bool CEmitter::Add(CEmitter* emitter)
{
    if (!emitter)
        throw "CEmitter.Add: Can not add NULL system";
    emitter->m_next = m_next;
    m_next = emitter;
    emitter->m_previous = this;
    if (emitter->m_next)
        emitter->m_next->m_previous = emitter;
    return true;
}

// FUNCTION: SPEL 0x00447a90
bool CEmitter::DoUpdate(float time, float ground)
{
    m_age += time;
    if (m_age > m_lifeTime && !m_particles)
        return false;
    m_matrix(3, 0) += m_speed.x * time;
    m_matrix(3, 1) += m_speed.y * time;
    m_matrix(3, 2) += m_speed.z * time;
    CParticle* particle = m_particles;
    while (particle)
    {
        if (!particle->Update(time))
        {
            if (m_age < m_lifeTime)
            {
                if (m_unk0x04)
                {
                    Vector3 speed;
                    speed.x = particle->GetSpeed()->x + GetRandom(-4.0f, 4.0f);
                    speed.y = particle->GetSpeed()->y + GetRandom(5.0f, 8.0f);
                    speed.z = particle->GetSpeed()->z + GetRandom(-4.0f, 4.0f);
                    particle->Add(GetRandom(1.5f, 2.5f), GetRandom(0.25f, 1.0f), &speed, particle->GetPosition());
                    speed.x = particle->GetSpeed()->x + GetRandom(-4.0f, 4.0f);
                    speed.y = particle->GetSpeed()->y + GetRandom(5.0f, 8.0f);
                    speed.z = particle->GetSpeed()->z + GetRandom(-4.0f, 4.0f);
                    particle->Add(GetRandom(1.5f, 2.5f), GetRandom(0.25f, 1.0f), &speed, particle->GetPosition());
                    speed.x = particle->GetSpeed()->x + GetRandom(-4.0f, 4.0f);
                    speed.y = particle->GetSpeed()->y + GetRandom(5.0f, 8.0f);
                    speed.z = particle->GetSpeed()->z + GetRandom(-4.0f, 4.0f);
                    particle->Add(GetRandom(1.5f, 2.5f), GetRandom(0.25f, 1.0f), &speed, particle->GetPosition());
                }
                particle->Reset();
                particle = particle->GetNext();
            }
            else if (m_unk0x04)
            {
                particle->Reset();
                particle = particle->GetNext();
            }
            else
            {
                CParticle* finished = particle;
                particle = particle->GetNext();
                m_particles = finished->Remove();
            }
        }
        else
            particle = particle->GetNext();
    }
    return true;
}

// FUNCTION: SPEL 0x00447d60
bool CEmitter::Update(float time, float ground)
{
    return DoUpdate(time, ground);
}

// FUNCTION: SPEL 0x00447d80
void CEmitter::Draw(D3DMATRIX matrix)
{
    DoDraw(matrix);
}

// FUNCTION: SPEL 0x00447da0
void CEmitter::DoDraw(D3DMATRIX matrix)
{
    CParticle* particle = m_particles;
    while (particle)
    {
        Vector3 position;
        position.x = particle->GetPosition()->x;
        position.y = particle->GetPosition()->y;
        position.z = particle->GetPosition()->z;
        D3DMATRIX world = m_matrix;
        world._41 += position.x;
        world._42 += position.y;
        world._43 += position.z;
        g_d3dDevice.SetWorld(world);
        particle->Draw();
        particle = particle->GetNext();
    }
}
