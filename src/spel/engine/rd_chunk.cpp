// The pieces of road. Original file: RED\Engine\prog\Rd_chunk.cpp. The names are ours. The functions before
// 0x00478680 lie between rd_drmap.cpp and it, so for these the file is a guess.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include "waypoint.h"

#include "../dxdraw/initlib.h"
#include "d3dutils.h"
#include "ifc_main.h"
#include "math3d.h"
#include "plane.h"
#include "rd_main.h"
#include "triangle.h"

#define SOURCE "D:\\Work\\RED\\Engine\\prog\\Rd_chunk.cpp"

const int MAX_LANES = 12;
const int MAX_ROAD_PLANES = 16;
const int MAX_LAND_PLANES = 24;
const int MAX_EXTRA_PLANES = 12;
const int MAX_RAIL_PLANES = 12;

// GLOBAL: SPEL 0x00565ae8
// g_chunkArray
T_ARRAY<Chunk> g_chunkArray("g_chunks", "c_chunk");

// LoadPlanes empties the array of planes again, so it only has to hold those of one chunk.
// FUNCTION: SPEL 0x00478560
void AllocateChunks(int count)
{
    g_chunkArray.Allocate(count);
    AllocatePlanes(152);
}

// FUNCTION: SPEL 0x00478580
int LoadChunk(FILE* file, FILE* planeFile)
{
    int chunk = g_chunkArray.New();
    Log("loading chunk: %d\n", chunk);
    g_chunks[chunk].Load(file);
    g_chunks[chunk].LoadPlanes(planeFile);
    return chunk;
}

// FUNCTION: SPEL 0x00478660
Chunk::Chunk()
{
    m_isLoaded = 0;
    m_laneCount = 0;
    m_oppositeLaneCount = 0;
    m_railCount = 0;
}

// FUNCTION: SPEL 0x00478680
void Chunk::Load(FILE* file)
{
    int i;
    int rail = 0;
    int lane = 0;
    fread(&m_position.x, 4, 1, file);
    fread(&m_position.y, 4, 1, file);
    fread(&m_position.z, 4, 1, file);
    for (i = 0; i < 2; i++)
        fread(&m_triggers[i], 4, 1, file);

    fread(&m_railCount, 4, 1, file);
    for (i = 0; i < m_railCount; i++)
    {
        fread(&rail, 4, 1, file);
        m_rails[i] = rail;
    }

    fread(&m_laneCount, 4, 1, file);
    if (m_laneCount > MAX_LANES)
        FatalError("%s(%d) - chunk waypoint left overflow\n", SOURCE, 118, m_laneCount, MAX_LANES);
    for (i = 0; i < m_laneCount; i++)
    {
        fread(&lane, 4, 1, file);
        m_lanes[i] = lane;
    }

    fread(&m_oppositeLaneCount, 4, 1, file);
    if (m_oppositeLaneCount > MAX_LANES)
        FatalError("%s(%d) - chunk waypoint left overflow\n", SOURCE, 134, m_oppositeLaneCount, MAX_LANES);
    for (i = 0; i < m_oppositeLaneCount; i++)
    {
        fread(&lane, 4, 1, file);
        m_oppositeLanes[i] = lane;
    }
    m_isLoaded = 1;
}

// The height of the plane through the position of the chunk.
// FUNCTION: SPEL 0x00478830
float Chunk::GetHeight(float x, float z)
{
    return (m_distance - m_normal.x * x - m_normal.z * z) / m_normal.y;
}

// Works out the angles of the chunk from its direction, and the matrix that tilts something with the slope
// of the road.
// FUNCTION: SPEL 0x00478850
void Chunk::CalcMatrix()
{
    Vector3 flat = m_direction;
    float length = (float)sqrt(flat.x * flat.x + flat.z * flat.z);
    flat.x /= length;
    flat.z /= length;
    m_angle = (int)((atan2(flat.z, flat.x) - PI * 0.5f) * g_sineScale / TWO_PI);
    float angle = (float)atan2(flat.x, flat.z);
    float pitch = (float)atan2(m_direction.y,
                               (float)sqrt(m_direction.x * m_direction.x + m_direction.z * m_direction.z));
    m_pitch = (int)(g_sineScale * pitch / TWO_PI);
    D3DMATRIX back = RotateY(-angle);
    D3DMATRIX turn = RotateY(angle);
    D3DMATRIX tilt = RotateX(pitch);
    m_matrix = g_identityMatrix;
    m_matrix = MultiplyMatrices(m_matrix, back);
    m_matrix = MultiplyMatrices(m_matrix, tilt);
    m_matrix = MultiplyMatrices(m_matrix, turn);
}

// FUNCTION: SPEL 0x004789e0
void Chunk::LoadPlanes(FILE* file)
{
    int i;
    int roads[MAX_ROAD_PLANES];
    int lands[MAX_LAND_PLANES];
    int extras[MAX_EXTRA_PLANES];
    int rails[MAX_RAIL_PLANES];
    int roadCount;
    int landCount;
    int extraCount;
    int railCount;
    fread(&roadCount, 4, 1, file);
    if (roadCount > MAX_ROAD_PLANES)
        FatalError("%s(%d) - Too many road-planes (%d) of max (%d).\n", SOURCE, 233, roadCount, MAX_ROAD_PLANES);
    for (i = 0; i < roadCount; i++)
        roads[i] = LoadPlane(file);
    fread(&landCount, 4, 1, file);
    if (landCount > MAX_LAND_PLANES)
        FatalError("%s(%d) - Too many land-planes (%d) of max (%d).\n", SOURCE, 248, landCount, MAX_LAND_PLANES);
    for (i = 0; i < landCount; i++)
        lands[i] = LoadPlane(file);
    fread(&extraCount, 4, 1, file);
    if (extraCount > MAX_EXTRA_PLANES)
        FatalError("%s(%d) - Too many extra-planes (%d) of max (%d).\n", SOURCE, 263, extraCount, MAX_EXTRA_PLANES);
    for (i = 0; i < extraCount; i++)
        extras[i] = LoadPlane(file);
    fread(&railCount, 4, 1, file);
    if (railCount > MAX_RAIL_PLANES)
        FatalError("%s(%d) - Too many rail-planes (%d) of max (%d).\n", SOURCE, 279, railCount, MAX_RAIL_PLANES);
    for (i = 0; i < railCount; i++)
        rails[i] = LoadPlane(file);
    AddPlanes(roads, roadCount, lands, landCount, extras, extraCount, rails, railCount);
    g_planes.FreeAll();
}

// The comparison needs a stub for this one: Road::LoadChunks calls both this and CalcMatrix.
#pragma auto_inline(off) // else the compiler copies the empty stub into its callers
// STUB: SPEL 0x00479970
void Chunk::SetDirection(Vector3* previous, Vector3* next)
{
}
#pragma auto_inline(on)

inline int GetQuadrant(D3DLVERTEX* vertex, Vector3* point)
{
    if (vertex->x <= point->x)
    {
        if (vertex->z <= point->z)
            return 2;
        return 1;
    }
    if (vertex->z <= point->z)
        return 3;
    return 0;
}

// Whether a point lies in a triangle, seen from above. It counts how often the corners go round the point.
// FUNCTION: SPEL 0x00479b90
bool IsInside(Vector3* point, D3DLVERTEX** corners)
{
    int winding = 0;
    int last = GetQuadrant(corners[2], point);
    int previous = 2;
    for (int i = 0; i < 3; i++)
    {
        int quadrant = GetQuadrant(corners[i], point);
        if (last != quadrant)
        {
            if (((last + 1) & 3) == quadrant)
            {
                winding++;
            }
            else if (((quadrant + 1) & 3) == last)
            {
                winding--;
            }
            else
            {
                Vector3 edge;
                Vector3 offset;
                edge.x = corners[i]->x - corners[previous]->x;
                edge.z = corners[i]->z - corners[previous]->z;
                offset.x = point->x - corners[previous]->x;
                offset.z = point->z - corners[previous]->z;
                if (edge.x * offset.z - edge.z * offset.x <= 0.0f)
                    winding -= 2;
                else
                    winding += 2;
            }
        }
        last = quadrant;
        previous = i;
    }
    if (winding == 0)
        return false;
    return true;
}

// The triangle under or above a position: the first index of its corners, its kind (0 for land, 1 for road
// and 2 for extra) and its number. They are -1 when there is none. A steep triangle does not count.
// FUNCTION: SPEL 0x00479cb0
void Chunk::FindTriangle(Vector3 position, int* index, int* kind, int* triangle)
{
    D3DLVERTEX* corners[3];
    Vector3 point;
    point.x = position.x;
    point.y = 0.0f;
    point.z = position.z;
    int i;
    int n;
    int last;

    n = 0;
    last = m_lastLandIndex;
    for (i = m_firstLandIndex; i < last; i += 3)
    {
        corners[0] = g_loadedRoad->GetLandVertex(i, 0);
        corners[1] = g_loadedRoad->GetLandVertex(i, 1);
        corners[2] = g_loadedRoad->GetLandVertex(i, 2);
        if (IsInside(&point, corners) == true && m_landPlanes.m_normals[n].y > 0.4f)
        {
            *index = i;
            *kind = 0;
            *triangle = n;
            return;
        }
        n++;
    }

    n = 0;
    last = m_lastRoadIndex;
    for (i = m_firstRoadIndex; i < last; i += 3)
    {
        corners[0] = g_loadedRoad->GetRoadVertex(i, 0);
        corners[1] = g_loadedRoad->GetRoadVertex(i, 1);
        corners[2] = g_loadedRoad->GetRoadVertex(i, 2);
        if (IsInside(&point, corners) == true && m_roadPlanes.m_normals[n].y > 0.4f)
        {
            *index = i;
            *kind = 1;
            *triangle = n;
            Log("Found road plane: %d %d\n", *index, n);
            return;
        }
        n++;
    }

    n = 0;
    last = m_lastExtraIndex;
    for (i = m_firstExtraIndex; i < last; i += 3)
    {
        corners[0] = g_loadedRoad->GetRecord(i, 0);
        corners[1] = g_loadedRoad->GetRecord(i, 1);
        corners[2] = g_loadedRoad->GetRecord(i, 2);
        if (IsInside(&point, corners) == true && m_extraPlanes.m_normals[n].y > 0.4f)
        {
            *index = i;
            *kind = 2;
            *triangle = n;
            Log("Found extra plane: %d %d\n", *index, n);
            return;
        }
        n++;
    }

    *index = -1;
    *kind = -1;
    *triangle = -1;
}

// The height of a triangle that FindTriangle gave.
// FUNCTION: SPEL 0x00479f10
float Chunk::GetTriangleHeight(Vector3 position, int kind, int triangle)
{
    switch (kind)
    {
    case 0:
        return (m_landPlanes.m_distances[triangle] - m_landPlanes.m_normals[triangle].x * position.x -
                m_landPlanes.m_normals[triangle].z * position.z) /
               m_landPlanes.m_normals[triangle].y;
    case 1:
        return (m_roadPlanes.m_distances[triangle] - m_roadPlanes.m_normals[triangle].x * position.x -
                m_roadPlanes.m_normals[triangle].z * position.z) /
               m_roadPlanes.m_normals[triangle].y;
    case 2:
        return (m_extraPlanes.m_distances[triangle] - m_extraPlanes.m_normals[triangle].x * position.x -
                m_extraPlanes.m_normals[triangle].z * position.z) /
               m_extraPlanes.m_normals[triangle].y;
    default:
        return (m_distance - m_normal.x * position.x - m_normal.z * position.z) / m_normal.y;
    }
}

// The color of the third corner of a triangle that FindTriangle gave.
// FUNCTION: SPEL 0x00479fe0
unsigned int Chunk::GetColor(int kind, int index)
{
    switch (kind)
    {
    case 0:
        return g_loadedRoad->GetLandVertex(index, 2)->color;
    case 1:
        return g_loadedRoad->GetRoadVertex(index, 2)->color;
    case 2:
        return g_loadedRoad->GetRecord(index, 2)->color;
    default:
        return RGB_MAKE(255, 255, 255);
    }
}

// The kinds have another order here: 0 for road, 1 for land, 2 for extra and 3 for rail.
// FUNCTION: SPEL 0x0047a040
int Chunk::GetTriangleCount(int kind)
{
    switch (kind)
    {
    case 0:
        return (m_lastRoadIndex - m_firstRoadIndex) / 3;
    case 1:
        return (m_lastLandIndex - m_firstLandIndex) / 3;
    case 2:
        return (m_lastExtraIndex - m_firstExtraIndex) / 3;
    case 3:
        return (m_lastRailIndex - m_firstRailIndex) / 3;
    default:
        return 0;
    }
}

inline Vector3* Chunk::GetNormal(int kind, int triangle)
{
    switch (kind)
    {
    case 0:
        return &m_roadPlanes.m_normals[triangle];
    case 1:
        return &m_landPlanes.m_normals[triangle];
    case 2:
        return &m_extraPlanes.m_normals[triangle];
    case 3:
        return &m_railPlanes.m_normals[triangle];
    default:
        FatalError("(%s):%d Illegal type specified", SOURCE, 1013);
        return 0;
    }
}

inline float Chunk::GetDistance(int kind, int triangle)
{
    switch (kind)
    {
    case 0:
        return m_roadPlanes.m_distances[triangle];
    case 1:
        return m_landPlanes.m_distances[triangle];
    case 2:
        return m_extraPlanes.m_distances[triangle];
    case 3:
        return m_railPlanes.m_distances[triangle];
    default:
        FatalError("(%s):%d Illegal triangle type specified\n", SOURCE, 973);
        return 0.0f;
    }
}

// The kinds are those of GetTriangleCount. A road triangle gets its normal and distance twice.
// FUNCTION: SPEL 0x0047a0b0
bool Chunk::GetTriangle(int triangle, int kind, Triangle* result)
{
    int first = triangle * 3;
    switch (kind)
    {
    case 0:
        if (m_lastRoadIndex - m_firstRoadIndex < first)
            return false;
        first += m_firstRoadIndex;
        result->SetVertex(0, g_loadedRoad->GetRoadVertex(first, 0));
        result->SetVertex(1, g_loadedRoad->GetRoadVertex(first, 1));
        result->SetVertex(2, g_loadedRoad->GetRoadVertex(first, 2));
        result->SetNormal(GetNormal(0, triangle));
        result->SetDistance(GetDistance(0, triangle));
        break;
    case 1:
        if (m_lastLandIndex - m_firstLandIndex < first)
            return false;
        first += m_firstLandIndex;
        result->SetVertex(0, g_loadedRoad->GetLandVertex(first, 0));
        result->SetVertex(1, g_loadedRoad->GetLandVertex(first, 1));
        result->SetVertex(2, g_loadedRoad->GetLandVertex(first, 2));
        break;
    case 2:
        if (m_lastExtraIndex - m_firstExtraIndex < first)
            return false;
        first += m_firstExtraIndex;
        result->SetVertex(0, g_loadedRoad->GetRecord(first, 0));
        result->SetVertex(1, g_loadedRoad->GetRecord(first, 1));
        result->SetVertex(2, g_loadedRoad->GetRecord(first, 2));
        break;
    case 3:
        if (m_lastRailIndex - m_firstRailIndex < first)
            return false;
        first += m_firstRailIndex;
        result->SetVertex(0, g_loadedRoad->GetRailVertex(first, 0));
        result->SetVertex(1, g_loadedRoad->GetRailVertex(first, 1));
        result->SetVertex(2, g_loadedRoad->GetRailVertex(first, 2));
        break;
    default:
        return false;
    }
    result->SetNormal(GetNormal(kind, triangle));
    result->SetDistance(GetDistance(kind, triangle));
    return true;
}

// Looks in one chunk, and then in the ones after and before it in turn.
// FUNCTION: SPEL 0x0047a3c0
void FindGroundTriangle(int* chunk, int range, Vector3 position, int* index, int* kind, int* triangle)
{
    int count = range * 2 + 1;
    int step = 0;
    int current = *chunk;
    g_chunks[current].FindTriangle(position, index, kind, triangle);
    int n = 1;
    while (*index == -1 && n < count)
    {
        if (step < 0)
            step--;
        else
            step++;
        current += step;
        current = WrapChunk(current);
        g_chunks[current].FindTriangle(position, index, kind, triangle);
        n++;
        step = -step;
    }
    *chunk = current;
}

// TEMPLATE: SPEL 0x0047a4b0
// T_ARRAY<Chunk>::Allocate
