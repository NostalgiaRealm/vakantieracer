// The settings of the program's window. Original file: RED\Game\prog\gm_body.cpp.
// The skelet names come from the messages below, the other names are ours.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include <windows.h>
#include <io.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "../dxdraw/filepath.h"
#include "../dxdraw/inifile.h"
#include "../dxdraw/initlib.h"
#include "../dxdraw/pal.h"
#include "../dxdraw/surface.h"
#include "gm_body.h"
#include "gm_config.h"
#include "lan_main.h"
#include "settings.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\gm_body.cpp"
#define ALREADY_CALLED "%s(%d) - Function: %s - Unable to adjust settings, 'skelet2d_init' already called.\n"

void ForceSoftware(int isForced);                                             // 0x0048dd20
void SetWindowed(bool isWindowed);                                            // 0x00491430
void CloseDirectDraw();                                                       // 0x00491510
int SetVariable(int variable, int value, int add);                            // 0x00491800
void ClearScreen(int screen, int color);                                      // 0x00492390
int InitDirectDraw(HINSTANCE instance, int show, const char* className, const char* title); // 0x004929e0
int OpenArchive(const char* listPath, const char* archivePath);               // 0x004931a0
void CloseArchive();                                                          // 0x00493870
int LoadPalette(const char* path, int isShown);                               // 0x00494210
void SetPixelFormat(int format);                                              // 0x00496c40
void SetDarkColors(int isDark);                                               // 0x00496c50
int MakeDriverList(int count);                                                // 0x0049a640
void AddUserDriver(GUID* guid, const char* description, const char* name);    // 0x0049a6c0
void SetNoCdromText(const char* text);                                        // 0x0049ab90
void FindCdrom(const char* folder, const char* name);                         // 0x0049abd0
int HandleMessages2();                                                        // 0x0049ad80

extern unsigned char g_cdromDrive; // 0x00590908

// The members lie at odd addresses, so the record is packed.
#pragma pack(push, 1)
struct Settings
{
    int m_resolution;
    char m_programName[33];
    char m_indexFilename[16];
    char m_imageFilename[16];
    int m_mouseType;
    int m_sound;
    int m_soundBuffers;
    char m_lowPalette[16];
    char m_highPalette[16];
    int m_showPalette;
    int m_initialised;
    int m_renderfocus;
    int m_unk0x7d;
    int m_unk0x81;
    int m_unk0x85;
    int m_debug;
    int m_windowed;
    int m_driver;      // the number of the DirectDraw driver
    GUID m_driverGuid; // another driver, that the settings name
    char m_driverName[200];
};
#pragma pack(pop)

// GLOBAL: SPEL 0x004f9fc8
Settings g_settings = {
    0, "Davilex Game", "Resource.ind", "Resource.img", 1, 1, 60, "Pallow.pcx", "Palhigh.pcx",
    0, 0, 2, // m_renderfocus
};

// GLOBAL: SPEL 0x0054b760
void* g_instance = 0;

// Nothing writes it, so it is an empty text.
// GLOBAL: SPEL 0x0054b764
char g_unk0x0054b764[4] = {0};

// FUNCTION: SPEL 0x00433d30
void skelet2d_set_resolution(int value)
{
    if (g_settings.m_initialised == 1)
        FatalError(ALREADY_CALLED, SOURCE, 67, "skelet2d_set_resolution()");
    g_settings.m_resolution = value;
}

// FUNCTION: SPEL 0x00433d70
int GetResolution()
{
    return g_settings.m_resolution;
}

// A name of 31 characters keeps what was in [31]: the original ends the text one place too far.
// FUNCTION: SPEL 0x00433d80
void skelet2d_set_program_name(const char* name)
{
    if (g_settings.m_initialised == 1)
        FatalError(ALREADY_CALLED, SOURCE, 91, "skelet2d_set_program_name()");
    strncpy(g_settings.m_programName, name, 31);
    g_settings.m_programName[32] = 0;
}

// FUNCTION: SPEL 0x00433dc0
char*GetProgramName()
{
    return g_settings.m_programName;
}

// FUNCTION: SPEL 0x00433dd0
void skelet2d_set_image_filename(const char* name)
{
    if (g_settings.m_initialised == 1)
        FatalError(ALREADY_CALLED, SOURCE, 115, "skelet2d_set_image_filename()");
    strncpy(g_settings.m_imageFilename, name, 8);
    strcpy(g_settings.m_indexFilename, g_settings.m_imageFilename);
    g_settings.m_imageFilename[9] = 0;
    g_settings.m_indexFilename[9] = 0;
    strcat(g_settings.m_imageFilename, ".img");
    strcat(g_settings.m_indexFilename, ".ind");
}

// FUNCTION: SPEL 0x00433e80
char*GetImageFilename()
{
    return g_settings.m_imageFilename;
}

// FUNCTION: SPEL 0x00433e90
void skelet2d_set_mouse_type(int value)
{
    if (g_settings.m_initialised == 1)
        FatalError(ALREADY_CALLED, SOURCE, 145, "skelet2d_set_mouse_type()");
    if (value < 1 || value > 2)
        FatalError("%s(%d) - Function: %s - Illegal mouse type %d. Legal values are in the range [%d..%d].\n",
                   SOURCE, 150, "skelet2d_set_mouse_type()", value, 1, 2);
    g_settings.m_mouseType = value;
}

// FUNCTION: SPEL 0x00433ef0
int GetMouseType()
{
    return g_settings.m_mouseType;
}

// FUNCTION: SPEL 0x00433f00
void skelet2d_set_sound(int value)
{
    if (value < 0 || value > 1)
        FatalError("%s(%d) - Function: %s - Illegal sound setting %d. Legal values are %d and %d.\n",
                   SOURCE, 181, "skelet2d_set_sound()", value, 0, 1);
    g_settings.m_sound = value;
}

// FUNCTION: SPEL 0x00433f40
int GetSound()
{
    return g_settings.m_sound;
}

// FUNCTION: SPEL 0x00433f50
void skelet2d_set_sound_buffers(int value)
{
    if (g_settings.m_initialised == 1)
        FatalError(ALREADY_CALLED, SOURCE, 204, "skelet2d_set_sound_buffers()");
    g_settings.m_soundBuffers = value;
}

// FUNCTION: SPEL 0x00433f90
int GetSoundBuffers()
{
    return g_settings.m_soundBuffers;
}

// FUNCTION: SPEL 0x00433fa0
void SetUnk0x7d(int value)
{
    g_settings.m_unk0x7d = value;
}

// FUNCTION: SPEL 0x00433fb0
int GetUnk0x7d()
{
    return g_settings.m_unk0x7d;
}

// FUNCTION: SPEL 0x00433fc0
void SetUnk0x81(int value)
{
    g_settings.m_unk0x81 = value;
}

// FUNCTION: SPEL 0x00433fd0
int GetUnk0x81()
{
    return g_settings.m_unk0x81;
}

// FUNCTION: SPEL 0x00433fe0
void SetUnk0x85(int value)
{
    g_settings.m_unk0x85 = value;
}

// FUNCTION: SPEL 0x00433ff0
int GetUnk0x85()
{
    return g_settings.m_unk0x85;
}

// FUNCTION: SPEL 0x00434000
void skelet2d_set_palette_filename(const char* low, const char* high)
{
    if (g_settings.m_initialised == 1)
        FatalError(ALREADY_CALLED, SOURCE, 293, "skelet2d_set_palette_filename()");
    strncpy(g_settings.m_lowPalette, low, 12);
    strncpy(g_settings.m_highPalette, high, 12);
}

// FUNCTION: SPEL 0x00434050
char*GetLowPalette()
{
    return g_settings.m_lowPalette;
}

// FUNCTION: SPEL 0x00434060
void skelet2d_set_show_palette(int value)
{
    if (g_settings.m_initialised == 1)
        FatalError(ALREADY_CALLED, SOURCE, 317, "skelet2d_set_show_palette()");
    if (value < 0 || value > 1)
        FatalError("%s(%d) - Function: %s - Illegal show setting %d. Legal values are %d and %d.\n",
                   SOURCE, 322, "skelet2d_set_show_palette()", value, 0, 1);
    g_settings.m_showPalette = value;
}

// FUNCTION: SPEL 0x004340c0
int GetShowPalette()
{
    return g_settings.m_showPalette;
}

// FUNCTION: SPEL 0x004340d0
void skelet2d_set_debug(int value)
{
    if (g_settings.m_initialised == 1)
        FatalError(ALREADY_CALLED, SOURCE, 343, "skelet2d_set_debug()");
    if (value != 0 && value != 1)
        FatalError("%s(%d) - Function: %s - Illegal debug setting %d. Legal values are %d and %d.\n",
                   SOURCE, 348, "skelet2d_set_debug()", value, 0, 1);
    g_settings.m_debug = value;
}

// FUNCTION: SPEL 0x00434130
int GetDebug()
{
    return g_settings.m_debug;
}

// FUNCTION: SPEL 0x00434140
void skelet2d_set_windowed(int value)
{
    if (g_settings.m_initialised == 1)
        FatalError(ALREADY_CALLED, SOURCE, 368, "skelet2d_set_windowed()");
    if (value != 0 && value != 1)
        FatalError("%s(%d) - Function: %s - Illegal debug setting %d. Legal values are %d and %d.\n",
                   SOURCE, 373, "skelet2d_set_windowed()", value, 0, 1);
    g_settings.m_windowed = value;
}

// FUNCTION: SPEL 0x004341a0
int GetWindowed()
{
    return g_settings.m_windowed;
}

// FUNCTION: SPEL 0x004341b0
void skelet2d_set_renderfocus(int value)
{
    if (g_settings.m_initialised == 1)
        FatalError(ALREADY_CALLED, SOURCE, 395, "skelet2d_set_renderfocus()");
    switch (value)
    {
    case 0:
        g_settings.m_renderfocus = 1;
        break;
    case 1:
        g_settings.m_renderfocus = 2;
        break;
    default:
        FatalError("%s(%d) - Function: %s - Illegal parameter %d.\n", SOURCE, 407, "skelet2d_set_renderfocus()", value);
    }
}

// FUNCTION: SPEL 0x00434220
int GetRenderfocus()
{
    return g_settings.m_renderfocus;
}

// FUNCTION: SPEL 0x00434230
void SetDriver()
{
    if (g_settings.m_driver == -1 || g_settings.m_driver > 0)
    {
        SetVariable(2, 4, 0);
        MakeDriverList(100);
        AddUserDriver(&g_settings.m_driverGuid, g_settings.m_driverName, g_unk0x0054b764);
    }
}

// Gives 0 for the first two resolutions and 1 for the others. That 0 stands for 256 colors is likely.
// FUNCTION: SPEL 0x00434270
int skelet_set_resolutie()
{
    int isHighColor = 0;
    Log("set xvga vars allowmodex\n");
    SetVariable(1, 0x40, 1);
    Log("set xvga vars RESOLUTION\n");
    switch (g_settings.m_resolution)
    {
    case 0:
        SetVariable(2, 0, 0);
        SetVariable(0, 0, 0);
        break;
    case 1:
        SetVariable(2, 0, 0);
        SetVariable(0, 3, 0);
        break;
    case 2:
        SetVariable(2, 0, 0);
        SetVariable(0, 9, 0);
        isHighColor = 1;
        break;
    case 5:
        SetVariable(2, 0, 0);
        SetVariable(0, 6, 0);
        ForceSoftware(1);
        isHighColor = 1;
        break;
    case 6:
        SetVariable(2, 1, 0);
        SetVariable(0, 6, 0);
        isHighColor = 1;
        g_settings.m_renderfocus = 1;
        SetDriver();
        break;
    case 3:
        SetVariable(2, 1, 0);
        SetVariable(0, 9, 0);
        isHighColor = 1;
        g_settings.m_renderfocus = 1;
        SetDriver();
        break;
    case 4:
        SetVariable(2, 1, 0);
        SetVariable(0, 10, 0);
        isHighColor = 1;
        g_settings.m_renderfocus = 1;
        SetDriver();
        break;
    case 7:
        SetVariable(2, 1, 0);
        SetVariable(0, 11, 0);
        isHighColor = 1;
        g_settings.m_renderfocus = 1;
        SetDriver();
        break;
    case 8:
        SetVariable(2, 1, 0);
        SetVariable(0, 12, 0);
        isHighColor = 1;
        g_settings.m_renderfocus = 1;
        SetDriver();
        break;
    case 9:
        SetVariable(2, 1, 0);
        SetVariable(0, 13, 0);
        isHighColor = 1;
        g_settings.m_renderfocus = 1;
        SetDriver();
        break;
    default:
        FatalError("%s(%d) - Function: %s - Illegal resolution %d.\n", SOURCE, 552, "skelet_set_resolutie",
                   g_settings.m_resolution);
    }
    return isHighColor;
}

// FUNCTION: SPEL 0x00434400
void skelet2d_init_2d_lib(void* instance, int show)
{
    if (g_gamma)
        SetDarkColors(1);
    if (GetWindowed())
        SetWindowed(1);
    Log("init xvga lib\n");
    if (!InitDirectDraw((HINSTANCE)instance, show, "Davilex Entertainment", g_settings.m_programName))
    {
        Log("error : couldn't initialize program\n");
        FatalError("%s(%d) : Function: %s - 'init_xvga_lib' failed.\n", SOURCE, 581, "skelet2d_init_2d_lib()");
    }
    g_instance = instance;
}

// Only the log tells whether the size of the file is right.
// FUNCTION: SPEL 0x00434480
void CheckCdFile(int size, const char* name)
{
    char path[260];
    _finddata_t file;

    sprintf(path, "x:\\%s", name);
    path[0] = g_cdromDrive;
    Log("[Looking for file:[%s] and path [%s]]\n", name, path);
    long handle = _findfirst(path, &file);
    if (handle == -1)
        Log("[Check file not found]\n");
    else
    {
        Log("[%s file info]\n\n", name);
        Log("\nRDO HID SYS ARC  FILE         DATE %25c SIZE\n", ' ');
        Log("--- --- --- ---  ----         ---- %25c ----\n", ' ');
        Log(file.attrib & _A_RDONLY ? " Y  " : " N  ");
        Log(file.attrib & _A_SYSTEM ? " Y  " : " N  ");
        Log(file.attrib & _A_HIDDEN ? " Y  " : " N  ");
        Log(file.attrib & _A_ARCH ? " Y  " : " N  ");
        Log(" %-12s %.24s  %9ld\n", file.name, ctime(&file.time_write), file.size);
        if (size == file.size)
            Log("[CD check succeeded\n]");
        else
            Log("[CD check failed\n]");
    }
    _findclose(handle);
}

// FUNCTION: SPEL 0x004345e0
void InitFiles()
{
    char index[260];
    char image[260];
    char name[256];

    SetNoCdromText(GET_TEXT(32));
    FindCdrom("\\DATA", "rcs.img");
    Log("init fileio\n");
    OpenArchive(ResolvePath(index, g_settings.m_indexFilename), ResolvePath(image, g_settings.m_imageFilename));
    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    unsigned int size = read_ini_value_setting("CDCHECK", "SIZE");
    read_ini_string_setting("CDCHECK", "NAME", name, 199);
    if (size > 0 && strlen(name) > 0)
    {
        Log("[Checking cdrom]\n");
        CheckCdFile(size, name);
    }
    else
        Log("[Not checking cdrom]\n");
}

// FUNCTION: SPEL 0x004346f0
void FUN_004346f0()
{
}

// FUNCTION: SPEL 0x00434700
void FUN_00434700()
{
}

// The second message names the wrong palette.
// FUNCTION: SPEL 0x00434710
void LoadPalettes()
{
    switch (g_settings.m_resolution)
    {
    case 0:
    case 1:
    case 2:
    case 5:
        LoadPalette(g_settings.m_lowPalette, 1);
        Log("loading lowres pallet %s\n", g_settings.m_lowPalette);
        break;
    case 3:
    case 4:
        LoadPalette(g_settings.m_highPalette, 1);
        Log("loading hires pallet %s\n", g_settings.m_lowPalette);
        break;
    }
    Log("Locking Pallette\n");
    SetPaletteColors(g_palette, 0, 255);
    SetPaletteFlags(g_palette, 0, 255, 0x40, 1);
}

// FUNCTION: SPEL 0x004347b0
void LoadSkeletSettings(const char* section)
{
    char text[32];
    char text2[32];
    char line[256];

    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    int stage = read_ini_value_setting("ETAPPE", "ETAPPE");
    set_ini_filename(g_configFiles.Find(section)->c_str());
    skelet2d_set_resolution(read_ini_value_setting("PROGRAM", "RESOLUTION"));
    read_ini_string_setting("PROGRAM", "NAME", text, 31);
    skelet2d_set_program_name(text);
    skelet2d_set_renderfocus(read_ini_value_setting("PROGRAM", "FOCUS"));
    skelet2d_set_windowed(read_ini_value_setting("PROGRAM", "WINDOWED"));
    skelet2d_set_mouse_type(read_ini_value_setting("MOUSE", "TYPE"));
    skelet2d_set_sound_buffers(read_ini_value_setting("SOUND", "BUFFERS"));
    skelet2d_set_sound(read_ini_value_setting("SOUND", "ON"));
    SetUnk0x7d(read_ini_value_setting("SOUND", "MUSICVOLUME"));
    SetUnk0x81(read_ini_value_setting("SOUND", "SFXVOLUME"));
    SetUnk0x85(read_ini_value_setting("SOUND", "POLICEVOLUME"));
    read_ini_string_setting("IMG", "RCSFILE", text, 31);
    skelet2d_set_image_filename(text);

    // The palettes of the stage.
    sprintf(text2, "etappe%d", stage);
    read_ini_string_setting("PALET", text2, line, 199);
    if (get_ini_arguments_online(line, 0) != 2)
        FatalError("(load_palette_info) %s(%d) : Invalid number of arguments for palets", SOURCE, 808);
    get_ini_argument_string(0, text, 12);
    get_ini_argument_string(1, text2, 12);
    skelet2d_set_palette_filename(text, text2);
    Log("etappe nummer for palet = %d (%s) (%s)\n", stage, text, text2);
    skelet2d_set_show_palette(read_ini_value_setting("PALET", "SHOW"));
    skelet2d_set_debug(read_ini_value_setting("HELPDESK", "DEBUGON"));

    read_ini_string_setting("DIRECTX", "INDEX", line, 199);
    get_ini_arguments_online(line, 0);
    g_settings.m_driver = get_ini_argument_value(0);
    read_ini_string_setting("DIRECTX", "NAME", g_settings.m_driverName, 199);
    read_ini_string_setting("DIRECTX", "GUID", line, 199);
    if (strlen(line) > 0)
    {
        get_ini_arguments_online(line, 0);
        g_settings.m_driverGuid.Data1 = get_ini_argument_value(0);
        g_settings.m_driverGuid.Data2 = get_ini_argument_value(1);
        g_settings.m_driverGuid.Data3 = get_ini_argument_value(2);
        g_settings.m_driverGuid.Data4[0] = get_ini_argument_value(3);
        g_settings.m_driverGuid.Data4[1] = get_ini_argument_value(4);
        g_settings.m_driverGuid.Data4[2] = get_ini_argument_value(5);
        g_settings.m_driverGuid.Data4[3] = get_ini_argument_value(6);
        g_settings.m_driverGuid.Data4[4] = get_ini_argument_value(7);
        g_settings.m_driverGuid.Data4[5] = get_ini_argument_value(8);
        g_settings.m_driverGuid.Data4[6] = get_ini_argument_value(9);
        g_settings.m_driverGuid.Data4[7] = get_ini_argument_value(10);
    }
}

// FUNCTION: SPEL 0x00434af0
void skelet2d_init(void* instance, int show)
{
    int isHighColor = skelet_set_resolutie();
    skelet2d_init_2d_lib(instance, show);
    if (isHighColor)
        SetPixelFormat(1);
    InitFiles();
    FUN_004346f0();
    Log("handle win msg\n");
    HandleMessages2();
    FUN_00434700();
    if (g_settings.m_showPalette == 1)
    {
        Log("Flipping pages\n");
        ShowBackScreen();
    }
    g_settings.m_initialised = 1;
}

// FUNCTION: SPEL 0x00434b60
void CloseSkelet()
{
    if (g_settings.m_sound)
        Log("Stopping all sounds\n");
    Log("Clear screen on exit\n");
    if (!g_frontSurface->IsLost())
    {
        ClearScreen(g_settings.m_renderfocus, 0);
        ShowBackScreen();
        ClearScreen(g_settings.m_renderfocus, 0);
        ShowBackScreen();
    }
    Log("Exit fileio\n");
    CloseArchive();
    Log("Exit xvga lib\n");
    CloseDirectDraw();
}
