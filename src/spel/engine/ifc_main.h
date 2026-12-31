// The interface between the game and the engine. Defined in ifc_main.cpp; the names are ours.
#ifndef IFC_MAIN_H
#define IFC_MAIN_H

#include "vector.h"

const int MOVING_OBJECT_COUNT = 500;

struct MovingObject
{
    int m_isUsed;
    int m_object;
};

extern MovingObject g_movingObjects[MOVING_OBJECT_COUNT]; // 0x00563dd8

extern float g_addedRed;   // 0x00565220
extern float g_addedGreen; // 0x00565a28
extern float g_addedBlue;  // 0x00565a2c

extern int g_unk0x00565a30;
extern int g_enginePlayer; // 0x00565a38

void ShowError(int unknown, const char* format, ...);
void SetEngine(int objectCount, int material1, int material2, int material3, int material4);
void SetPlayerObject(int object);
void SetRoadUnk0x9a(int value);
void LoadStage(const char* name);
void CallUnk0x00565224(int object);
int (*GetStaticHandler(int index))(int object);
int (*GetStaticCollisionHandler(int index))(int object);
void SetTrigger(int index, void (*trigger)(int object));
void UpdateChunk(int object);
void HandleObject(int object);
int GetLaneWaypoint(int chunk, int lane, int side);
Vector3 GetLanePosition(int chunk, int lane, int side);
void AlignWithRoad(int object, int chunk, int direction);
void AddToWaypoint(int object, int unused);
void RemoveFromWaypoint(int object);
void AddMovingObject(int object);
int WrapChunk(int chunk);
int ChunkDistance(int a, int b);

#endif
