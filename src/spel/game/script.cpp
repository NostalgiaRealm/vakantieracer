// What the script of the bonuses can use of the game. Original file: RED\Game\prog\script.cpp. The
// functions before 0x0045b6e0 lie between RaceConsole.cpp and it, but the table in this file holds
// them. The names are ours, except the ones in the table.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include "script.h"

#include <io.h>
#include <stdio.h>
#include <string.h>

#include "../dxdraw/initlib.h"
#include "../engine/math3d.h"
#include "../engine/object.h"
#include "../engine/timing.h"
#include "events.h"
#include "lan_main.h"
#include "plr_car.h"
#include "plr_main.h"
#include "settings.h"
#include "tob_main.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\script.cpp"

void MakeInvulnerable(float seconds);         // 0x0043d4f0
void FreezeRacers(float seconds);             // 0x0043d580
void FastForward(float seconds, float speed); // 0x0043d610

// GLOBAL: SPEL 0x00563960
BonusScript g_bonusScript;

// FUNCTION: SPEL 0x0045aa40
ScriptValue GetVectorX(Vector3* vector)
{
    return vector->x;
}

// FUNCTION: SPEL 0x0045aa70
ScriptValue GetVectorY(Vector3* vector)
{
    return vector->y;
}

// FUNCTION: SPEL 0x0045aaa0
ScriptValue GetVectorZ(Vector3* vector)
{
    return vector->z;
}

// FUNCTION: SPEL 0x0045aad0
void SetVectorX(Vector3* vector, ScriptValue* value)
{
    vector->x = (float)value->GetDouble();
}

// FUNCTION: SPEL 0x0045aae0
void SetVectorY(Vector3* vector, ScriptValue* value)
{
    vector->y = (float)value->GetDouble();
}

// FUNCTION: SPEL 0x0045ab00
void SetVectorZ(Vector3* vector, ScriptValue* value)
{
    vector->z = (float)value->GetDouble();
}

// FUNCTION: SPEL 0x0045ab20
void SetVector(Vector3* vector, ScriptArgs* arguments)
{
    float value = (float)arguments->Get(0).GetDouble();
    vector->x = value;
    vector->y = value;
    vector->z = value;
}

// FUNCTION: SPEL 0x0045aba0
ScriptValue GetRed(unsigned int* color)
{
    return (int)((*color >> 16) & 0xff);
}

// A bug of the original: it takes these bits of the value too, not the lowest 8.
// FUNCTION: SPEL 0x0045abd0
void SetRed(unsigned int* color, ScriptValue* value)
{
    unsigned int old = *color;
    *color = (old & 0xff00ffff) | (((value->GetInt() >> 16) & 0xff) << 16);
}

// FUNCTION: SPEL 0x0045ac00
ScriptValue GetGreen(unsigned int* color)
{
    return (int)((*color >> 8) & 0xff);
}

// A bug of the original: it takes these bits of the value too, not the lowest 8.
// FUNCTION: SPEL 0x0045ac30
void SetGreen(unsigned int* color, ScriptValue* value)
{
    unsigned int old = *color;
    *color = (old & 0xffff00ff) | (((value->GetInt() >> 8) & 0xff) << 8);
}

// FUNCTION: SPEL 0x0045ac60
ScriptValue GetBlue(unsigned int* color)
{
    return (int)(*color & 0xff);
}

// FUNCTION: SPEL 0x0045ac90
void SetBlue(unsigned int* color, ScriptValue* value)
{
    unsigned int old = *color;
    *color = (old & 0xffffff00) | (value->GetInt() & 0xff);
}

// FUNCTION: SPEL 0x0045acb0
ScriptValue GetAlpha(unsigned int* color)
{
    return (int)(*color >> 24);
}

// A bug of the original: the new color is not stored.
// FUNCTION: SPEL 0x0045ace0
void SetAlpha(unsigned int* color, ScriptValue* value)
{
    (value->GetInt() << 24) | (*color & 0xffffff);
}

// FUNCTION: SPEL 0x0045acf0
ScriptValue GetDamage(void*)
{
    return GetUnk0x0054cff8();
}

// FUNCTION: SPEL 0x0045ad10
void SetDamage(void*, ScriptValue* value)
{
    SetUnk0x0054cff8(value->GetInt());
}

// FUNCTION: SPEL 0x0045ad30
ScriptValue GetTurbo(void*)
{
    return GetUnk0x0054d00c();
}

// FUNCTION: SPEL 0x0045ad50
void SetTurbo(void*, ScriptValue* value)
{
    SetUnk0x0054d00c(value->GetInt());
}

// FUNCTION: SPEL 0x0045ad70
ScriptValue GetPlayerMoney(void*)
{
    return GetMoney();
}

// FUNCTION: SPEL 0x0045ad90
void SetPlayerMoney(void*, ScriptValue* value)
{
    SetMoney(value->GetInt());
}

// FUNCTION: SPEL 0x0045adb0
ScriptValue GetBonusColor(int* bonus)
{
    return &g_objects[*bonus].m_color;
}

// The value of a color or a vector is a pointer. It is read with GetInt, because the program has one
// function for GetInt and GetObject.
// FUNCTION: SPEL 0x0045adf0
void SetBonusColor(int* bonus, ScriptValue* value)
{
    Object* object = &g_objects[*bonus];
    object->SetColor(*(unsigned int*)value->GetInt());
}

// FUNCTION: SPEL 0x0045ae20
ScriptValue SetBonusColors(int* bonus, ScriptArgs* arguments)
{
    int red = arguments->Get(0).GetInt();
    int green = arguments->Get(1).GetInt();
    int blue = arguments->Get(2).GetInt();
    int alpha = arguments->Get(3).GetInt();
    g_objects[*bonus].SetColor((((((alpha << 8) | red) << 8) | green) << 8) | blue);
    return ScriptValue();
}

// FUNCTION: SPEL 0x0045af50
ScriptValue GetShadeMode(int* bonus)
{
    return g_objectTypes[g_objects[*bonus].m_type].m_shadeMode;
}

// FUNCTION: SPEL 0x0045afa0
void SetShadeMode(int* bonus, ScriptValue* value)
{
    if (g_unk0x0054cbc2 && g_alphaBlending)
    {
        ObjectType* type = &g_objectTypes[g_objects[*bonus].m_type];
        type->m_shadeMode = value->GetInt();
    }
}

// FUNCTION: SPEL 0x0045aff0
ScriptValue GetScale(int* bonus)
{
    return &g_objectTypes[g_objects[*bonus].m_type].m_scale;
}

// FUNCTION: SPEL 0x0045b040
void SetScale(int* bonus, ScriptValue* value)
{
    ObjectType* type = &g_objectTypes[g_objects[*bonus].m_type];
    type->m_scale = *(Vector3*)value->GetInt();
}

// FUNCTION: SPEL 0x0045b090
ScriptValue GetAngle(int* bonus)
{
    return &g_objectTypes[g_objects[*bonus].m_type].m_pitch;
}

// FUNCTION: SPEL 0x0045b0e0
void SetAngle(int* bonus, ScriptValue* value)
{
    ObjectType* type = &g_objectTypes[g_objects[*bonus].m_type];
    *(Vector3*)&type->m_pitch = *(Vector3*)value->GetInt();
}

// FUNCTION: SPEL 0x0045b130
ScriptValue GetAngleSpeed(int* bonus)
{
    return &g_objects[*bonus].m_pitchSpeed;
}

// FUNCTION: SPEL 0x0045b170
void SetAngleSpeed(int* bonus, ScriptValue* value)
{
    Object* object = &g_objects[*bonus];
    *(Vector3*)&object->m_pitchSpeed = *(Vector3*)value->GetInt();
}

// FUNCTION: SPEL 0x0045b1b0
ScriptValue GetRespawnTime(int* bonus)
{
    return g_objects[*bonus].m_respawnTime;
}

// FUNCTION: SPEL 0x0045b1f0
void SetRespawnTime(int* bonus, ScriptValue* value)
{
    Object* object = &g_objects[*bonus];
    object->m_respawnTime = (float)value->GetDouble();
}

// FUNCTION: SPEL 0x0045b220
ScriptValue GetFadeOutTime(int* bonus)
{
    return g_objects[*bonus].m_fadeOutTime;
}

// FUNCTION: SPEL 0x0045b260
void SetFadeOutTime(int* bonus, ScriptValue* value)
{
    Object* object = &g_objects[*bonus];
    object->m_fadeOutTime = (float)value->GetDouble();
}

// FUNCTION: SPEL 0x0045b290
ScriptValue GetEffectDuration(int* bonus)
{
    return g_objects[*bonus].m_effectDuration;
}

// FUNCTION: SPEL 0x0045b2d0
void SetEffectDuration(int* bonus, ScriptValue* value)
{
    Object* object = &g_objects[*bonus];
    object->m_effectDuration = (float)value->GetDouble();
}

// FUNCTION: SPEL 0x0045b300
ScriptValue GetActive(int* bonus)
{
    return g_objects[*bonus].m_unk0x50;
}

// FUNCTION: SPEL 0x0045b340
void SetActive(int* bonus, ScriptValue* value)
{
    Object* object = &g_objects[*bonus];
    object->m_unk0x50 = value->GetInt();
}

// FUNCTION: SPEL 0x0045b370
ScriptValue CallFastForward(void*, ScriptArgs* arguments)
{
    FastForward((float)arguments->Get(0).GetDouble(), (float)arguments->Get(1).GetDouble());
    return ScriptValue();
}

// FUNCTION: SPEL 0x0045b420
ScriptValue CallMakeInvulnerable(void*, ScriptArgs* arguments)
{
    MakeInvulnerable((float)arguments->Get(0).GetDouble());
    return ScriptValue();
}

// FUNCTION: SPEL 0x0045b4a0
ScriptValue CallFreezeRacers(void*, ScriptArgs* arguments)
{
    FreezeRacers((float)arguments->Get(0).GetDouble());
    return ScriptValue();
}

// FUNCTION: SPEL 0x0045b520
ScriptValue GetPlayer(ScriptArgs*)
{
    return &g_playerObject;
}

// The height of a wave: how often it goes up and down in a second, and how high.
// FUNCTION: SPEL 0x0045b540
ScriptValue GetSin(ScriptArgs* arguments)
{
    float speed = (float)arguments->Get(0).GetDouble();
    float height = (float)arguments->Get(1).GetDouble();
    return Sine(g_timing.GetUnk0x08() * g_sineScale * speed) * height;
}

// FUNCTION: SPEL 0x0045b620
ScriptValue CallPlaySample(ScriptArgs* arguments)
{
    PlaySample(arguments->Get(0).GetString().c_str(), 0);
    return ScriptValue();
}

// FUNCTION: SPEL 0x0045b6e0
ScriptValue PrintText(ScriptArgs* arguments)
{
    g_message = arguments->Get(0).GetInt();
    if (g_message < 0 || g_message >= g_textCount)
        FatalError("%s (%d) Illegal text index found in script!\nIndex:%d, max:%d", SOURCE, 180, g_message,
                   g_textCount);
    return ScriptValue();
}

// FUNCTION: SPEL 0x0045b780
ScriptValue PerSecToPerFrame(ScriptArgs* arguments)
{
    float value = (float)arguments->Get(0).GetDouble();
    return value * (1.0f * g_timing.GetUnk0x0c());
}

// FUNCTION: SPEL 0x0045b800
ScriptValue ChangeFOV(void*, ScriptArgs* arguments)
{
    g_wantedFieldOfView = (float)arguments->Get(0).GetDouble();
    g_fieldOfViewDelay = (float)arguments->Get(1).GetDouble();
    return ScriptValue();
}

// GLOBAL: SPEL 0x005032f0
ScriptItem g_scriptItems[] = {
    {"D3DVECTOR", "x", GetVectorX, SetVectorX},
    {"D3DVECTOR", "y", GetVectorY, SetVectorY},
    {"D3DVECTOR", "z", GetVectorZ, SetVectorZ},
    {"D3DVECTOR", "Set", SetVector, 0},
    {"D3DCOLOR", "r", GetRed, SetRed},
    {"D3DCOLOR", "g", GetGreen, SetGreen},
    {"D3DCOLOR", "b", GetBlue, SetBlue},
    {"D3DCOLOR", "a", GetAlpha, SetAlpha},
    {"CPlayer", "damage", GetDamage, SetDamage},
    {"CPlayer", "turbo", GetTurbo, SetTurbo},
    {"CPlayer", "money", GetPlayerMoney, SetPlayerMoney},
    {"CPlayer", "MakeInvulnerable", CallMakeInvulnerable, 0},
    {"CPlayer", "FreezeRacers", CallFreezeRacers, 0},
    {"CPlayer", "ChangeFOV", ChangeFOV, 0},
    {"CPlayer", "FastForward", CallFastForward, 0},
    {"CBonus", "scale", GetScale, SetScale},
    {"CBonus", "angle", GetAngle, SetAngle},
    {"CBonus", "anglespeed", GetAngleSpeed, SetAngleSpeed},
    {"CBonus", "respawntime", GetRespawnTime, SetRespawnTime},
    {"CBonus", "fadeouttime", GetFadeOutTime, SetFadeOutTime},
    {"CBonus", "effectduration", GetEffectDuration, SetEffectDuration},
    {"CBonus", "active", GetActive, SetActive},
    {"CBonus", "color", GetBonusColor, SetBonusColor},
    {"CBonus", "setcolor", SetBonusColors, 0},
    {"CBonus", "shademode", GetShadeMode, SetShadeMode},
    {0, "GetPlayer", GetPlayer, 0},
    {0, "GetSin", GetSin, 0},
    {0, "PlaySample", CallPlaySample, 0},
    {0, "PrintText", PrintText, 0},
    {0, "PerSecToPerFrame", PerSecToPerFrame, 0},
    {0, 0, 0, 0},
};

// GLOBAL: SPEL 0x00563968
ScriptItems g_bonusScriptItems(g_scriptItems, 0);

// FUNCTION: SPEL 0x0045b900
BonusScript::BonusScript()
{
}

// FUNCTION: SPEL 0x0045b910
BonusScript::~BonusScript()
{
}

// Loads a compiled script. If its source file is there too, errors are shown.
// FUNCTION: SPEL 0x0045b920
void BonusScript::Load(std::string file)
{
    _finddata_t data;
    _finddata_t sourceData;
    const char* extension = strrchr(file.c_str(), '.');
    if (!extension)
        return;
    std::string source = file.substr(0, extension - file.c_str()) + ".ds";
    long handle = _findfirst(file.c_str(), &data);
    if (handle == -1)
        FatalError("Scriptfile not found %s\n", file.c_str());
    _findclose(handle);
    handle = _findfirst(source.c_str(), &sourceData);
    if (handle == -1)
    {
        _findclose(handle);
        ScriptProgram::Load(file, g_bonusScriptItems);
        return;
    }
    try
    {
        ScriptProgram::Load(file, g_bonusScriptItems);
    }
    catch (std::string message)
    {
        FatalError("DaviScript error %s\n", message.c_str());
    }
    catch (char* message)
    {
        FatalError("DaviScript error %s\n", message);
    }
}

// FUNCTION: SPEL 0x0045bb80
void BonusScript::Load()
{
    Load("bonus.dso");
}

// This and the next three call the function that the script has for an event of this kind of bonus. Only
// this one stops the game when the script has no such function.
// FUNCTION: SPEL 0x0045bc70
void BonusScript::CallInit(int object, const std::string& name)
{
    char method[256];
    sprintf(method, "OnInit_%s", name.c_str());
    Log("fire bonus init [%s]\n", method);
    try
    {
        if (!CallMethod(&object, "CBonus", method))
            FatalError("%s[%d]: CBonus Event [%s] not found", SOURCE, 329, method);
    }
    catch (std::string message)
    {
        FatalError("DaviScript FireInitEvent Error %s\n", message.c_str());
    }
    Log("Done fire bonus init\n");
}

// FUNCTION: SPEL 0x0045be60
void BonusScript::CallPickup(int object, const std::string& name)
{
    char method[256];
    sprintf(method, "OnPickup_%s", name.c_str());
    try
    {
        CallMethod(&object, "CBonus", method, ScriptArgs());
    }
    catch (std::string message)
    {
        FatalError("DaviScript FirePickupEvent Error %s\n", message.c_str());
    }
}

// FUNCTION: SPEL 0x0045c030
void BonusScript::CallFadeOut(int object, const std::string& name)
{
    char method[256];
    sprintf(method, "OnFadeout_%s", name.c_str());
    try
    {
        CallMethod(&object, "CBonus", method, ScriptArgs());
    }
    catch (std::string message)
    {
        FatalError("DaviScript FireFadeoutEvent Error %s\n", message.c_str());
    }
}

// FUNCTION: SPEL 0x0045c200
void BonusScript::CallTurnOff(int object, const std::string& name)
{
    char method[256];
    sprintf(method, "OnTurnoff_%s", name.c_str());
    try
    {
        CallMethod(&object, "CBonus", method, ScriptArgs());
    }
    catch (std::string message)
    {
        FatalError("DaviScript FireTurnoffEvent Error %s\n", message.c_str());
    }
}

// Calls the function that the script has for each frame of this kind of bonus. The bonus keeps the
// function that was found. The operator [] is needed for the match.
// FUNCTION: SPEL 0x0045c3d0
void BonusScript::CallFrame(int object, const std::string& name)
{
    if (!g_objectArray[object].m_frameScript)
        g_objectArray[object].m_frameScript = FindMethod("CBonus", "OnFramecall_" + name);
    CallMethod(&object, g_objectArray[object].m_frameScript);
}
