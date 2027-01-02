# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The Grachten Racer decomp contributors
# Copyright (C) 2027 The vakantieracer contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
# The port of Vakantie Racer to modern systems, made like that of Grachten Racer. README.md says how to build it.
cmake_minimum_required(VERSION 3.24)
project(vakantieracer_port C CXX)

# The original code counts on 4-byte pointers and longs: it writes its structures to files as they are in memory.
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "The port is 32-bit for now: cmake --preset linux")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

include(cmake/sources.cmake)

# Visual C++ 6.0 accepts a few things that today's compilers don't. In templates: no "typename" for a type of the
# parameter, and no "this->" for a member of the base class.
patch_source(game/list.h "std::list<T>::iterator" "typename std::list<T>::iterator")
patch_source(davisupportlib/commoncreator.h "+ m_name)" "+ this->m_name)")
# The variable of a loop goes on after it.
patch_source(engine/animsys.cpp
    "    for (int i = 0; i < g_meshListArray[anim].m_count; i++)
        if (g_meshListArray[anim].m_items[i] == -1)
            return i;"
    "    int i;
    for (i = 0; i < g_meshListArray[anim].m_count; i++)
        if (g_meshListArray[anim].m_items[i] == -1)
            return i;")
patch_source(engine/obj_mstx.cpp
    "    for (int i = 0; i < ANIM_COUNT; i++)
        if (g_anims[i].m_mesh < 0)
            break;"
    "    int i;
    for (i = 0; i < ANIM_COUNT; i++)
        if (g_anims[i].m_mesh < 0)
            break;")
patch_source(engine/rd_plane.cpp "for (i = 0; i < 2; i++)" "for (int i = 0; i < 2; i++)")
patch_source(game/car_whl.cpp
    "for (i = 0; i < g_meshes[mesh].m_vertexCount; i++)" "for (int i = 0; i < g_meshes[mesh].m_vertexCount; i++)")
# A function that wants to change its argument can't get a nameless one.
patch_source(game/script.cpp
    "CallMethod(&object, \"CBonus\", method, ScriptArgs());"
    "ScriptArgs none;
        CallMethod(&object, \"CBonus\", method, none);")
# One name in the archive has 20 letters and no 0 after them.
patch_source(dxdraw/fileio.cpp
    "strcpy(g_archiveFiles[i].m_name, name);" "memcpy(g_archiveFiles[i].m_name, name, sizeof(name));")
# A whole String for a %s: the original prints the text that comes first in there.
patch_source(engine/obj_mstx.cpp "Log(\" %s\\n\", g_textures[i].m_name);" "Log(\" %s\\n\", g_textures[i].m_name.GetText());")
patch_source(engine/obj_mstx.cpp
    "Log(\"Found %s\\n\", g_textures[i].m_name);" "Log(\"Found %s\\n\", g_textures[i].m_name.GetText());")
# The same in an error message, which also forgets the number of the argument.
patch_source(davi_script/function.cpp
    "m_name.c_str(), GetTypeName(arg->GetType()),
                                 GetTypeName((*parameter)->m_type.GetBase()));"
    "m_name.c_str(), (int)(arg - args.begin()), GetTypeName(arg->GetType()).c_str(),
                                 GetTypeName((*parameter)->m_type.GetBase()).c_str());")
# The two parts of the text overlap. Visual C++ copies them from the front.
patch_source(engine/obj_mstx.cpp "memcpy(text, text + 1, NAME_SIZE - 1);" "memmove(text, text + 1, NAME_SIZE - 1);")
# A stream can't be copied any more. This one writes to the same place.
patch_source(davi_script/log.cpp
    "static std::ostream s_output = std::cout;" "static std::ostream s_output(std::cout.rdbuf());")

# The original takes the arguments from the memory after the format. Today's compilers don't keep them there.
patch_source(davi_script/stream.h "FormatArguments(const char** format)" "FormatArguments(const char* format, va_list arguments)")
patch_source(davi_script/stream.cpp "FormatArguments(const char** format)" "FormatArguments(const char* format, va_list arguments)")
patch_source(davi_script/stream.cpp
    "vsprintf(text, *format, (va_list)(format + 1));" "vsnprintf(text, sizeof(text), format, arguments);")
set(TAKE_ARGUMENTS "va_list arguments;
    va_start(arguments, format);
    std::string text = FormatArguments(format, arguments);
    va_end(arguments);")
patch_source(davi_script/stream.cpp "return FormatArguments(&format);" "${TAKE_ARGUMENTS}
    return text;")
patch_source(davi_script/script_log.cpp "WriteScriptLog(FormatArguments(&format));" "${TAKE_ARGUMENTS}
    WriteScriptLog(text);")
patch_source(davi_script/log.cpp "throw \"Fatal error: \" + FormatArguments(&format);" "${TAKE_ARGUMENTS}
    throw \"Fatal error: \" + text;")
patch_source(davi_script/warning.cpp "    return s_hidesWarnings" "    ${TAKE_ARGUMENTS}
    return s_hidesWarnings")
patch_source(davi_script/warning.cpp "FormatArguments(&format) +" "text +")
# The original crashes when it stops before it has loaded its script.
patch_source(davi_script/program.cpp "    m_unit->Execute(\"OnUnLoad\");" "    if (!m_unit)
        return;
    m_unit->Execute(\"OnUnLoad\");")
# Streams that open a file of the game.
patch_source(davi_script/program.cpp "stream(file.c_str()," "stream(PortFindFile(file.c_str()),")
patch_source(davi_script/script_log.cpp "std::ofstream(path)" "std::ofstream(PortPathToWrite(path))")

# The file has a time of four bytes, and time_t has eight on most systems of today.
patch_source(davi_script/module.cpp
    "in.read((char*)&m_compileTime, sizeof(m_compileTime));" "m_compileTime = ReadInt(in);")

# What the English and German spel.dat (one program, newer than the Dutch one) does in another way. It works for Dutch
# too: the small letters of this font are its capitals. tools/compare-editions.py found these places.
patch_source(game/hud_font.h "HUD_CHARACTER_COUNT = 128" "HUD_CHARACTER_COUNT = 256")
foreach(FUNCTION "int CHudFont::GetAnimation(char " "float CHudFont::GetWidth(char " "void CHudFont::SetCharacter(char ")
    string(REPLACE "(char " "(unsigned char " WITH_SIGN "${FUNCTION}")
    patch_source(game/hud_font.cpp "${FUNCTION}" "${WITH_SIGN}")
endforeach()
patch_source(game/hud_font.h "int GetAnimation(char " "int GetAnimation(unsigned char ")
patch_source(game/hud_font.h "float GetWidth(char " "float GetWidth(unsigned char ")
patch_source(game/hud_font.h "void SetCharacter(char " "void SetCharacter(unsigned char ")
patch_source(game/ovl_statistics.cpp "FormatString(\"Ronde %d/%d\", g_lap + 1, g_lapCount)"
    "std::string(GET_TEXT(39)) + FormatString(\" %d/%d\", g_lap + 1, g_lapCount)")
patch_source(game/ovl_statistics.cpp "#include \"ovl_statistics.h\"" "#include \"ovl_statistics.h\"
#include \"lan_main.h\"")

# Clang's library declares cout in a namespace of its own.
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    patch_source(davi_script/log.cpp "namespace std
{
extern ostream cout;
}" "#include <iostream>")
    # Clang never lets a function be a void*.
    patch_source(davi_script/items.h "struct ScriptItem
{" "struct ScriptPointer
{
    void* m_pointer;
    ScriptPointer(int = 0) : m_pointer(0) {}
    template <class Result, class... Arguments>
    ScriptPointer(Result (*function)(Arguments...)) : m_pointer((void*) function) {}
    operator void*() const { return m_pointer; }
};

struct ScriptItem
{")
    patch_source(davi_script/items.h "void* m_get;" "ScriptPointer m_get;")
    patch_source(davi_script/items.h "void* m_set;" "ScriptPointer m_set;")
endif()

# The game and the script library had another size for a value, so the library wrote 4 bytes past each one.
patch_source(game/script.h "#pragma pack(push, 1)
#include \"../davi_script/args.h\"
#pragma pack(pop)" "#include \"../davi_script/args.h\"")

# This one looks at the place behind the last car before it looks at the number.
patch_source(game/ai_nwtrf.cpp "g_trafficCars[i].m_object != object && i < TRAFFIC_COUNT; i++)"
    "i < TRAFFIC_COUNT && g_trafficCars[i].m_object != object; i++)")

# The script engine takes a value from every method. WebAssembly stops the program when there is none.
patch_source(game/script.cpp "void SetVector(Vector3* vector, ScriptArgs* arguments)
{
    float value = (float)arguments->Get(0).GetDouble();
    vector->x = value;
    vector->y = value;
    vector->z = value;
}"
    "ScriptValue SetVector(Vector3* vector, ScriptArgs* arguments)
{
    float value = (float)arguments->Get(0).GetDouble();
    vector->x = value;
    vector->y = value;
    vector->z = value;
    return ScriptValue();
}")

# The instruments go to the edges of a screen that is wider or higher than that of the game.
patch_source(game/hud_object.cpp "void CHudObject::DrawObject(const HudTransform& parent)
{" "void PortPlaceHud(const char* name, bool isElement, float x, float y);

void CHudObject::DrawObject(const HudTransform& parent)
{
    PortPlaceHud(m_name.c_str(), AsElement() != 0, GetPosition().x * parent.m_width + parent.m_position.x,
                 GetPosition().y * parent.m_height / 0.75f + parent.m_position.y / 0.75f);")
patch_source(game/hud_manager.cpp "    g_d3dDevice.SetView(*view);" "    void PortEndHud();
    PortEndHud();
    g_d3dDevice.SetView(*view);")

# A wheel on the screen or the stick of a controller, as a part of what the keys do.
patch_source(game/input.cpp "void Controls::UpdatePedals(int object)
{" "void PortUseStick(float before, float rate, float& steer, float& throttle, int& brake);

void Controls::UpdatePedals(int object)
{
    float steerBefore = g_steer;")
patch_source(game/input.cpp "    g_steer = (left + right) * 0.5f;" "    g_steer = (left + right) * 0.5f;
    PortUseStick(steerBefore, rate, g_steer, g_throttle, g_brake);")

# The time in a float gets coarser the longer a race lasts.
patch_source(engine/tmg_main.cpp "int g_elapsedIndex = 0;" "int g_elapsedIndex = 0;
static long long g_lastCounter = 0;")
patch_source(engine/tmg_main.cpp "            float time = (float)counter.QuadPart / m_frequency;
            m_elapsed = time - m_time;" "            float time = (float)((double)counter.QuadPart / m_frequency);
            m_elapsed = (float)((double)(counter.QuadPart - g_lastCounter) / m_frequency);
            g_lastCounter = counter.QuadPart;")

# Behind the last piece of road FindChunk gave the number after it, and the camera of the finish looked three pieces ahead.
patch_source(engine/rd_main.cpp "                return GetPrevious(i, count);
        }
    }
    return i;" "                return GetPrevious(i, count);
        }
    }
    return std::min(i, count - 1);")
patch_source(engine/rd_main.cpp "inline int GetPrevious(int place, int count)" "#include <algorithm>
inline int GetPrevious(int place, int count)")
patch_source(game/ev_finis.cpp "g_chunkOrder[g_objects[g_playerObject].m_chunk + 3]" "g_chunkOrder[g_objects[g_playerObject].m_chunk + 3 < g_chunkOrderCount ? g_objects[g_playerObject].m_chunk + 3 : g_chunkOrderCount - 1]")

# Much that moves took one step in every picture: the camera behind the car, smoke, loose objects, trains and planes, a
# car that hits something. Some of it counted its pictures from the time of the first one. Now a step is 1/60 second:
# with 60 pictures a second it is as it was, and at other and uneven rates it goes as fast. tools/checks/steps.mjs
patch_source(engine/timing.h "extern Timing g_timing; // 0x00565a88" "extern Timing g_timing; // 0x00565a88

const float PORT_STEP_TIME = 1.0f / 60.0f;
float PortGetSteps();                                          // in this picture, with a part of one
int PortGetWholeSteps();                                       // 0, 1 or more
float PortGetStepPower(float factor);                          // for what is multiplied in every step
float PortFollow(float behind, float moved, float factor);     // for what goes a part of its way in every step")
patch_source(engine/tmg_main.cpp "// FUNCTION: SPEL 0x004777e0" "static float g_wholeSteps = 0.0f; // with the part that is left
static int g_stepsNow = 1;


static void CountSteps(float steps)
{
    g_wholeSteps += steps + 0.0001f; // 60 pictures a second are one step each
    g_stepsNow = (int)g_wholeSteps;
    g_wholeSteps -= g_stepsNow;
    if (g_wholeSteps < 0.01f)
        g_wholeSteps = 0.0f;
}

float PortGetSteps() { return g_timing.GetElapsed() / PORT_STEP_TIME; }
int PortGetWholeSteps() { return g_stepsNow; }
float PortGetStepPower(float factor) { return powf(factor, PortGetSteps()); }

// What is followed moved in the picture before this one.
float PortFollow(float behind, float moved, float factor)
{
    float left = 1.0f - factor;
    if (left <= 0.0f)
        return 0.0f;
    float power = powf(left, g_portStepsBefore);
    return power * behind - moved / g_portStepsBefore * left * (1.0f - power) / factor;
}

// FUNCTION: SPEL 0x004777e0")
patch_source(engine/tmg_main.cpp "void Timing::Update()
{
    LARGE_INTEGER counter;" "static void CountSteps(float steps);
static float g_portStepsBefore = 1.0f;

void Timing::Update()
{
    LARGE_INTEGER counter;
    g_portStepsBefore = PortGetSteps();")
patch_source(engine/tmg_main.cpp "    if (g_elapsedIndex >= ELAPSED_COUNT)
        g_elapsedIndex = 0;
}" "    if (g_elapsedIndex >= ELAPSED_COUNT)
        g_elapsedIndex = 0;
    CountSteps(PortGetSteps());
}")
patch_source(engine/camera.h "    T_ARRAY<D3DMATRIX> m_followMatrices;" "    T_ARRAY<D3DMATRIX> m_followMatrices;
    Vector3 m_lastWanted; // where it would have been in the picture before, without the damping")
patch_source(engine/cam_main.cpp "#include \"object3d.h\"" "#include \"object3d.h\"
#include \"timing.h\"")
patch_source(engine/cam_main.cpp "    m_followIndex = 0;
    m_followPositions.Allocate(5);" "    m_followIndex = 0;
    m_lastWanted = g_noOffset;
    m_followPositions.Allocate(5);")
patch_source(engine/cam_main.cpp "        if (m_dampening == 1)
        {
            Log(\"DAMPENING is ON.\\n\");
            difference = m_position - m_lastPosition;
            Vector3 offset;
            offset = RotateVector(difference, TransposeMatrix(g_objectTypes[m_targetLockType].m_matrix));
            local = offset * m_dampeningFactor;
            world = RotateVector(local, g_objectTypes[m_targetLockType].m_matrix);
            m_position = world + m_lastPosition;
        }" "        Vector3 wanted = m_position;
        if (m_dampening == 1)
        {
            D3DMATRIX back = TransposeMatrix(g_objectTypes[m_targetLockType].m_matrix);
            Vector3 behind = RotateVector(m_lastPosition - m_lastWanted, back);
            Vector3 moved = RotateVector(wanted - m_lastWanted, back);
            local.x = PortFollow(behind.x, moved.x, m_dampeningFactor.x);
            local.y = PortFollow(behind.y, moved.y, m_dampeningFactor.y);
            local.z = PortFollow(behind.z, moved.z, m_dampeningFactor.z);
            world = RotateVector(local, g_objectTypes[m_targetLockType].m_matrix);
            m_position = world + wanted;
        }
        m_lastWanted = wanted;")
patch_source(game/ai_main.cpp "    g_objects[object].m_sideSpeed *= 0.95f;
    g_objects[object].m_upSpeed *= 0.95f;
    g_objects[object].m_speed *= 0.95f;" "    float part = PortGetStepPower(0.95f);
    g_objects[object].m_sideSpeed *= part;
    g_objects[object].m_upSpeed *= part;
    g_objects[object].m_speed *= part;")
patch_source(game/tob_main.cpp "int HandleType10(int object);" "#include \"../engine/timing.h\"
int HandleType10(int object);")
patch_source(game/tob_main.cpp "    g_objects[object].GetVelocity() *= 0.9f;
    g_objects[object].m_turnSpeed *= 0.9f;" "    g_objects[object].GetVelocity() *= PortGetStepPower(0.9f);
    g_objects[object].m_turnSpeed *= PortGetStepPower(0.9f);")
patch_source(game/tob_type21.cpp "#include \"../engine/object.h\"" "#include \"../engine/object.h\"
#include \"../engine/timing.h\"")
patch_source(game/tob_type21.cpp "    g_objects[object].GetVelocity() *= 0.95f;
    g_objects[object].m_turnSpeed *= 0.95f;" "    g_objects[object].GetVelocity() *= PortGetStepPower(0.95f);
    g_objects[object].m_turnSpeed *= PortGetStepPower(0.95f);")
patch_source(game/par_mail.cpp "    m_speed.x *= 0.99f;
    m_speed.z *= 0.99f;" "    m_speed.x *= powf(0.99f, time * 60.0f);
    m_speed.z *= powf(0.99f, time * 60.0f);")
patch_source(game/gfx_wolk.cpp "    GrowCloud(index);
    FadeCloud(index);
    Vector3 speed = g_cloudTable[CheckCloudIndex(index)].m_speed;
    g_cloudTable[CheckCloudIndex(index)].m_speed *= 0.9f;" "    Vector3 speed(0.0f, 0.0f, 0.0f);
    for (int step = PortGetWholeSteps(); step > 0; step--)
    {
        GrowCloud(index);
        FadeCloud(index);
        speed += g_cloudTable[CheckCloudIndex(index)].m_speed;
        g_cloudTable[CheckCloudIndex(index)].m_speed *= 0.9f;
    }")
patch_source(game/gfx_wolk.cpp "m_life = 4.0f / g_timing.GetElapsed();" "m_life = 4.0f / PORT_STEP_TIME;")
patch_source(game/gfx_wolk.cpp "if (++g_cloudTable[CheckCloudIndex(i)].m_age >=" "if ((g_cloudTable[CheckCloudIndex(i)].m_age += PortGetWholeSteps()) >=")
patch_source(game/gfx_skid.cpp "int life = (int)(20.0f / g_timing.GetElapsed());" "int life = (int)(20.0f / PORT_STEP_TIME);")
patch_source(game/gfx_skid.cpp "            g_skidMarkTable[CheckSkidIndex(i)].m_age++;" "            if (!PortGetWholeSteps())
                continue;
            g_skidMarkTable[CheckSkidIndex(i)].m_age += PortGetWholeSteps();")
patch_source(game/gfx_skid.cpp "        ContinueSkidMark(g_currentSkidMark, object, skid);" "        if (PortGetWholeSteps())
            ContinueSkidMark(g_currentSkidMark, object, skid);")
patch_source(game/gfx_flag.cpp "g_flag.m_frameCount = (int)(2.0f / g_timing.GetElapsed());" "g_flag.m_frameCount = (int)(2.0f / PORT_STEP_TIME);")
patch_source(game/gfx_flag.cpp "    g_flag.m_frame++;
    if (g_flag.m_frame >= g_flag.m_frameCount)
        g_flag.m_frame = 0;" "    g_flag.m_frame = (g_flag.m_frame + PortGetWholeSteps()) % g_flag.m_frameCount;")
patch_source(game/ev_g_ovr.cpp "int g_orbitAngleStep = 0;" "int g_orbitAngleStep = 0;
static float g_orbitTurned = 0.0f;")
patch_source(game/ev_g_ovr.cpp "    g_orbitAngle = -1024;" "    g_orbitAngle = -1024;
    g_orbitTurned = 0.0f;")
patch_source(game/ev_g_ovr.cpp "    g_orbitAngle += g_orbitAngleStep;" "    g_orbitTurned += 4096.0f / 8.0f * g_timing.GetElapsed();
    g_orbitAngle = -1024 + (int)g_orbitTurned;")
# The paths: trains, helicopters, planes and the camera of the start. Their step has a part now.
patch_source(game/paths.h "    int m_step;" "    float m_step;")
patch_source(game/paths.h "// Something that moves along a path." "#include \"../engine/timing.h\"

// Something that moves along a path.")
patch_source(game/paths.h "GetPathPosition(int index, int stepCount, int step," "GetPathPosition(int index, int stepCount, float step,")
patch_source(game/pth_main.cpp "GetPathPosition(int index, int stepCount, int step," "GetPathPosition(int index, int stepCount, float step,")
patch_source(game/pth_main.cpp "    int point = step / pieceSteps;" "    int point = (int)(step / pieceSteps);")
patch_source(game/pth_main.cpp "    int pieceStep = step - point * pieceSteps;" "    float pieceStep = step - point * pieceSteps;")
patch_source(game/pth_main.cpp "        pieceSteps = pieceStep + 1;" "        pieceSteps = (int)pieceStep + 1;")
patch_source(game/pth_main.cpp "float BlendPath(float* values, int step, int stepCount);" "float BlendPath(float* values, float step, int stepCount);")
patch_source(game/pth_main.cpp "float BlendPath(float* values, int step, int stepCount)
{" "float BlendPath(float* values, float step, int stepCount)
{")
patch_source(game/pth_main.cpp "224, SOURCE, step, stepCount);" "224, SOURCE, (int)step, stepCount);")
patch_source(game/pth_main.cpp "m_time * 0.001f / g_timing.GetElapsed());" "m_time * 0.001f / PORT_STEP_TIME);")
patch_source(game/pth_trfc.cpp "(int)(time / g_timing.GetElapsed());" "(int)(time / PORT_STEP_TIME);")
patch_source(game/pth_cam.cpp "    int step = state->m_step % state->m_stepCount;" "    float step = fmodf(state->m_step, (float)state->m_stepCount);")
patch_source(game/pth_cam.cpp "MoveToPlayer(0.1f)" "MoveToPlayer(1.0f - PortGetStepPower(0.9f))")
foreach(path cam heli plane rond train trfc)
    patch_source(game/pth_${path}.cpp "state->m_step++;" "state->m_step += PortGetSteps();")
endforeach()
patch_source(game/pth_heli.cpp "m_angle += 512.0f;" "m_angle += 512.0f * PortGetSteps();")
patch_source(game/pth_heli.cpp "m_pitch += 512.0f;" "m_pitch += 512.0f * PortGetSteps();")

# In a browser the page calls the game for every picture, so the game can't wait in a loop: web/host.cpp waits for it.
if(EMSCRIPTEN)
    patch_source(game/gm_main.cpp "    switch (g_pauseMode)
    {
    case 1:
        WaitForKey();
        break;
    case 2:
        AskToQuit();
        break;
    }
" "    g_pausedVolume = volume;
}

void PortEndPause()
{
    int timers[3] = {0, 3, 11};
    int volume = g_pausedVolume;
    int i;
")
    patch_source(game/gm_main.cpp "// The time that the game waits does not count, and there is no sound.
" "static int g_pausedVolume;
")
    patch_source(game/gm_main.cpp "        HandlePause();
        g_pauseMode = 0;" "        HandlePause();")
    patch_source(game/gm_main.cpp "            while (IsKeyDown('M'))
                ;" "            if (IsKeyDown('M'))
                PortReleaseKeys();")
    patch_source(game/gm_main.cpp "        while (IsKeyDown('D'))
            ;" "        if (IsKeyDown('D'))
                PortReleaseKeys();")
    patch_source(game/ev_finis.cpp "    while (IsKeyDown(VK_ESCAPE) || IsKeyDown(VK_RETURN) || IsKeyDown(VK_SPACE))
        ;" "    if (IsKeyDown(VK_ESCAPE) || IsKeyDown(VK_RETURN) || IsKeyDown(VK_SPACE))
                PortReleaseKeys();")
    patch_source(game/ai_racer.cpp "        while (IsKeyDown(VK_F11))
            ;" "        if (IsKeyDown(VK_F11))
                PortReleaseKeys();")
    patch_source(game/cm_look.cpp "        while (IsKeyDown('U'))
        {
        }" "        if (IsKeyDown('U'))
                PortReleaseKeys();")
endif()

# All files of the game, in the order of the original: the constructors of global objects run in that order, and some
# need what another one made. The place of a file is the middle one of its addresses, as in tools/build/build.py.
file(GLOB_RECURSE GAME_FILES CONFIGURE_DEPENDS RELATIVE ${ORIGINAL_SRC} ${ORIGINAL_SRC}/*.cpp)
set(PLACES)
foreach(file IN LISTS GAME_FILES)
    file(STRINGS ${ORIGINAL_SRC}/${file} addresses REGEX "^// FUNCTION: SPEL 0x[0-9a-f]+")
    list(TRANSFORM addresses REPLACE "^// FUNCTION: SPEL 0x([0-9a-f]+).*" "\\1")
    list(SORT addresses)
    list(LENGTH addresses count)
    set(place 0)
    if(count)
        math(EXPR middle "${count} / 2")
        list(GET addresses ${middle} place)
    endif()
    list(APPEND PLACES "${place} ${file}")
endforeach()
list(SORT PLACES)
list(TRANSFORM PLACES REPLACE "^[^ ]+ " "" OUTPUT_VARIABLE GAME_FILES)
game_sources(GAME_SOURCES ${GAME_FILES})

add_library(game OBJECT ${GAME_SOURCES})
target_include_directories(game PRIVATE ${GAME_TREE} compat compat/linux)
# The original reads one type as another in many places, now and then asks whether "this" is NULL, and has the maths
# of the x87 processor. Some loops read one item past the end of an array before they look at the index; GCC would leave
# out that look.
if(NOT EMSCRIPTEN)
    target_compile_options(game PRIVATE -mfpmath=387)
endif()
target_compile_options(game PRIVATE -fno-strict-aliasing -fno-delete-null-pointer-checks
    $<$<CXX_COMPILER_ID:GNU>:-fno-aggressive-loop-optimizations> -fwrapv
    "SHELL:-include \"${CMAKE_CURRENT_SOURCE_DIR}/compat/vc6.h\""
    -Wno-unknown-pragmas -Wno-unused-result -Wno-deprecated)
# These two keep functions of all kinds as void*.
set_source_files_properties(${GAME_TREE}/davi_script/builtins.cpp ${GAME_TREE}/game/script.cpp
    PROPERTIES COMPILE_OPTIONS "-fpermissive;-w")

if(EMSCRIPTEN)
    include(web/web.cmake)
    return()
endif()

# SDL3: the installed one if there is one for 32-bit programs, else its source.
option(PORT_SYSTEM_SDL "Use the SDL3 of the system" OFF)
if(PORT_SYSTEM_SDL)
    find_package(SDL3 REQUIRED CONFIG)
else()
    include(FetchContent)
    set(SDL_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL_STATIC ON CACHE BOOL "" FORCE)
    set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
    # Only for programs that send fake key presses.
    set(SDL_X11_XTEST OFF CACHE BOOL "" FORCE)
    set(SDL_INSTALL OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(SDL3
        URL https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-3.4.22.tar.gz
        URL_HASH SHA256=60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427
    )
    FetchContent_MakeAvailable(SDL3)
endif()

# What stands in for Windows and DirectX.
add_library(platform STATIC platform/direct3d.cpp platform/directdraw.cpp platform/directinput.cpp
    platform/directsound.cpp platform/files.cpp platform/mixer.cpp platform/renderer.cpp platform/settings.cpp platform/window.cpp
    platform/windows.cpp)
target_include_directories(platform PUBLIC compat/linux)
target_compile_options(platform PRIVATE -Wall)
target_link_libraries(platform PUBLIC SDL3::SDL3)

add_executable(vakantieracer main.cpp $<TARGET_OBJECTS:game>)
target_link_libraries(vakantieracer PRIVATE platform)

enable_testing()
add_executable(platform_tests tests/tests.cpp)
target_link_libraries(platform_tests PRIVATE platform)
add_test(NAME platform COMMAND platform_tests)
