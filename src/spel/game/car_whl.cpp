// The wheels, the lights and the window of the cars, which are sub-objects of them. Original file:
// RED\Game\prog\car_whl.CPP. The first functions lie between car_twk.cpp and it, so for these the
// file is a guess. The names are ours.
#include <iostream>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../dxdraw/inifile.h"
#include "../dxdraw/initlib.h"
#include "../engine/animsys.h"
#include "../engine/camera.h"
#include "../engine/d3dev.h"
#include "../engine/d3dutils.h"
#include "../engine/math3d.h"
#include "../engine/mesh.h"
#include "../engine/mesh_list.h"
#include "../engine/obj_main.h"
#include "../engine/object.h"
#include "../engine/rd_main.h"
#include "../engine/timing.h"
#include "../engine/waypoint.h"
#include "car_whl.h"
#include "cm_main.h"
#include "gm_config.h"
#include "plr_car.h"
#include "settings.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\car_whl.CPP"

// A sub-object of the object that the function handles.
#define SUB_OBJECT(index) g_objectTypes[g_objects[object].GetSubObject(index)]

// The meshes in the list of a car. The first is the car itself.
enum CarMesh
{
    CAR_WHEEL = 1,
    CAR_WINDOW,
    CAR_FRONT_LIGHT,
    CAR_REAR_LIGHT,
};

// GLOBAL: SPEL 0x00519c45
// _Ios_init

// GLOBAL: SPEL 0x00519c44
// _Wios_init

// Written here, never read.
// GLOBAL: SPEL 0x00519c48
int g_unk0x00519c48;

// GLOBAL: SPEL 0x00519c4c
int g_drawWaypoints;

void SetLog(int target, int enabled); // 0x00491450
void AddWheels(int type, int object);
void TurnSteeredWheels(int object);
void TurnWheels(int object);
void HandleLights(int object, int isBraking);
void AddWindow(int type, int object);
void HandleWindow(int object);
void InitWaypointDrawing();
void DrawChunkWaypoints(int chunk);

// These two are functions, because their callers get other code without them.
inline void SetRoll(int type, float roll)
{
    g_objectTypes[type].m_roll = roll;
}

// The steering wheel gives a percentage of 30 degrees.
inline void Steer(int type)
{
    float percent = (g_sineScale * 0.083333336f) * -0.01f;
    g_objectTypes[type].m_angle = percent * g_steer;
}

inline int GetWindowMesh(ObjectType& type)
{
    int mesh;
    switch (type.m_kind)
    {
    case 1:
        mesh = type.m_mesh;
        break;
    case 2:
        mesh = g_meshItems[g_meshLists[type.m_list].m_items[CAR_WINDOW]].m_mesh;
        break;
    default:
        mesh = type.m_mesh;
    }
    return mesh;
}

// FUNCTION: SPEL 0x00422df0
void InitWheels(int type, int object)
{
    AddWheels(type, object);
    AddCarLights(type, object);
    AddWindow(type, object);
}

// FUNCTION: SPEL 0x00422e20
void HandleSteeredWheels(int object, int isBraking)
{
    TurnSteeredWheels(object);
    HandleLights(object, isBraking);
    HandleWindow(object);
}

// FUNCTION: SPEL 0x00422e50
void HandleWheels(int object, int isBraking)
{
    TurnWheels(object);
    HandleLights(object, isBraking);
    HandleWindow(object);
}

// FUNCTION: SPEL 0x00422e80
void ReadFloatArgument(int index, float* value)
{
    char text[200];

    get_ini_argument_string(index, text, 199);
    sscanf(text, "%f", value);
}

// FUNCTION: SPEL 0x00422ec0
void ReadWheelPositions(int type, Vector3* front, Vector3* rear)
{
    char key[32];
    char text[200];

    set_ini_filename(g_configFiles.Find("Car Configurations")->c_str());
    sprintf(key, "%d", type);
    read_ini_string_setting("WHEEL_POSITIONS", key, text, 199);
    if (strlen(text) == 0)
        FatalError("(%s) %s(%d) : No valid ini settings for cartype %d",
                   g_configFiles.Find("Car Configurations")->c_str(), SOURCE, 124, type);
    if (get_ini_arguments_online(text, 0) != 6)
        FatalError("(%s) %s(%d) : Not the right number of args (wheels or lights) for cartype %d",
                   g_configFiles.Find("Car Configurations")->c_str(), SOURCE, 135, type);
    ReadFloatArgument(0, &front->x);
    ReadFloatArgument(1, &front->y);
    ReadFloatArgument(2, &front->z);
    ReadFloatArgument(3, &rear->x);
    ReadFloatArgument(4, &rear->y);
    ReadFloatArgument(5, &rear->z);
}

// FUNCTION: SPEL 0x00423000
void ReadLightPositions(int type, Vector3* front, Vector3* rear)
{
    char key[32];
    char text[200];

    set_ini_filename(g_configFiles.Find("Car Configurations")->c_str());
    sprintf(key, "%d", type);
    read_ini_string_setting("LIGHT_POSITIONS", key, text, 199);
    if (strlen(text) == 0)
        FatalError("(%s) %s(%d) : No valid ini settings for cartype %d",
                   g_configFiles.Find("Car Configurations")->c_str(), SOURCE, 164, type);
    if (get_ini_arguments_online(text, 0) != 6)
        FatalError("(%s) %s(%d) : Not the right number of wheel-args for cartype %d",
                   g_configFiles.Find("Car Configurations")->c_str(), SOURCE, 175, type);
    ReadFloatArgument(0, &front->x);
    ReadFloatArgument(1, &front->y);
    ReadFloatArgument(2, &front->z);
    ReadFloatArgument(3, &rear->x);
    ReadFloatArgument(4, &rear->y);
    ReadFloatArgument(5, &rear->z);
}

// FUNCTION: SPEL 0x00423140
void AddWheels(int type, int object)
{
    if (type < 0)
        FatalError("%s[%d] : Illegal car type (%d) \n", SOURCE, 192, type);
    int body = g_objects[object].m_type;
    if (g_meshLists[g_objectTypes[body].m_list].m_count < 2)
        FatalError("%s[%d] : car type (%d) doesn't have wheels \n", SOURCE, 198, type);
    Vector3 front, rear;
    ReadWheelPositions(type, &front, &rear);
    Vector3 frontLeft, frontRight, rearLeft, rearRight;
    frontLeft.x = -front.x;
    frontLeft.y = front.y;
    frontLeft.z = front.z;
    frontRight = front;
    rearLeft.x = -rear.x;
    rearLeft.y = rear.y;
    rearLeft.z = rear.z;
    rearRight = rear;
    AddSubObject(object, g_objectTypes[body].m_list, CAR_WHEEL, frontLeft, Vector3(0.0f, 0.0f, 0.0f));
    AddSubObject(object, g_objectTypes[body].m_list, CAR_WHEEL, frontRight, Vector3(0.0f, 0.0f, 0.0f));
    AddSubObject(object, g_objectTypes[body].m_list, CAR_WHEEL, rearLeft, Vector3(0.0f, 0.0f, 0.0f));
    AddSubObject(object, g_objectTypes[body].m_list, CAR_WHEEL, rearRight, Vector3(0.0f, 0.0f, 0.0f));
    SUB_OBJECT(0).UpdateMatrix();
    SUB_OBJECT(1).UpdateMatrix();
    SUB_OBJECT(2).UpdateMatrix();
    SUB_OBJECT(3).UpdateMatrix();
    InitWaypointDrawing();
}

// The wheels of the player's car or a trailer: they roll with the speed, and the first two turn with the
// steering wheel, at most 30 degrees. It asks for the height of the road under each wheel, but does not use it.
// The parentheses give the order of the original.
// FUNCTION: SPEL 0x00423440
void TurnSteeredWheels(int object)
{
    int index;
    int kind;
    int triangle;
    if (g_objects[object].m_subObjectCount < 4)
        FatalError("%s[%d] : object (%d) doesn't have wheel subobjects\n", SOURCE, 243, object);
    int mesh = g_meshItems[g_meshLists[SUB_OBJECT(0).m_list].m_items[CAR_WHEEL]].m_mesh;
    float radius = ((float)fabs(g_meshes[mesh].m_bounds.m_corners[0].y));
    float turn = (g_sineScale / (radius * 2.0f) * g_timing.GetUnk0x0c()) * g_objects[object].m_speed;
    SUB_OBJECT(0).GetAngles().x -= turn;
    SUB_OBJECT(1).GetAngles().x -= turn;
    SUB_OBJECT(2).GetAngles().x -= turn;
    SUB_OBJECT(3).GetAngles().x -= turn;
    Steer(g_objects[object].GetSubObject(0));
    Steer(g_objects[object].GetSubObject(1));
    int body = g_objects[object].m_type;
    for (int i = 0; i < 4; i++)
    {
        Vector3 position = SUB_OBJECT(i).m_position;
        position.y = 0.0f;
        position = RotateVector(position, g_objectTypes[body].m_matrix);
        position += g_objectTypes[g_objects[object].m_type].m_position;
        int chunk = g_road.FindChunk(g_objects[object].m_chunk, position);
        g_chunks[chunk].FindTriangle(position, &index, &kind, &triangle);
        g_chunks[chunk].GetTriangleHeight(position, kind, triangle);
        SUB_OBJECT(i).UpdateMatrix();
    }
}

// The comparison needs this stub: without it the calls look the same.
// STUB: SPEL 0x004237b0
void TurnWheels(int object)
{
}

// FUNCTION: SPEL 0x00423a90
void AddCarLights(int type, int object)
{
    if (type < 0)
        FatalError("%s[%d] : Illegal car type (%d) \n", SOURCE, 355, type);
    int body = g_objects[object].m_type;
    if (g_meshLists[g_objectTypes[body].m_list].m_count < 4)
        FatalError("%s[%d] : car type (%d) doesn't have front lights \n", SOURCE, 361, type);
    if (g_meshLists[g_objectTypes[body].m_list].m_count < 5)
        FatalError("%s[%d] : car type (%d) doesn't have rear lights \n", SOURCE, 364, type);
    Vector3 front, rear;
    ReadLightPositions(type, &front, &rear);
    Vector3 frontLeft, frontRight, rearLeft, rearRight;
    frontLeft.x = -front.x;
    frontLeft.y = front.y;
    frontLeft.z = front.z;
    frontRight = front;
    rearLeft.x = -rear.x;
    rearLeft.y = rear.y;
    rearLeft.z = rear.z;
    rearRight = rear;
    AddSubObject(object, g_objectTypes[body].m_list, CAR_FRONT_LIGHT, frontLeft,
                 Vector3(0.0f, g_sineScale * 0.5f, 0.0f));
    if (g_alphaBlending)
        SUB_OBJECT(g_objects[object].m_subObjectCount - 1).m_shadeMode = 2;
    AddSubObject(object, g_objectTypes[body].m_list, CAR_FRONT_LIGHT, frontRight,
                 Vector3(0.0f, g_sineScale * 0.5f, 0.0f));
    if (g_alphaBlending)
        SUB_OBJECT(g_objects[object].m_subObjectCount - 1).m_shadeMode = 2;
    AddSubObject(object, g_objectTypes[body].m_list, CAR_REAR_LIGHT, rearLeft, Vector3(0.0f, 0.0f, 0.0f));
    if (g_alphaBlending)
        SUB_OBJECT(g_objects[object].m_subObjectCount - 1).m_shadeMode = 2;
    AddSubObject(object, g_objectTypes[body].m_list, CAR_REAR_LIGHT, rearRight, Vector3(0.0f, 0.0f, 0.0f));
    if (g_alphaBlending)
        SUB_OBJECT(g_objects[object].m_subObjectCount - 1).m_shadeMode = 2;
}

// The lights of a car without wheels: the first two are at the front. They grow with how much the
// camera looks into them.
// FUNCTION: SPEL 0x00423e10
void HandleTrafficLights(int object, int isBraking)
{
    D3DMATRIX matrix = g_objectTypes[g_objects[object].m_type].m_matrix;
    D3DMATRIX camera = g_cameras[g_raceCameras.m_numbers[g_cameraKind]].m_matrix;
    Vector3 look = GetAxisZ(camera);
    Vector3 axis = GetAxisZ(matrix);
    if (g_objects[object].m_subObjectCount < 4)
        FatalError("%s[%d] : object (%d) doesn't have lights subobjects\n", SOURCE, 421, object);
    for (int i = 0; i < 4; i++)
    {
        if (i == 2)
            axis = -axis;
        float size = DotProduct(look, axis);
        if (size > 0.0f)
            size = 0.0f;
        size = ((float)fabs(size) - 0.6f) * 3.5f;
        if (size < 0.0f)
            size = 0.0f;
        SetRoll(g_objects[object].GetSubObject(i), size * 1500.0f);
        SUB_OBJECT(i).m_scale = Vector3(size);
        SUB_OBJECT(i).UpdateMatrix();
    }
    if (isBraking)
    {
        g_alphaObjects.Add(g_objects[object].GetSubObject(2));
        g_alphaObjects.Add(g_objects[object].GetSubObject(3));
    }
    if (!g_alphaBlending || !g_unk0x0054cbc2)
    {
        SUB_OBJECT(0).m_isVisible = 0;
        SUB_OBJECT(1).m_isVisible = 0;
        SUB_OBJECT(2).m_isVisible = 0;
        SUB_OBJECT(3).m_isVisible = 0;
    }
}

// The same for a car that has its four wheels first.
// FUNCTION: SPEL 0x00424120
void HandleLights(int object, int isBraking)
{
    D3DMATRIX matrix = g_objectTypes[g_objects[object].m_type].m_matrix;
    D3DMATRIX camera = g_cameras[g_raceCameras.m_numbers[g_cameraKind]].m_matrix;
    Vector3 look = GetAxisZ(camera);
    Vector3 axis = GetAxisZ(matrix);
    if (g_objects[object].m_subObjectCount < 8)
        FatalError("%s[%d] : object (%d) doesn't have lights subobjects\n", SOURCE, 467, object);
    for (int i = 4; i < 8; i++)
    {
        if (i == 6)
            axis = -axis;
        float size = DotProduct(look, axis);
        if (size > 0.0f)
            size = 0.0f;
        size = ((float)fabs(size) - 0.6f) * 3.5f;
        if (size < 0.0f)
            size = 0.0f;
        SetRoll(g_objects[object].GetSubObject(i), size * 1500.0f);
        SUB_OBJECT(i).m_scale = Vector3(size);
        SUB_OBJECT(i).UpdateMatrix();
    }
    if (isBraking)
    {
        g_alphaObjects.Add(g_objects[object].GetSubObject(6));
        g_alphaObjects.Add(g_objects[object].GetSubObject(7));
    }
    if (!g_alphaBlending || !g_unk0x0054cbc2)
    {
        SUB_OBJECT(4).m_isVisible = 0;
        SUB_OBJECT(5).m_isVisible = 0;
        SUB_OBJECT(6).m_isVisible = 0;
        SUB_OBJECT(7).m_isVisible = 0;
    }
}

// FUNCTION: SPEL 0x00424440
void AddCopLights(int object)
{
    Vector3 left(-3.2f, 15.0f, -2.8f);
    Vector3 right(3.2f, 15.0f, -2.8f);
    int angle = rand() % 1024 + 1024;
    AddSubObject(object, g_animSystem.Find("COPLIGHTS"), 0, left, Vector3(0.0f, 0.0f, 0.0f));
    if (g_alphaBlending)
        SUB_OBJECT(g_objects[object].m_subObjectCount - 1).m_shadeMode = 2;
    int type = g_objects[object].GetSubObject(g_objects[object].m_subObjectCount - 1);
    g_objectTypes[type].m_angle = angle + g_sineCount / 2;
    AddSubObject(object, g_animSystem.Find("COPLIGHTS"), 1, right, Vector3(0.0f, 0.0f, 0.0f));
    if (g_alphaBlending)
        SUB_OBJECT(g_objects[object].m_subObjectCount - 1).m_shadeMode = 2;
    type = g_objects[object].GetSubObject(g_objects[object].m_subObjectCount - 1);
    g_objectTypes[type].m_angle = angle;
}

// They turn round, and grow with how much the camera looks along them.
// FUNCTION: SPEL 0x00424660
void HandleCopLights(int object, int isOn)
{
    D3DMATRIX matrix = g_objectTypes[g_objects[object].m_type].m_matrix;
    D3DMATRIX camera = g_cameras[g_raceCameras.m_numbers[g_cameraKind]].m_matrix;
    Vector3 look = GetAxisZ(camera);
    if (g_objects[object].m_subObjectCount < 2)
        FatalError("%s[%d] : object (%d) doesn't have lights subobjects\n", SOURCE, 541, object);
    for (int i = 0; i < 2; i++)
    {
        int type = g_objects[object].GetSubObject(i);
        SUB_OBJECT(i).GetAngles().y += (int)(g_timing.GetUnk0x0c() * 6000.0f);
        g_objectTypes[type].m_scale = Vector3(1.0f);
        g_objectTypes[type].UpdateMatrix();
        D3DMATRIX turned = MultiplyMatrices(matrix, g_objectTypes[type].m_matrix);
        Vector3 axis = GetAxisZ(turned);
        float size = ((float)fabs(DotProduct(look, axis)) - 0.6f) * 12.0f;
        if (size < 0.0f)
            size = 0.0f;
        g_objectTypes[type].m_scale = Vector3(size);
        g_objectTypes[type].UpdateMatrix();
    }
    SUB_OBJECT(0).m_isVisible = isOn;
    SUB_OBJECT(1).m_isVisible = isOn;
    if (!g_alphaBlending || !g_unk0x0054cbc2)
    {
        SUB_OBJECT(0).m_isVisible = 0;
        SUB_OBJECT(1).m_isVisible = 0;
    }
}

// The picture on the window is stretched so that it fills it once.
// FUNCTION: SPEL 0x00424970
void AddWindow(int type, int object)
{
    int body = g_objects[object].m_type;
    int mesh = g_meshItems[g_meshLists[g_objectTypes[body].m_list].m_items[CAR_WINDOW]].m_mesh;
    MeshList& reflect = g_meshLists[g_animSystem.Find("CAR_REFLECT")];
    int texture = g_meshItems[reflect.m_items[0]].m_texture;
    float right = 0.0f;
    float bottom = 0.0f;
    if (g_meshLists[g_objectTypes[body].m_list].m_count < 3)
        FatalError("%s[%d] : car type (%d) doesn't have a window \n", SOURCE, 596, type);
    AddSubObjectMesh(object, mesh, texture, Vector3(0.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, 0.0f));
    if (g_alphaBlending)
        SUB_OBJECT(g_objects[object].m_subObjectCount - 1).m_shadeMode = 1;
    // Without use, also in the original.
    SUB_OBJECT(g_objects[object].m_subObjectCount - 1);
    for (int i = 0; i < g_meshes[mesh].m_vertexCount; i++)
    {
        if (g_meshes[mesh].m_vertices[i].tu > right)
            right = g_meshes[mesh].m_vertices[i].tu;
        if (g_meshes[mesh].m_vertices[i].tv > bottom)
            bottom = g_meshes[mesh].m_vertices[i].tv;
    }
    if (right == 0.0f)
        right = 1.0f;
    if (bottom == 0.0f)
        bottom = 1.0f;
    for (i = 0; i < g_meshes[mesh].m_vertexCount; i++)
    {
        g_meshes[mesh].m_vertices[i].tu *= 1.0f / right;
        g_meshes[mesh].m_vertices[i].tv *= 1.0f / bottom;
    }
}

// Moves the reflection over the window with the place and the direction of the car. The two meshes
// are always the same here, so it is done for the player's car only.
// FUNCTION: SPEL 0x00424be0
void HandleWindow(int object)
{
    if (g_objects[object].m_subObjectCount < 9)
        FatalError("%s[%d] : object (%d) doesn't have window subobject\n", SOURCE, 630, object);
    int type = g_objects[object].GetSubObject(8);
    int mesh = GetWindowMesh(g_objectTypes[type]);
    int other = GetWindowMesh(SUB_OBJECT(8));
    D3DMATRIX matrix = g_objectTypes[g_objects[object].m_type].m_matrix;
    Vector3 position = g_objectTypes[g_objects[object].m_type].m_position;
    if (object == g_playerObject || mesh != other)
    {
        for (int i = 0; i < g_meshes[mesh].m_vertexCount; i++)
        {
            Vector3 corner(g_meshes[mesh].m_vertices[i].x, g_meshes[mesh].m_vertices[i].y,
                           g_meshes[mesh].m_vertices[i].z);
            corner = RotateVector(corner, matrix);
            Vector3 part;
            part.x = corner.x / g_meshes[mesh].m_bounds.m_corners[6].x;
            part.z = corner.z / g_meshes[mesh].m_bounds.m_corners[6].z;
            g_meshes[mesh].m_vertices[i].tu = ((part.x + 1.0f) * 0.5f) + position.x * 0.00013333333f;
            g_meshes[mesh].m_vertices[i].tv = ((part.z + 1.0f) * 0.5f) + position.z * 0.00013333333f;
        }
    }
    g_objectTypes[type].UpdateMatrix();
    if (!g_alphaBlending || !g_unk0x0054cbc2)
        SUB_OBJECT(8).m_isVisible = 0;
}

// FUNCTION: SPEL 0x00424eb0
void InitWaypointDrawing()
{
    Vector3 position(0.0f, 0.0f, 0.0f);
    Vector3 angle(0.0f, 0.0f, 0.0f);
    // Without use, also in the original.
    g_objects[g_playerObject].GetSubObject(0);
    g_unk0x00519c48 = CreateObjectType(position, angle, 1, 0, DoNothing);
    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    g_drawWaypoints = read_ini_value_setting("OPTIONS", "DRAWWP");
}

// FUNCTION: SPEL 0x00424f90
void DrawWaypoints(int chunk, int range)
{
    if (g_drawWaypoints)
    {
        int first, last, firstWrapped, lastWrapped;
        int isWrapped = CalcStartAndEndChunk(chunk, range, &first, &last, &firstWrapped, &lastWrapped);
        int i;
        for (i = first; i < last; i++)
            DrawChunkWaypoints(i);
        if (isWrapped)
            for (i = firstWrapped; i < lastWrapped; i++)
                DrawChunkWaypoints(i);
    }
}

// Adds a line from the waypoint to one that it leads to, a little above the road.
#define ADD_LINE(link, lineColor)                                                                                      \
    next = g_waypoints[waypoint].link;                                                                                 \
    if (next != -1)                                                                                                    \
    {                                                                                                                  \
        position = g_waypoints[waypoint].m_position;                                                                   \
        vertices[vertexCount].x = position.x;                                                                          \
        vertices[vertexCount].y = position.y + 5.0f;                                                                   \
        vertices[vertexCount].z = position.z;                                                                          \
        vertices[vertexCount].color = lineColor;                                                                       \
        position = g_waypoints[next].m_position;                                                                       \
        vertices[vertexCount + 1].x = position.x;                                                                      \
        vertices[vertexCount + 1].y = position.y + 5.0f;                                                               \
        vertices[vertexCount + 1].z = position.z;                                                                      \
        vertices[vertexCount + 1].color = lineColor;                                                                   \
        vertexCount += 2;                                                                                              \
    }

// Draws a pylon on the waypoints of the lanes of a chunk, with red lines to the waypoints that they lead to.
// Those of the opposite lanes have no alpha.
// FUNCTION: SPEL 0x00425010
void DrawChunkWaypoints(int chunk)
{
    int i, next, count;
    count = g_chunks[chunk].m_laneCount;
    for (i = 0; i < count; i++)
    {
        D3DLVERTEX vertices[8];
        Vector3 position;
        int waypoint = g_chunks[chunk].m_lanes[i];
        D3DMATRIX matrix = g_identityMatrix;
        position = g_waypoints[waypoint].m_position;
        matrix._41 = position.x;
        matrix._42 = position.y;
        matrix._43 = position.z;
        g_d3dDevice.SetWorld(matrix);
        MeshList& textures = g_meshLists[g_animSystem.Find("TEST_PILON")];
        MeshList& meshes = g_meshLists[g_animSystem.Find("TEST_PILON")];
        DrawMesh(g_meshItems[meshes.m_items[0]].m_mesh, g_meshItems[textures.m_items[0]].m_texture);
        int vertexCount = 0;
        ADD_LINE(m_unk0x14, RGBA_MAKE(255, 0, 0, 255));
        ADD_LINE(m_unk0x18, RGBA_MAKE(255, 0, 0, 255));
        ADD_LINE(m_unk0x1c, RGBA_MAKE(255, 0, 0, 255));
        ADD_LINE(m_behind, RGBA_MAKE(255, 0, 0, 255));
        D3DMATRIX identity = g_identityMatrix;
        g_d3dDevice.SetWorld(identity);
        int error =
            g_d3dDevice.m_device->DrawPrimitive(D3DPT_LINELIST, D3DVT_LVERTEX, vertices, vertexCount, D3DDP_WAIT);
        if (error)
        {
            SetLog(0, 1);
            Log("%s[%d] : D3DError DrawPrimitive\n[%s]\n", SOURCE, 844, GetDirect3DError(error));
            SetLog(0, 0);
        }
    }
    count = g_chunks[chunk].m_oppositeLaneCount;
    for (i = 0; i < count; i++)
    {
        D3DLVERTEX vertices[8];
        Vector3 position;
        int waypoint = g_chunks[chunk].m_oppositeLanes[i];
        D3DMATRIX matrix = g_identityMatrix;
        position = g_waypoints[waypoint].m_position;
        matrix._41 = position.x;
        matrix._42 = position.y;
        matrix._43 = position.z;
        g_d3dDevice.SetWorld(matrix);
        MeshList& textures = g_meshLists[g_animSystem.Find("TEST_PILON")];
        MeshList& meshes = g_meshLists[g_animSystem.Find("TEST_PILON")];
        DrawMesh(g_meshItems[meshes.m_items[0]].m_mesh, g_meshItems[textures.m_items[0]].m_texture);
        int vertexCount = 0;
        ADD_LINE(m_unk0x14, RGBA_MAKE(255, 0, 0, 0));
        ADD_LINE(m_unk0x18, RGBA_MAKE(255, 0, 0, 0));
        ADD_LINE(m_unk0x1c, RGBA_MAKE(255, 0, 0, 0));
        ADD_LINE(m_behind, RGBA_MAKE(255, 0, 0, 0));
        D3DMATRIX identity = g_identityMatrix;
        g_d3dDevice.SetWorld(identity);
        int error =
            g_d3dDevice.m_device->DrawPrimitive(D3DPT_LINELIST, D3DVT_LVERTEX, vertices, vertexCount, D3DDP_WAIT);
        if (error)
        {
            SetLog(0, 1);
            Log("%s[%d] : D3DError DrawPrimitive\n[%s]\n", SOURCE, 937, GetDirect3DError(error));
            SetLog(0, 0);
        }
    }
}
