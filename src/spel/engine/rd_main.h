// The road. Defined in rd_main.cpp; the names are ours, except those in the messages of the program.
#ifndef RD_MAIN_H
#define RD_MAIN_H

#include "../t_array.h"
#include "vector.h"

// The messages of the program call the four kinds of rectangles road, land, extra and rail.
//
// The members lie on even addresses that are not multiples of 4, so the original packed this on 2
// bytes (or 1).
#pragma pack(push, 2)
struct RoadMesh
{
    D3DLVERTEX* m_vertices;
    unsigned short* m_indices;
    int m_vertexCount;
    int m_indexCount;
};

class Road
{
public:
    Road();

    void Allocate(int roadCount, int landCount, int railCount, int extraCount);
    int GetRoadIndexCount();
    void AddRoadTriangle(unsigned short a, unsigned short b, unsigned short c);
    int GetLandIndexCount();
    void AddLandTriangle(unsigned short a, unsigned short b, unsigned short c);
    int GetRailIndexCount();
    void AddRailTriangle(unsigned short a, unsigned short b, unsigned short c);
    int GetExtraIndexCount();
    void AddExtraTriangle(unsigned short a, unsigned short b, unsigned short c);
    D3DLVERTEX* GetLandVertex(int first, int index);
    int AddLandVertex(D3DLVERTEX* vertex);
    D3DLVERTEX* GetRoadVertex(int first, int index);
    int AddRoadVertex(D3DLVERTEX* vertex);
    D3DLVERTEX* GetRailVertex(int first, int index);
    int AddRailVertex(D3DLVERTEX* vertex);
    D3DLVERTEX* GetRecord(int first, int index); // like GetLandVertex, for the extra ones
    int AddExtraVertex(D3DLVERTEX* vertex);
    void Load(const char* name);
    void LoadChunks(const char* path, const char* orderPath);
    void LoadObjects(char* path);
    void Draw(int chunk, int range);
    void DrawChunks(int first, int last);
    int FindChunk(int chunk, Vector3 position);

    int m_unk0x00;
    T_ARRAY<int> m_chunks; // the chunk at each place along the road
    int m_roadTexture;
    int m_landTexture;
    int m_railTexture;
    int m_extraTexture;
    RoadMesh m_railMesh;
    RoadMesh m_roadMesh;
    RoadMesh m_landMesh;
    RoadMesh m_extraMesh;
    int m_unk0x9a;
    int m_drawnTriangleCount;
    int m_drawnIndexCount;
};
#pragma pack(pop)

extern Road g_road;        // 0x00565178
extern Road* g_loadedRoad; // 0x00565b5c

// The first number of the .rmp file. It is -1 when the corners in there have a color.
extern int g_roadFormat; // 0x00565b60

#define g_chunkOrder g_road.m_chunks.m_items
#define g_chunkOrderCount g_road.m_chunks.m_count

// The chunks after one, and the ones around it. They give 1 when there are more of them, past the start
// or the finish.
int CalcStartAndEndChunk(int chunk, int range, int* first, int* last, int* firstWrapped,
                         int* lastWrapped); // 0x0047caf0
int GetChunkRange(int chunk, int range, int* first, int* last, int* firstWrapped, int* lastWrapped);

#endif
