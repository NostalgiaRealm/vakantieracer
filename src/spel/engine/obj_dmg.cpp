// What the meshes look like when they are damaged. The code lies between cam_main.cpp and obj_mstx.cpp. That
// the file is called obj_dmg.cpp is a guess: the program names obj_dmg.inl. The names are ours, except those
// in the messages of the program.
#include "obj_dmg.h"

// GLOBAL: SPEL 0x005697c0
// g_damages
T_ARRAY<Damage*> g_damages("c_damage*", "g_damages"); // the name and the type are the wrong way round

// FUNCTION: SPEL 0x004800e0
void CreateDamages(int count)
{
    Log("Initing %d damage objects.\n", count);
    g_damages.Allocate(count);
    Log("Initialising...\n");
    for (int i = 0; i < count; i++)
    {
        g_damages.New();
        g_damages[i] = 0;
    }
    Log("Done.\n");
}

// FUNCTION: SPEL 0x004802c0
void DeleteDamages()
{
    for (int i = 0; i < g_damages.m_count; i++)
        if (g_damages[i])
            delete g_damages[i];
    g_damages.Delete();
}
