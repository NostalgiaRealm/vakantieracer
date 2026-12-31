// Not in a pull request yet. For src/spel/game/car_phys.cpp, between g_wheelsOnGround and 0x0041c960: MoveWheels (0x0041b080)
// and UpdateSuspension (0x0041ba00, 3917 bytes). With /O2 every instruction of both is the same as the original's.
// reccmp stops at 99.5% for 0x0041ba00. With these lines the guard of its static variables gets a name too (the
// number behind $S depends on what comes before; look it up in the map file):
//     // GLOBAL: SPEL 0x00519884
//     // ?$S27@?1??UpdateSuspension@@YAHH@Z@4EA
// Then only "push $E28" is left: the function at 0x0041c950 that atexit gets. Its name $E<n> is not unique, so the
// tool pairs it with another one. When this goes in, the stub of 0x0041ba00 at the end of car_parts.cpp goes out.
// The order of the operands depends on: the macro (g_objectTypes[...]) or the operator (g_objectTypeArray[...]) as
// written here, and the brackets around two of the calls of GetUnk0x0c.
#include <math.h>

#include "../dxdraw/inifile.h"
#include "../dxdraw/initlib.h"
#include "../engine/d3dutils.h"
#include "../engine/math3d.h"
#include "../engine/mesh.h"
#include "../engine/mesh_list.h"
#include "../engine/object.h"
#include "../engine/rd_main.h"
#include "../engine/timing.h"
#include "../engine/waypoint.h"
#include "ai.h"
#include "car_data.h"
#include "plr_car.h"
#include "settings.h"

#define SUB_OBJECT(index) g_objectTypes[g_objects[object].GetSubObject(index)]

// Where the wheels of each opponent, and last of the player, are on the road: four for each car.
struct WheelPlaces
{
    ~WheelPlaces() {}

    Vector3 m_places[(OPPONENT_COUNT + 1) * 4];
};

inline Vector3 GetNormalized(const Vector3& vector)
{
    float length = (float)sqrt(vector.x * vector.x + vector.y * vector.y + vector.z * vector.z);
    return vector / length;
}

// Moves the four wheels of a car up and down on their springs and turns the car so that it stands on
// them. It only does so for the player and the opponents.
// FUNCTION: SPEL 0x0041b080
int MoveWheels(unsigned int object)
{
    static WheelPlaces places; // 0x005196a0
    // The time of a frame, smoothed. Its address is 0x00519888.
    static float time = g_timing.GetUnk0x0c();
    time = (time * 9.0f + (g_timing.GetUnk0x0c())) * 0.1f;
    if (object == g_playerObject || FindOpponent(object) != -1)
    {
        int car;
        if (object == g_playerObject)
            car = OPPONENT_COUNT;
        else
            car = FindOpponent(object);
        g_wheelsOnGround[car] = 0;
        float radius =
            fabsf(g_meshes[g_meshItems[g_meshLists[SUB_OBJECT(0).m_list].m_items[1]].m_mesh].m_bounds.m_corners[0].y);
        int type = g_objects[object].m_type;
        // Its address is 0x005199e4.
        static int isSet[OPPONENT_COUNT + 1];
        if (!isSet[car])
        {
            isSet[car] = 1;
            for (int i = 0; i < 4; i++)
            {
                places.m_places[car * 4 + i] = g_objectTypes[g_objects[object].GetSubObject(i)].m_position;
                places.m_places[car * 4 + i] = RotateVector(places.m_places[car * 4 + i], g_objectTypes[type].m_matrix);
                places.m_places[car * 4 + i] += g_objectTypes[g_objects[object].m_type].m_position;
            }
        }
        Vector3 points[4];
        for (int i = 0; i < 4; i++)
        {
            int chunks[4];
            int wheel = g_objects[object].GetSubObject(i);
            points[i] = g_objectTypes[g_objects[object].GetSubObject(i)].m_position;
            points[i] = RotateVector(points[i], g_objectTypes[type].m_matrix);
            points[i] += g_objectTypes[g_objects[object].m_type].m_position;
            points[i].y = places.m_places[car * 4 + i].y;
            int index, kind, triangle;
            int chunk = g_road.FindChunk(g_objects[object].m_chunk, points[i]);
            g_chunks[chunk].FindTriangle(points[i], &index, &kind, &triangle);
            float height = (g_chunks[chunk].GetTriangleHeight(points[i], kind, triangle));
            float angle = g_objectTypes[g_objects[object].m_type].m_angle;
            Vector3 speed;
            speed.x = (Cosine(angle) * g_objects[object].m_sideSpeed) - Sine(angle) * g_objects[object].m_speed;
            speed.z = Cosine(angle) * g_objects[object].m_speed + Sine(angle) * g_objects[object].m_sideSpeed;
            float x = speed.x;
            x *= time;
            points[i].x += x * 10.0f;
            float z = speed.z;
            z *= time;
            points[i].z += z * 10.0f;
            chunk = g_road.FindChunk(g_objects[object].m_chunk, points[i]);
            chunks[i] = chunk;
            g_chunks[chunk].FindTriangle(points[i], &index, &kind, &triangle);
            float next = g_chunks[chunk].GetTriangleHeight(points[i], kind, triangle);
            if (next > points[i].y + 25.0f)
                height = next = points[i].y - radius;
            if (points[i].y - radius > height)
                g_objectTypes[wheel].m_unk0x5c.y -= time * 200.0f;
            float y = time * g_objectTypes[wheel].m_unk0x5c.y + points[i].y;
            if (y - radius <= next)
            {
                g_wheelsOnGround[car]++;
                g_objectTypes[wheel].m_unk0x5c.y = next - height;
                g_objectTypes[wheel].m_unk0x5c.y /= time;
                if (g_objectTypes[wheel].m_unk0x5c.y >= 0.0f)
                {
                    if (height + 1.8f <= next)
                    {
                        if (g_objectTypes[wheel].m_unk0x5c.y > 10.0f)
                            g_objectTypes[wheel].m_unk0x5c.y = 10.0f;
                        g_objectTypes[wheel].m_unk0x5c.y *= (g_objects[object].m_speed * 0.015f);
                    }
                    else
                        g_objectTypes[wheel].m_unk0x5c.y *= 0.25f;
                }
                y = next + radius;
            }
            points[i].y = y;
            places.m_places[car * 4 + i] = points[i];
        }
        g_objectTypes[g_objects[object].m_type].m_position.y = points[0].y + points[1].y + points[2].y + points[3].y;
        g_objectTypes[g_objects[object].m_type].m_position.y *= 0.25f;
        g_objectTypes[g_objects[object].m_type].m_position.y -= radius;
        Vector3 forward = points[0] - points[2];
        forward += points[1] - points[3];
        Vector3 side = points[1] - points[0];
        side += points[3] - points[2];
        forward = GetNormalized(forward);
        side = GetNormalized(side);
        Vector3 up = CrossProduct(forward, side);
        up = GetNormalized(up);
        g_objectTypes[type].m_matrix(0, 0) = side.x;
        g_objectTypes[type].m_matrix(0, 1) = side.y;
        g_objectTypes[type].m_matrix(0, 2) = side.z;
        g_objectTypes[type].m_matrix(1, 0) = up.x;
        g_objectTypes[type].m_matrix(1, 1) = up.y;
        g_objectTypes[type].m_matrix(1, 2) = up.z;
        g_objectTypes[type].m_matrix(2, 0) = forward.x;
        g_objectTypes[type].m_matrix(2, 1) = forward.y;
        g_objectTypes[type].m_matrix(2, 2) = forward.z;
    }
    return 0;
}

struct SpringData
{
    float m_unk0x00;
    float m_damping;
    float m_stiffness;
};

// GLOBAL: SPEL 0x004f3d78
SpringData g_springData[4] = {{6.0f, 2.0f, 40.0f}, {6.0f, 2.0f, 40.0f}, {6.0f, 2.0f, 40.0f}, {6.0f, 2.0f, 40.0f}};

// How far each spring is pressed in, four for each car.
// GLOBAL: SPEL 0x00519810
float g_springs[(OPPONENT_COUNT + 1) * 4] = {0.0f};

// Moves the four wheels of the player's car or an opponent on their springs, and turns the car so that
// it stands on them.
// FUNCTION: SPEL 0x0041ba00
int UpdateSuspension(int object)
{
    static WheelPlaces places; // 0x00519890
    // The time of a frame, smoothed. Its address is 0x00519880.
    static float time = g_timing.GetUnk0x0c();
    time = (time * 9.0f + (g_timing.GetUnk0x0c())) * 0.1f;
    if (object == g_playerObject || FindOpponent(object) != -1)
    {
        int car;
        if (object == g_playerObject)
            car = OPPONENT_COUNT;
        else
            car = FindOpponent(object);
        // Its address is 0x00519a00.
        static int isSet[OPPONENT_COUNT + 1];
        if (!isSet[car])
        {
            places.m_places[car * 4] = g_objectTypes[g_objects[object].m_type].m_position.y;
            places.m_places[car * 4 + 1] = g_objectTypes[g_objects[object].m_type].m_position.y;
            places.m_places[car * 4 + 2] = g_objectTypes[g_objects[object].m_type].m_position.y;
            places.m_places[car * 4 + 3] = g_objectTypes[g_objects[object].m_type].m_position.y;
            g_springs[car * 4] = 0.0f;
            g_springs[car * 4 + 1] = 0.0f;
            g_springs[car * 4 + 2] = 0.0f;
            g_springs[car * 4 + 3] = 0.0f;
            isSet[car] = 1;
        }
        g_wheelsOnGround[car] = 4;
        float radius =
            (float)fabs(g_meshes[g_meshItems[g_meshLists[SUB_OBJECT(0).m_list].m_items[1]].m_mesh].m_bounds.m_corners[0].y);
        int type = g_objects[object].m_type;
        Vector3 points[4];
        float force;
        int first = car * 4;
        for (int i = 0; i < 4; i++)
        {
            int chunks[4];
            int wheel = g_objects[object].GetSubObject(i);
            points[i] = g_objectTypeArray[g_objects[object].GetSubObject(i)].m_position;
            points[i].y = 0.0f;
            points[i] = RotateVector(points[i], g_objectTypes[type].m_matrix);
            points[i] += g_objectTypes[g_objects[object].m_type].m_position;
            points[i].y = places.m_places[first + i].y;
            int index, kind, triangle;
            int chunk = g_road.FindChunk(g_objects[object].m_chunk, points[i]);
            g_chunks[chunk].FindTriangle(points[i], &index, &kind, &triangle);
            FindGroundTriangle(&chunk, 2, points[i], &index, &kind, &triangle);
            float height = (g_chunks[chunk].GetTriangleHeight(points[i], kind, triangle));
            float angle = g_objectTypes[g_objects[object].m_type].m_angle;
            Vector3 speed;
            speed.x = Cosine(angle) * g_objects[object].m_sideSpeed - Sine(angle) * g_objects[object].m_speed;
            speed.z = Cosine(angle) * g_objects[object].m_speed + Sine(angle) * g_objects[object].m_sideSpeed;
            float move = speed.x;
            move *= time;
            points[i].x += move * 10.0f;
            move = speed.z;
            move *= time;
            points[i].z += move * 10.0f;
            chunks[i] = g_road.FindChunk(g_objects[object].m_chunk, points[i]);
            FindGroundTriangle(&chunks[i], 2, points[i], &index, &kind, &triangle);
            float next = g_chunks[chunks[i]].GetTriangleHeight(points[i], kind, triangle);
            if (next > points[i].y + 25.0f && g_gameState != 1)
                height = next = points[i].y - radius;
            float& fall = g_objectTypes[wheel].m_unk0x5c.z;
            float y = g_timing.GetUnk0x0c() * fall + points[i].y;
            fall -= (g_timing.GetUnk0x0c()) * 200.0f;
            if (IsKeyDown('F') && object == g_playerObject)
                g_springs[first + i] = 1.0f;
            if (y - g_springs[first + i] > next + 0.5f)
            {
                g_objectTypeArray[wheel].m_unk0x5c.y -= (g_timing.GetUnk0x0c()) * 200.0f;
                force = -g_springData[i].m_damping * g_objectTypes[wheel].m_unk0x5c.y -
                        g_springData[i].m_stiffness * g_springs[first + i];
                g_objectTypeArray[wheel].m_unk0x5c.y += (g_timing.GetUnk0x0c()) * force;
                g_springs[first + i] -= g_timing.GetUnk0x0c() * g_objectTypes[wheel].m_unk0x5c.y;
                if (g_springs[first + i] > 2.5f)
                {
                    g_springs[first + i] = 2.5f;
                    g_objectTypes[wheel].m_unk0x5c.y = 0.0f;
                }
                if (g_springs[first + i] < -2.5f)
                {
                    g_springs[first + i] = -2.5f;
                    g_objectTypes[wheel].m_unk0x5c.y = 0.0f;
                }
                points[i].y = y;
                g_objectTypeArray[g_objects[object].GetSubObject(i)].m_position.y = radius - g_springs[first + i];
                if (g_objectTypeArray[g_objects[object].GetSubObject(i)].m_position.y > radius + 1.11f)
                    g_objectTypeArray[g_objects[object].GetSubObject(i)].m_position.y = radius + 1.11f;
                if (g_objectTypeArray[g_objects[object].GetSubObject(i)].m_position.y < radius - 1.11f)
                    g_objectTypeArray[g_objects[object].GetSubObject(i)].m_position.y = radius - 1.11f;
            }
            else
            {
                g_wheelsOnGround[car]++;
                g_objectTypes[wheel].m_unk0x5c.z = next - height;
                g_objectTypeArray[wheel].m_unk0x5c.z /= g_timing.GetUnk0x0c();
                if (g_objectTypes[wheel].m_unk0x5c.z > 0.0f)
                {
                    g_objectTypes[wheel].m_unk0x5c.z =
                        g_objects[object].m_speed * g_objectTypes[wheel].m_unk0x5c.z * (1.0f / 65.0f);
                    if (g_objectTypes[wheel].m_unk0x5c.z > 60.0f)
                        g_objectTypes[wheel].m_unk0x5c.z = 60.0f;
                }
                force = -g_springData[i].m_damping * g_objectTypes[wheel].m_unk0x5c.y -
                        g_springData[i].m_stiffness * g_springs[first + i];
                g_objectTypeArray[wheel].m_unk0x5c.y += (g_timing.GetUnk0x0c()) * force;
                g_springs[first + i] += g_timing.GetUnk0x0c() * g_objectTypes[wheel].m_unk0x5c.y;
                if (g_springs[first + i] > 2.5f)
                {
                    g_springs[first + i] = 2.5f;
                    g_objectTypes[wheel].m_unk0x5c.y = -g_objectTypes[wheel].m_unk0x5c.y;
                }
                if (g_springs[first + i] < -2.5f)
                {
                    g_springs[first + i] = -2.5f;
                    g_objectTypes[wheel].m_unk0x5c.y = -g_objectTypes[wheel].m_unk0x5c.y;
                }
                points[i].y = next + g_springs[first + i];
                g_objectTypeArray[g_objects[object].GetSubObject(i)].m_position.y = radius - g_springs[first + i];
                if (g_objectTypeArray[g_objects[object].GetSubObject(i)].m_position.y > radius + 1.11f)
                    g_objectTypeArray[g_objects[object].GetSubObject(i)].m_position.y = radius + 1.11f;
                if (g_objectTypeArray[g_objects[object].GetSubObject(i)].m_position.y < radius - 1.11f)
                    g_objectTypeArray[g_objects[object].GetSubObject(i)].m_position.y = radius - 1.11f;
                Vector3 push = *(Vector3*)&g_objects[object].m_forceX * 4.0f * g_objects[object].m_inverseMass *
                               g_timing.GetUnk0x0c();
                if (push.x > 15.0f)
                    push.x = 15.0f;
                if (push.z > 15.0f)
                    push.z = 15.0f;
                if (push.x < -15.0f)
                    push.x = -15.0f;
                if (push.z < -15.0f)
                    push.z = -15.0f;
                if (i == 0)
                    g_springs[first] += g_timing.GetUnk0x0c() * (push.z - push.x);
                else if (i == 1)
                    g_springs[first + 1] += g_timing.GetUnk0x0c() * (push.z + push.x);
                else if (i == 2)
                    g_springs[first + 2] += g_timing.GetUnk0x0c() * (-push.z - push.x);
                else if (i == 3)
                    g_springs[first + 3] += g_timing.GetUnk0x0c() * (push.x - push.z);
            }
            places.m_places[first + i].y = points[i].y;
        }
        g_objectTypes[g_objects[object].m_type].m_position.y = points[0].y + points[1].y + points[2].y + points[3].y;
        g_objectTypes[g_objects[object].m_type].m_position.y *= 0.25f;
        Vector3 forward = points[0] - points[2];
        forward += points[1] - points[3];
        Vector3 side = points[1] - points[0];
        side += points[3] - points[2];
        float forwardLength = Magnitude(forward);
        forward = forward / forwardLength;
        float sideLength = Magnitude(side);
        side = side / sideLength;
        Vector3 up = CrossProduct(forward, side);
        float upLength = Magnitude(up);
        up = up / upLength;
        g_objectTypes[type].m_matrix(0, 0) = side.x;
        g_objectTypes[type].m_matrix(0, 1) = side.y;
        g_objectTypes[type].m_matrix(0, 2) = side.z;
        g_objectTypes[type].m_matrix(1, 0) = up.x;
        g_objectTypes[type].m_matrix(1, 1) = up.y;
        g_objectTypes[type].m_matrix(1, 2) = up.z;
        g_objectTypes[type].m_matrix(2, 0) = forward.x;
        g_objectTypes[type].m_matrix(2, 1) = forward.y;
        g_objectTypes[type].m_matrix(2, 2) = forward.z;
    }
    return 0;
}
