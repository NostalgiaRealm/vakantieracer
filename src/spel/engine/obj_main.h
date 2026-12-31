// The functions of obj_main.cpp for the objects of object.h, and the list of the ones that one can see
// through. The names are ours.
#ifndef OBJ_MAIN_H
#define OBJ_MAIN_H

#include <string.h>

#include "vector.h"

const int ALPHA_OBJECT_COUNT = 200;

struct Blend
{
    int m_source;
    int m_destination;
};

extern Blend g_blends[4]; // 0x00506fd8

// The objects that are drawn after the others, because one can see through them.
class AlphaObjects
{
public:
    AlphaObjects()
    {
        memset(m_types, 0, sizeof(m_types));
        m_count = 0;
    }
    ~AlphaObjects() {}

    void Add(int type);
    void Draw();

    int m_types[ALPHA_OBJECT_COUNT];
    int m_count;
};

extern AlphaObjects g_alphaObjects; // 0x00563a58

int CreateObjectFromList(Vector3 position, Vector3 angle, int list, int item, int (*unk0x68)(int), int (*unk0x70)(int),
                         int state, int sample);
int CreateObject(Vector3 position, Vector3 angle, int mesh, int texture, int (*unk0x68)(int), int (*unk0x70)(int),
                 int state, int sample);
void DeleteObjects();
void DeleteObject(int index);
void AddSubObject(int object, int list, int item, Vector3 position, Vector3 angle);
void AddSubObjectMesh(int object, int mesh, int texture, Vector3 position, Vector3 angle);
void FreeSubObjects(int object);
void HandleObjects(int chunk, int range, int unused);
void DrawObjects(int chunk, int range, int unused1, int unused2);
int GetTriangleCount();
int GetIndexCount();
void StepObjects(int chunk, int range, int player);

#endif
