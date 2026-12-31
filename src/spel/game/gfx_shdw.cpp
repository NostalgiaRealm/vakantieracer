// The shadows of the cars. Original file: RED\Game\prog\gfx_shdw.cpp. The first two functions lie
// between gfx_radr.cpp and it, so that they belong here is a guess. The names are ours.
//
// FatalError gets the path and the line of the original source, so they are written out here. The
// parentheses around the calls of GetTriangleHeight give the order of instructions of the original.
#include "../engine/d3dev.h"
#include "../engine/ifc_main.h"
#include "../engine/math3d.h"
#include "../engine/mesh.h"
#include "../engine/mesh_list.h"
#include "../engine/obj_main.h"
#include "../engine/object.h"
#include "../engine/rd_main.h"
#include "../engine/triangle.h"
#include "../engine/waypoint.h"
#include "car_trailer.h"
#include "planes.h"
#include "plr_car.h"
#include "polygon.h"
#include "settings.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\gfx_shdw.cpp"

// The chunks that a shadow lies on.
// GLOBAL: SPEL 0x0051f498
int g_lastShadowChunk;

// GLOBAL: SPEL 0x0051f4a0
int g_shadowChunks[10]; // those that were drawn already, or -1

// GLOBAL: SPEL 0x0051f4d4
int g_firstShadowChunk;

// GLOBAL: SPEL 0x004f9804
float g_unk0x004f9804 = 8.0f; // added to the height of the corners in DrawPlayerShadow

void SetUnk0x00565224(void (*function)(int object)); // 0x00476b80

// FUNCTION: SPEL 0x0042fcf0
Vector3 TransformVector(const Vector3& vector, const D3DMATRIX& matrix)
{
    Vector3 result;
    int i;
    for (i = 0; i < 3; i++)
    {
        result[i] = 0.0f;
        for (int j = 0; j < 3; j++)
            result[i] += vector[j] * matrix(j, i);
    }
    for (i = 0; i < 3; i++)
        result[i] += matrix(3, i);
    return result;
}

// The shadow lies a little above the road.
inline void SetCorner(Vector3& corner, const D3DLVERTEX& vertex)
{
    corner.x = vertex.x;
    corner.y = vertex.y;
    corner.z = vertex.z;
    corner.y += 0.4f;
}

// Draws the part of one chunk that lies between the planes. The place says which chunk: 2 the given
// one, 0 the one after the last and 1 the one before the first; the game only uses 2. Returns false
// when the chunk was drawn already.
// FUNCTION: SPEL 0x0042fd80
bool DrawShadowPolygon(int place, int chunk, CPlanes* planes, unsigned int* color, bool isFirst)
{
    Triangle triangle;
    CPolygon source;
    CPolygon result;
    int i;
    Vector3 corner;

    if (place != 2)
    {
        switch (place)
        {
        case 0:
            chunk = WrapChunk(g_lastShadowChunk + 1);
            break;
        case 1:
            chunk = WrapChunk(g_firstShadowChunk - 1);
            break;
        }
    }
    else
    {
        if (isFirst)
        {
            g_shadowChunks[0] = chunk;
            g_firstShadowChunk = chunk;
            g_lastShadowChunk = chunk;
            for (i = 1; i < 10; i++)
                g_shadowChunks[i] = -1;
        }
        else
        {
            for (i = 0; i < 10; i++)
            {
                if (g_shadowChunks[i] == -1)
                {
                    g_shadowChunks[i] = chunk;
                    break;
                }
                if (g_shadowChunks[i] == chunk)
                    return false;
            }
            if (chunk < g_firstShadowChunk)
                g_firstShadowChunk = chunk;
            else if (chunk > g_lastShadowChunk)
                g_lastShadowChunk = chunk;
        }
    }

    source.Create(20);
    result.Create(20);
    int roads = g_chunks[chunk].GetTriangleCount(0);
    int lands = g_chunks[chunk].GetTriangleCount(1);
    int extras = g_chunks[chunk].GetTriangleCount(2);
    for (i = 0; i < roads; i++)
    {
        if (g_chunks[chunk].GetTriangle(i, 0, &triangle) && triangle.m_normal.y > -0.2f)
        {
            source.Clear();
            result.Clear();
            SetCorner(corner, triangle.m_vertices[0]);
            source.Add(corner);
            SetCorner(corner, triangle.m_vertices[1]);
            source.Add(corner);
            SetCorner(corner, triangle.m_vertices[2]);
            source.Add(corner);
            int error = planes->Clip(source, result);
            if (error < 0)
                Log("DrawShadowPolygon.ClipVolume1 error %d:\n", error);
            result.Draw(*color);
        }
    }
    for (i = 0; i < lands; i++)
    {
        if (g_chunks[chunk].GetTriangle(i, 1, &triangle) && triangle.m_normal.y > -0.2f)
        {
            source.Clear();
            result.Clear();
            SetCorner(corner, triangle.m_vertices[0]);
            source.Add(corner);
            SetCorner(corner, triangle.m_vertices[1]);
            source.Add(corner);
            SetCorner(corner, triangle.m_vertices[2]);
            source.Add(corner);
            int error = planes->Clip(source, result);
            if (error < 0)
                Log("DrawShadowPolygon.ClipVolume2 error %d:\n", error);
            result.Draw(*color);
        }
    }
    for (i = 0; i < extras; i++)
    {
        if (g_chunks[chunk].GetTriangle(i, 2, &triangle) && triangle.m_normal.y > -0.2f)
        {
            source.Clear();
            result.Clear();
            SetCorner(corner, triangle.m_vertices[0]);
            source.Add(corner);
            SetCorner(corner, triangle.m_vertices[1]);
            source.Add(corner);
            SetCorner(corner, triangle.m_vertices[2]);
            source.Add(corner);
            int error = planes->Clip(source, result);
            if (error < 0)
                Log("DrawShadowPolygon.ClipVolume3 error %d:\n", error);
            result.Draw(*color);
        }
    }
    return true;
}

void DrawPlayerShadow(int object);
void DrawCarShadow(int object);

// The variable gives the order of instructions of the original.
inline void RaiseCorner(Vector3& corner)
{
    float height = corner.y;
    corner.y = height + g_unk0x004f9804;
}

// The car of the player and its trailer have a shadow of their own.
// FUNCTION: SPEL 0x00430390
void DrawShadow(int object)
{
    if (!g_unk0x0054cbc2)
        DrawCarShadow(object);
    else if (object == g_playerObject
             || (object == g_objects[g_playerObject].m_unk0x40 && FindTrailer(object) != -1))
        DrawPlayerShadow(object);
    else
        DrawCarShadow(object);
}

// Lays the bottom of the mesh on the road below it, as a dark shape. Does not match yet, only because the
// comparison does not know the variable light and the function that atexit gets for it.
// FUNCTION: SPEL 0x004303f0
void DrawPlayerShadow(int object)
{
    int mesh = g_objects[object].GetMesh();
    static Vector3 light = Vector3(0.0f, 100000.0f, 0.0f); // 0x0051f4c8
    CPlanes planes;
    CPolygon polygon;

    float& angle = g_objectTypes[g_objects[object].m_type].m_angle;
    if (angle >= 4096.0f)
        angle -= 4096.0f;
    else if (angle < 0.0f)
        angle += 4096.0f;

    Vector3 a, b, c, d;
    Vector3 first = g_meshes[mesh].m_bounds.m_corners[0];
    Vector3 second = g_meshes[mesh].m_bounds.m_corners[1];
    Vector3 third = g_meshes[mesh].m_bounds.m_corners[5];
    Vector3 fourth = g_meshes[mesh].m_bounds.m_corners[4];
    D3DMATRIX matrix = g_objectTypes[g_objects[object].m_type].m_matrix;
    a = TransformVector(first, matrix);
    b = TransformVector(second, matrix);
    c = TransformVector(third, matrix);
    d = TransformVector(fourth, matrix);

    int index;
    int kind;
    int triangle;
    int chunkA = g_road.FindChunk(g_objects[object].m_chunk, a);
    g_chunks[chunkA].FindTriangle(a, &index, &kind, &triangle);
    a.y = (g_chunks[chunkA].GetTriangleHeight(a, kind, triangle));
    int chunkB = g_road.FindChunk(g_objects[object].m_chunk, b);
    g_chunks[chunkB].FindTriangle(b, &index, &kind, &triangle);
    b.y = (g_chunks[chunkB].GetTriangleHeight(b, kind, triangle));
    int chunkC = g_road.FindChunk(g_objects[object].m_chunk, c);
    g_chunks[chunkC].FindTriangle(c, &index, &kind, &triangle);
    c.y = (g_chunks[chunkC].GetTriangleHeight(c, kind, triangle));
    int chunkD = g_road.FindChunk(g_objects[object].m_chunk, d);
    g_chunks[chunkD].FindTriangle(d, &index, &kind, &triangle);
    d.y = (g_chunks[chunkD].GetTriangleHeight(d, kind, triangle));

    g_d3dDevice.SetWorld(g_identityMatrix);
    polygon.Create(8);
    RaiseCorner(a);
    RaiseCorner(b);
    RaiseCorner(c);
    RaiseCorner(d);
    polygon.Add(a);
    polygon.Add(b);
    polygon.Add(c);
    polygon.Add(d);
    planes.Create(6);
    int error = planes.Set(light, polygon);
    if (error < 0)
        Log("draw_object_shadow.beam.CreateVolume error %d\n", error);

    if (g_alphaBlending)
    {
        GetDevice()->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, 1);
        GetDevice()->SetRenderState(D3DRENDERSTATE_SRCBLEND, g_blends[1].m_source);
        GetDevice()->SetRenderState(D3DRENDERSTATE_DESTBLEND, g_blends[1].m_destination);
    }
    error = GetDevice()->SetRenderState(D3DRENDERSTATE_ZBIAS, 1);
    if (error)
        FatalError(" %s(%d) : *ZBUFFER* error setting render state <%s>\n", SOURCE, 495, GetDirect3DError(error));

    unsigned int color = 0x80000000;
    DrawShadowPolygon(2, chunkA, &planes, &color, true);
    DrawShadowPolygon(2, chunkB, &planes, &color, false);
    DrawShadowPolygon(2, chunkC, &planes, &color, false);
    DrawShadowPolygon(2, chunkD, &planes, &color, false);

    error = GetDevice()->SetRenderState(D3DRENDERSTATE_ZBIAS, 0);
    if (error)
        FatalError(" %s(%d) : *ZBUFFER* error setting render state <%s>\n", SOURCE, 521, GetDirect3DError(error));
    if (g_alphaBlending)
        GetDevice()->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, 0);
}

// The shadow is a square mesh of its own, with its corners on the road and its color a grey of the
// color of the object.
// FUNCTION: SPEL 0x00430bb0
void DrawCarShadow(int object)
{
    int mesh = g_objects[object].GetMesh();
    CPlanes planes;
    CPolygon polygon;

    if (ChunkDistance(g_objects[g_playerObject].m_chunk, g_objects[object].m_chunk) <= 5)
    {
        int shadow = g_objects[object].m_unk0x3c;
        int shadowMesh =
            g_meshItems[g_meshLists[g_objectTypes[shadow].m_list].m_items[g_objectTypes[shadow].m_index]].m_mesh;
        if (g_meshes[shadowMesh].m_vertexCount != 4)
            FatalError("%s[%d] : Object (%d) has a shadow mesh (%d) that's not square\n", SOURCE, 565, object,
                       shadowMesh);

        unsigned int color = g_objects[object].m_color;
        unsigned int grey = (RGBA_GETRED(color) + RGBA_GETGREEN(color) + RGBA_GETBLUE(color)) / 3;
        color = RGBA_MAKE(grey, grey, grey, grey);
        g_meshes[shadowMesh].m_vertices[0].color = color;
        g_meshes[shadowMesh].m_vertices[1].color = color;
        g_meshes[shadowMesh].m_vertices[2].color = color;
        g_meshes[shadowMesh].m_vertices[3].color = color;

        Vector3 first = g_meshes[mesh].m_bounds.m_corners[5];
        Vector3 second = g_meshes[mesh].m_bounds.m_corners[4];
        Vector3 third = g_meshes[mesh].m_bounds.m_corners[0];
        Vector3 fourth = g_meshes[mesh].m_bounds.m_corners[1];
        D3DMATRIX matrix = g_objectTypes[g_objects[object].m_type].m_matrix;
        Vector3 a = TransformVector(first, matrix);
        Vector3 b = TransformVector(second, matrix);
        Vector3 c = TransformVector(third, matrix);
        Vector3 d = TransformVector(fourth, matrix);

        int chunk;
        int index;
        int kind;
        int triangle;
        chunk = g_road.FindChunk(g_objects[object].m_chunk, a);
        FindGroundTriangle(&chunk, 2, a, &index, &kind, &triangle);
        a.y = (g_chunks[chunk].GetTriangleHeight(a, kind, triangle));
        a.y += 1.0f;
        chunk = g_road.FindChunk(g_objects[object].m_chunk, b);
        FindGroundTriangle(&chunk, 2, b, &index, &kind, &triangle);
        b.y = (g_chunks[chunk].GetTriangleHeight(b, kind, triangle));
        b.y += 1.0f;
        chunk = g_road.FindChunk(g_objects[object].m_chunk, c);
        FindGroundTriangle(&chunk, 2, c, &index, &kind, &triangle);
        c.y = (g_chunks[chunk].GetTriangleHeight(c, kind, triangle));
        c.y += 1.0f;
        chunk = g_road.FindChunk(g_objects[object].m_chunk, d);
        FindGroundTriangle(&chunk, 2, d, &index, &kind, &triangle);
        d.y = (g_chunks[chunk].GetTriangleHeight(d, kind, triangle));
        d.y += 1.0f;

        g_meshes[shadowMesh].m_vertices[0].x = a.x;
        g_meshes[shadowMesh].m_vertices[0].y = a.y;
        g_meshes[shadowMesh].m_vertices[0].z = a.z;
        g_meshes[shadowMesh].m_vertices[1].x = b.x;
        g_meshes[shadowMesh].m_vertices[1].y = b.y;
        g_meshes[shadowMesh].m_vertices[1].z = b.z;
        g_meshes[shadowMesh].m_vertices[2].x = c.x;
        g_meshes[shadowMesh].m_vertices[2].y = c.y;
        g_meshes[shadowMesh].m_vertices[2].z = c.z;
        g_meshes[shadowMesh].m_vertices[3].x = d.x;
        g_meshes[shadowMesh].m_vertices[3].y = d.y;
        g_meshes[shadowMesh].m_vertices[3].z = d.z;

        g_objectTypes[shadow].m_matrix = g_identityMatrix;
        if (g_alphaBlending && g_unk0x0054cbc2)
            g_objectTypes[shadow].m_shadeMode = 1;
        else
            g_objectTypes[shadow].m_shadeMode = 0;
        if (g_alphaBlending)
        {
            GetDevice()->SetRenderState(D3DRENDERSTATE_SRCBLEND, g_blends[g_objectTypes[shadow].m_shadeMode].m_source);
            GetDevice()->SetRenderState(D3DRENDERSTATE_DESTBLEND,
                                        g_blends[g_objectTypes[shadow].m_shadeMode].m_destination);
        }
        int error = GetDevice()->SetRenderState(D3DRENDERSTATE_ZBIAS, 1);
        if (error)
            FatalError(" %s(%d) : *ZBUFFER* error setting render state <%s>\n", SOURCE, 642, GetDirect3DError(error));
        g_objectTypes[shadow].Draw();
        error = GetDevice()->SetRenderState(D3DRENDERSTATE_ZBIAS, 0);
        if (error)
            FatalError(" %s(%d) : *ZBUFFER* error setting render state <%s>\n", SOURCE, 649, GetDirect3DError(error));
    }
}

// FUNCTION: SPEL 0x00431340
void InitShadows()
{
    SetUnk0x00565224(DrawShadow);
}
