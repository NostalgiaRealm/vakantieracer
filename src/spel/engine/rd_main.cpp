// The road. Original file: RED\Engine\prog\Rd_main.cpp. The names are ours, except those in the messages of
// the program. The functions before 0x0047bb80 lie between obj_phys.cpp and it, and GetChunkRange after
// it, so for these the file is a guess.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include "rd_main.h"

#include <stdio.h>

#include "../dxdraw/initlib.h"
#include "d3dev.h"
#include "math3d.h"
#include "rail.h"
#include "rd_drmap.h"
#include "waypoint.h"

#define SOURCE "D:\\Work\\RED\\Engine\\prog\\Rd_main.cpp"

FILE* OpenFileForReading(const char* name); // 0x004935d0
void CloseFile(FILE* file);                 // 0x00493740
void SetLog(int target, int enabled);       // 0x00491450
void ShowNextStep();                        // 0x0042e2c0
void PlaceObject(int type, const char* name, char* path, Vector3 angle, Vector3 position, int sample, int chunk,
                 int hasOwnTexture); // 0x0043f1f0

// GLOBAL: SPEL 0x00565b5c
Road* g_loadedRoad;

// GLOBAL: SPEL 0x00565b60
int g_roadFormat;

// FUNCTION: SPEL 0x0047b400
Road::Road() : m_chunks("m_chunks", "int")
{
    m_roadTexture = -1;
    m_landTexture = -1;
    m_railTexture = -1;
    m_extraTexture = -1;
    m_unk0x00 = 0;
    m_unk0x9a = 0;
    m_drawnTriangleCount = 0;
    m_drawnIndexCount = 0;
}

// The counts are numbers of rectangles, with four corners and two triangles each. The rails get twice the
// indices.
// FUNCTION: SPEL 0x0047b520
void Road::Allocate(int roadCount, int landCount, int railCount, int extraCount)
{
    m_railMesh.m_vertices = new D3DLVERTEX[railCount * 4];
    m_landMesh.m_vertices = new D3DLVERTEX[landCount * 4];
    m_roadMesh.m_vertices = new D3DLVERTEX[roadCount * 4];
    m_extraMesh.m_vertices = new D3DLVERTEX[extraCount * 4];
    m_railMesh.m_indices = new unsigned short[railCount * 12];
    m_extraMesh.m_indices = new unsigned short[extraCount * 6];
    m_landMesh.m_indices = new unsigned short[landCount * 6];
    m_roadMesh.m_indices = new unsigned short[roadCount * 6];
    m_extraMesh.m_vertexCount = 0;
    m_landMesh.m_vertexCount = 0;
    m_railMesh.m_vertexCount = 0;
    m_roadMesh.m_vertexCount = 0;
    m_extraMesh.m_indexCount = 0;
    m_landMesh.m_indexCount = 0;
    m_railMesh.m_indexCount = 0;
    m_roadMesh.m_indexCount = 0;
    g_loadedRoad = this;
}

// FUNCTION: SPEL 0x0047b650
int Road::GetRoadIndexCount()
{
    return m_roadMesh.m_indexCount;
}

// FUNCTION: SPEL 0x0047b660
void Road::AddRoadTriangle(unsigned short a, unsigned short b, unsigned short c)
{
    m_roadMesh.m_indices[m_roadMesh.m_indexCount] = a;
    m_roadMesh.m_indexCount++;
    m_roadMesh.m_indices[m_roadMesh.m_indexCount] = b;
    m_roadMesh.m_indexCount++;
    m_roadMesh.m_indices[m_roadMesh.m_indexCount] = c;
    m_roadMesh.m_indexCount++;
}

// FUNCTION: SPEL 0x0047b6b0
int Road::GetLandIndexCount()
{
    return m_landMesh.m_indexCount;
}

// FUNCTION: SPEL 0x0047b6c0
void Road::AddLandTriangle(unsigned short a, unsigned short b, unsigned short c)
{
    m_landMesh.m_indices[m_landMesh.m_indexCount] = a;
    m_landMesh.m_indexCount++;
    m_landMesh.m_indices[m_landMesh.m_indexCount] = b;
    m_landMesh.m_indexCount++;
    m_landMesh.m_indices[m_landMesh.m_indexCount] = c;
    m_landMesh.m_indexCount++;
}

// FUNCTION: SPEL 0x0047b720
int Road::GetRailIndexCount()
{
    return m_railMesh.m_indexCount;
}

// FUNCTION: SPEL 0x0047b730
void Road::AddRailTriangle(unsigned short a, unsigned short b, unsigned short c)
{
    m_railMesh.m_indices[m_railMesh.m_indexCount] = a;
    m_railMesh.m_indexCount++;
    m_railMesh.m_indices[m_railMesh.m_indexCount] = b;
    m_railMesh.m_indexCount++;
    m_railMesh.m_indices[m_railMesh.m_indexCount] = c;
    m_railMesh.m_indexCount++;
}

// FUNCTION: SPEL 0x0047b780
int Road::GetExtraIndexCount()
{
    return m_extraMesh.m_indexCount;
}

// FUNCTION: SPEL 0x0047b790
void Road::AddExtraTriangle(unsigned short a, unsigned short b, unsigned short c)
{
    m_extraMesh.m_indices[m_extraMesh.m_indexCount] = a;
    m_extraMesh.m_indexCount++;
    m_extraMesh.m_indices[m_extraMesh.m_indexCount] = b;
    m_extraMesh.m_indexCount++;
    m_extraMesh.m_indices[m_extraMesh.m_indexCount] = c;
    m_extraMesh.m_indexCount++;
}

// FUNCTION: SPEL 0x0047b800
D3DLVERTEX* Road::GetLandVertex(int first, int index)
{
    return &m_landMesh.m_vertices[m_landMesh.m_indices[first + index]];
}

// FUNCTION: SPEL 0x0047b830
int Road::AddLandVertex(D3DLVERTEX* vertex)
{
    if (!m_unk0x9a)
    {
        vertex->tu = (float)fabs(vertex->tu) * g_mainTexturePartWidth + g_textures[m_landTexture].m_left;
        vertex->tv = (float)fabs(vertex->tv) * g_mainTexturePartHeight + g_textures[m_landTexture].m_top;
    }
    m_landMesh.m_vertices[m_landMesh.m_vertexCount] = *vertex;
    return m_landMesh.m_vertexCount++;
}

// FUNCTION: SPEL 0x0047b8b0
D3DLVERTEX* Road::GetRoadVertex(int first, int index)
{
    return &m_roadMesh.m_vertices[m_roadMesh.m_indices[first + index]];
}

// FUNCTION: SPEL 0x0047b8e0
int Road::AddRoadVertex(D3DLVERTEX* vertex)
{
    if (!m_unk0x9a)
    {
        vertex->tu = (float)fabs(vertex->tu) * g_mainTexturePartWidth + g_textures[m_roadTexture].m_left;
        vertex->tv = (float)fabs(vertex->tv) * g_mainTexturePartHeight + g_textures[m_roadTexture].m_top;
    }
    m_roadMesh.m_vertices[m_roadMesh.m_vertexCount] = *vertex;
    return m_roadMesh.m_vertexCount++;
}

// FUNCTION: SPEL 0x0047b950
D3DLVERTEX* Road::GetRailVertex(int first, int index)
{
    return &m_railMesh.m_vertices[m_railMesh.m_indices[first + index]];
}

// FUNCTION: SPEL 0x0047b980
int Road::AddRailVertex(D3DLVERTEX* vertex)
{
    if (!m_unk0x9a)
    {
        vertex->tu = (float)fabs(vertex->tu) * g_mainTexturePartWidth + g_textures[m_railTexture].m_left;
        vertex->tv = (float)fabs(vertex->tv) * g_mainTexturePartHeight + g_textures[m_railTexture].m_top;
    }
    m_railMesh.m_vertices[m_railMesh.m_vertexCount] = *vertex;
    return m_railMesh.m_vertexCount++;
}

// The corner of an extra triangle, as GetLandVertex gives one of a land triangle.
// FUNCTION: SPEL 0x0047b9f0
D3DLVERTEX* Road::GetRecord(int first, int index)
{
    return &m_extraMesh.m_vertices[m_extraMesh.m_indices[first + index]];
}

// FUNCTION: SPEL 0x0047ba20
int Road::AddExtraVertex(D3DLVERTEX* vertex)
{
    if (!m_unk0x9a)
    {
        vertex->tu = (float)fabs(vertex->tu) * g_mainTexturePartWidth + g_textures[m_extraTexture].m_left;
        vertex->tv = (float)fabs(vertex->tv) * g_mainTexturePartHeight + g_textures[m_extraTexture].m_top;
    }
    m_extraMesh.m_vertices[m_extraMesh.m_vertexCount] = *vertex;
    return m_extraMesh.m_vertexCount++;
}

// Loads the files of a stage: the rails, the waypoints, the road with the order of its chunks, and the
// objects.
// FUNCTION: SPEL 0x0047baa0
void Road::Load(const char* name)
{
    char path[256];
    char orderPath[256];
    sprintf(path, "%s.%s", name, "cmp");
    LoadRails(path);
    ShowNextStep();
    sprintf(path, "%s.%s", name, "dmp");
    LoadWaypoints(path);
    ShowNextStep();
    sprintf(path, "%s.%s", name, "pmp");
    sprintf(orderPath, "%s.%s", name, "rmp");
    LoadChunks(path, orderPath);
    ShowNextStep();
    sprintf(path, "%s.%s", name, "omp");
    LoadObjects(path);
}

// Loads the pieces of road, and the order that they come in. Each one gets its direction from the chunks
// before and after it. The last one gets the direction, the
// normal and one of the two matrices of the one before it.
// FUNCTION: SPEL 0x0047bb80
void Road::LoadChunks(const char* path, const char* orderPath)
{
    if (m_roadTexture == -1 || m_landTexture == -1 || m_railTexture == -1)
        FatalError("%s(%d) - Textures not set. Cannot load road.\n", SOURCE, 320);
    FILE* file = OpenFileForReading(path);
    FILE* orderFile = OpenFileForReading(orderPath);
    if (!file)
        FatalError("%s(%d) - File open failed for file %s.\n", SOURCE, 330, path);
    // This message asks for two texts more than it gets, also in the original.
    if (!orderFile)
        FatalError("%s(%d) - %s::%s() - File open failed for file %s.\n", SOURCE, 335, orderPath);
    fread(&g_roadFormat, 4, 1, orderFile);
    int unknown;
    int drawCount;
    int count;
    if (g_roadFormat < 0)
        fread(&unknown, 4, 1, orderFile);
    else
        unknown = g_roadFormat;
    fread(&drawCount, 4, 1, orderFile);
    fread(&count, 4, 1, file);
    if (drawCount != count)
        FatalError("%s(%d) -\nData-chunk count does not match draw-chunk count %d (draw) !=%d (data).\n", SOURCE, 354,
                   drawCount, count);
    Log("m_chunks alloc %d\n", count);
    m_chunks.Allocate(count);
    Allocate(count * 16, count * 24, count * 12, count * 12);
    AllocateChunks(count);
    int i;
    for (i = 0; i < count; i++)
    {
        m_chunks.New();
        m_chunks[i] = LoadChunk(file, orderFile);
    }
    ShowNextStep();
    Vector3 previous;
    Vector3 next;
    for (i = 0; i < count - 1; i++)
    {
        if (i == 0)
            previous = g_chunks[m_chunks[count - 1]].m_position;
        else
            previous = g_chunks[m_chunks[i - 1]].m_position;
        next = g_chunks[m_chunks[i + 1]].m_position;
        g_chunks[i].SetDirection(&previous, &next);
        g_chunks[m_chunks[i]].CalcMatrix();
    }
    previous = g_chunks[i - 1].m_position;
    next = g_chunks[m_chunks[0]].m_position;
    g_chunks[i].SetDirection(&previous, &next);
    g_chunks[m_chunks[i]].CalcMatrix();
    g_chunks[m_chunks[i]].m_unk0x5c = g_chunks[m_chunks[i - 1]].m_unk0x5c;
    g_chunks[m_chunks[i]].m_distance = g_chunks[m_chunks[i - 1]].m_distance;
    g_chunks[m_chunks[i]].m_side = g_chunks[m_chunks[i - 1]].m_side;
    g_chunks[m_chunks[i]].m_normal = g_chunks[m_chunks[i - 1]].m_normal;
    g_chunks[m_chunks[i]].m_direction = g_chunks[m_chunks[i - 1]].m_direction;
    ShowNextStep();
    CloseFile(file);
    CloseFile(orderFile);
}

// FUNCTION: SPEL 0x0047c0b0
void Road::LoadObjects(char* path)
{
    FILE* file = OpenFileForReading(path);
    if (!file)
        FatalError("%s(%d) - File open failed for file %s.\n", SOURCE, 439, path);
    int count;
    fread(&count, 4, 1, file);
    for (int i = 0; i < count; i++)
    {
        int chunk;
        int type;
        Vector3 position;
        Vector3 angle;
        char name[32];
        int sample;
        fread(&chunk, 4, 1, file);
        fread(&type, 4, 1, file);
        fread(&position.x, 4, 1, file);
        fread(&position.y, 4, 1, file);
        fread(&position.z, 4, 1, file);
        fread(&angle.x, 4, 1, file);
        fread(&angle.y, 4, 1, file);
        fread(&angle.z, 4, 1, file);
        fread(name, 1, 32, file);
        fread(&sample, 4, 1, file);
        PlaceObject(type, name, path, angle, position, sample, chunk, m_unk0x9a);
        Log("Currently loaded objects: %d of %d\n", i, count);
    }
    CloseFile(file);
}

// Draws the chunks from one on.
// FUNCTION: SPEL 0x0047c230
void Road::Draw(int chunk, int range)
{
    int firstWrapped, lastWrapped;
    m_drawnTriangleCount = 0;
    m_drawnIndexCount = 0;
    int wraps = CalcStartAndEndChunk(chunk, range, &chunk, &range, &firstWrapped, &lastWrapped);
    DrawChunks(chunk, range);
    if (wraps)
        DrawChunks(firstWrapped, lastWrapped);
}

// Draws the triangles of a range of chunks, one kind after the other.
// FUNCTION: SPEL 0x0047c2b0
void Road::DrawChunks(int first, int last)
{
    int start = g_chunkArray[first].m_firstRoadIndex;
    int count = g_chunkArray[last].m_lastRoadIndex - start;
    m_drawnTriangleCount += count / 3;
    m_drawnIndexCount += count;
    if (count > 0)
    {
        g_d3dDevice.SetWorld(g_identityMatrix);
        if (m_unk0x9a)
        {
            g_materials[g_defaultMaterial]->SetTexture(m_roadTexture);
            g_d3dDevice.SetTexture(m_roadTexture);
        }
        int error = GetDevice()->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, D3DVT_LVERTEX, m_roadMesh.m_vertices,
                                                      m_roadMesh.m_vertexCount, &m_roadMesh.m_indices[start], count,
                                                      D3DDP_DONOTUPDATEEXTENTS);
        if (error)
            FatalError(" %s(%d) : D3DError DrawPrimitive : %s\n", SOURCE, 542, GetDirect3DError(error));
    }

    start = g_chunkArray[first].m_firstLandIndex;
    count = g_chunkArray[last].m_lastLandIndex - start;
    m_drawnTriangleCount += count / 3;
    m_drawnIndexCount += count;
    if (count > 0)
    {
        if (m_unk0x9a)
        {
            g_materials[g_defaultMaterial]->SetTexture(m_landTexture);
            g_d3dDevice.SetTexture(m_landTexture);
        }
        int error = GetDevice()->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, D3DVT_LVERTEX, m_landMesh.m_vertices,
                                                      m_landMesh.m_vertexCount, &m_landMesh.m_indices[start], count,
                                                      D3DDP_DONOTUPDATEEXTENTS);
        if (error)
        {
            SetLog(0, 1);
            Log("start %d, end %d\n", first, last);
            SetLog(0, 0);
            FatalError(" %s(%d) : D3DError DrawPrimitive : %s\n", SOURCE, 574, GetDirect3DError(error));
        }
    }

    start = g_chunkArray[first].m_firstRailIndex;
    count = g_chunkArray[last].m_lastRailIndex - start;
    m_drawnTriangleCount += count / 3;
    m_drawnIndexCount += count;
    if (count > 0)
    {
        if (m_unk0x9a)
        {
            g_materials[g_defaultMaterial]->SetTexture(m_railTexture);
            g_d3dDevice.SetTexture(m_railTexture);
        }
        int error = GetDevice()->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, D3DVT_LVERTEX, m_railMesh.m_vertices,
                                                      m_railMesh.m_vertexCount, &m_railMesh.m_indices[start], count,
                                                      D3DDP_DONOTUPDATEEXTENTS);
        if (error)
            FatalError(" %s(%d) : D3DError DrawPrimitive : %s\n", SOURCE, 605, GetDirect3DError(error));
    }

    start = g_chunkArray[first].m_firstExtraIndex;
    count = g_chunkArray[last].m_lastExtraIndex - start;
    m_drawnTriangleCount += count / 3;
    m_drawnIndexCount += count;
    if (count > 0)
    {
        if (m_unk0x9a)
        {
            g_materials[g_defaultMaterial]->SetTexture(m_extraTexture);
            g_d3dDevice.SetTexture(m_extraTexture);
        }
        int error = GetDevice()->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, D3DVT_LVERTEX, m_extraMesh.m_vertices,
                                                      m_extraMesh.m_vertexCount, &m_extraMesh.m_indices[start], count,
                                                      D3DDP_WAIT);
        if (error)
            FatalError(" %s(%d) : D3DError DrawPrimitive : %s\n", SOURCE, 636, GetDirect3DError(error));
    }
}

inline int GetPrevious(int place, int count)
{
    int previous = place - 1;
    if (previous == -1)
        return count - 1;
    return previous;
}

// The place along the road of the chunk that a position lies in. It looks from one chunk on, forwards or
// backwards, and goes on from the other end of the road when that finds nothing.
// FUNCTION: SPEL 0x0047c810
int Road::FindChunk(int chunk, Vector3 position)
{
    int count = m_chunks.m_count;
    if (chunk < 0 || chunk > count)
        FatalError("%s[%d] : Illegal start chunk [%d]\n", SOURCE, 703, chunk);
    int i;
    Vector3 origin = g_chunks[m_chunks[chunk]].m_position;
    Vector3 side = g_chunks[m_chunks[chunk]].m_side;
    Vector3 offset = position - origin;
    if (offset.x * side.z - offset.z * side.x > 0.0f)
    {
        for (i = chunk; i >= 0; i--)
        {
            origin = g_chunks[m_chunks[i]].m_position;
            side = g_chunks[m_chunks[i]].m_side;
            offset = position - origin;
            if (offset.x * side.z - offset.z * side.x < 0.0f)
                return i;
        }
    }
    else
    {
        for (i = chunk; i < count; i++)
        {
            origin = g_chunks[m_chunks[i]].m_position;
            side = g_chunks[m_chunks[i]].m_side;
            offset = position - origin;
            if (offset.x * side.z - offset.z * side.x > 0.0f)
                return GetPrevious(i, count);
        }
    }
    if (i == 0)
    {
        for (i = count - 1; i >= 0; i--)
        {
            origin = g_chunks[m_chunks[i]].m_position;
            side = g_chunks[m_chunks[i]].m_side;
            offset = position - origin;
            if (offset.x * side.z - offset.z * side.x < 0.0f)
                return i;
        }
    }
    else
    {
        for (i = 0; i < count; i++)
        {
            origin = g_chunks[m_chunks[i]].m_position;
            side = g_chunks[m_chunks[i]].m_side;
            offset = position - origin;
            if (offset.x * side.z - offset.z * side.x > 0.0f)
                return GetPrevious(i, count);
        }
    }
    return i;
}

// The chunks from this one on, and the ones past the finish.
// FUNCTION: SPEL 0x0047caf0
int CalcStartAndEndChunk(int chunk, int range, int* first, int* last, int* firstWrapped, int* lastWrapped)
{
    int count = g_chunkCount;
    int wraps = 0;
    if (chunk < 0 || chunk > g_chunkCount)
        FatalError("(calc_start_and_end_chunk) illegal start chunk: %d", chunk);
    int endWrapped = count + 1;
    int start = chunk;
    if (start < 0)
        start = 0;
    if (start >= count)
        start = count - 1;
    int end = chunk + range;
    if (end < 0)
        end = 0;
    if (end >= count)
    {
        wraps = 1;
        endWrapped = end - count;
        end = count - 1;
    }
    *first = start;
    *last = end;
    *firstWrapped = 0;
    *lastWrapped = endWrapped;
    return wraps;
}

// The chunks on both sides of one, and the ones past the start or the finish.
// FUNCTION: SPEL 0x0047cb70
int GetChunkRange(int chunk, int range, int* first, int* last, int* firstWrapped, int* lastWrapped)
{
    *first = chunk - range;
    *last = chunk + range;
    if (*first < 0)
    {
        *firstWrapped = 0;
        *lastWrapped = *last % g_chunkOrderCount;
        *first += g_chunkOrderCount - 1;
        *last = g_chunkOrderCount - 1;
        return 1;
    }
    if (*last > g_chunkOrderCount - 1)
    {
        *firstWrapped = 0;
        *lastWrapped = *last % g_chunkOrderCount;
        *last = g_chunkOrderCount - 1;
        return 1;
    }
    return 0;
}
