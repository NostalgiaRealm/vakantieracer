// Not in a pull request yet. For src/spel/game/car_phys.cpp, before 0x0041c960; with /O2 every instruction is the same as
// the original's. reccmp does not say 100% (98.1%), because it cannot match the static variables in the function
// (0x005196a0, 0x00519888, 0x005199e4), their guard (0x005199e0) and the $E function at 0x0041b9f0. data/spel.csv
// has no row 0x0041b080 either: it counts it under 0x0041b070 (a 10-byte $E function comes first).
// Once 0x005196a0 has a name, ClearCarList (0x00419ce0, car_main.cpp; below) is at 100% too.
#include <math.h>
#include "../engine/d3dutils.h"
#include "../engine/math3d.h"
#include "../engine/mesh_list.h"
#include "../engine/timing.h"
#define SUB_OBJECT(index) g_objectTypes[g_objects[object].GetSubObject(index)]

// Where the wheels of each opponent, and last of the player, are on the road.
struct WheelPlaces
{
    ~WheelPlaces() {}

    Vector3 m_places[OPPONENT_COUNT + 1][4];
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
                places.m_places[car][i] = g_objectTypes[g_objects[object].GetSubObject(i)].m_position;
                places.m_places[car][i] = RotateVector(places.m_places[car][i], g_objectTypes[type].m_matrix);
                places.m_places[car][i] += g_objectTypes[g_objects[object].m_type].m_position;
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
            points[i].y = places.m_places[car][i].y;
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
            places.m_places[car][i] = points[i];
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


// FUNCTION: SPEL 0x00419ce0
void ClearCarList()
{
    for (int i = 0; i < CAR_LIST_COUNT; i++)
    {
        g_carList[i].m_isUsed = 0;
        g_carList[i].m_kind = 0;
        g_carList[i].m_object = 0;
    }
}
