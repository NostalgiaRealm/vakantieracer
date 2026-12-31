// The controls of the player and the mouse. Original file: RED\Game\prog\input.CPP. From
// Controls::Shutdown on the functions lie between it and console.cpp, so the file is a guess there.
// The names are ours, except those of the actions and the commands.
#include <iostream>

// GLOBAL: SPEL 0x00563949
// _Ios_init

// GLOBAL: SPEL 0x00563948
// _Wios_init

#include <math.h>
#include <string.h>
#include <windows.h>

#include "../davisupportlib/format.h"
#include "../dxdraw/inifile.h"
#include "../dxdraw/initlib.h"
#include "../engine/object.h"
#include "../engine/timing.h"
#include "controls.h"
#include "events.h"
#include "gm_config.h"
#include "plr_car.h"

// The input library itself is compiled without this. So m_deviceButtonCount of a joystick is three bytes
// lower here than there, also in the original, and the number of buttons is read wrong.
#pragma pack(push, 1)
#include "../inputlib/cinputmanager.h"
#pragma pack(pop)

extern HWND g_window; // 0x0058b46c

#define SOURCE "D:\\Work\\RED\\Game\\prog\\input.CPP"

// How fast the keyboard steers: FAST_RATE up to LOW_SPEED, SLOW_RATE from HIGH_SPEED on.
// GLOBAL: SPEL 0x004e0800
const float SLOW_RATE = 0.5f;

// GLOBAL: SPEL 0x004e0804
const float FAST_RATE = 1.1f;

// GLOBAL: SPEL 0x004e0808
const float LOW_SPEED = 5.0f;

// GLOBAL: SPEL 0x004e080c
const float HIGH_SPEED = 75.0f;

// The names of the actions in the settings of the controls.
// GLOBAL: SPEL 0x00502304
const char* g_leftAction = "CarLeft";

// GLOBAL: SPEL 0x00502308
const char* g_rightAction = "CarRight";

// GLOBAL: SPEL 0x0050230c
const char* g_forwardAction = "CarForward";

// GLOBAL: SPEL 0x00502310
const char* g_backwardAction = "CarBackward";

// GLOBAL: SPEL 0x00502314
const char* g_turboAction = "CarTurbo";

// GLOBAL: SPEL 0x00502318
const char* g_hornAction = "CarHorn";

// GLOBAL: SPEL 0x0050231c
const char* g_handbrakeAction = "CarHandbrake";

// GLOBAL: SPEL 0x00563944
float g_rateDecrease = (FAST_RATE - SLOW_RATE) / (HIGH_SPEED - LOW_SPEED);

// GLOBAL: SPEL 0x0056394c
Controls* g_controls = 0;

// SYNTHETIC: SPEL 0x00451280
// $CRT_CPP_Initializer

// It lies between anm_type.cpp and input.CPP, so the file is a guess.
// FUNCTION: SPEL 0x00451370
Controls::Controls()
{
    g_controls = 0;
    m_kind = -1;
}

// FUNCTION: SPEL 0x004513a0
Controls* GetControls()
{
    if (!g_controls)
    {
        g_controls = new Controls;
        if (!g_controls)
            FatalError("%s (%d) Could not allocate Inputmanager!", SOURCE, 83);
    }
    return g_controls;
}

// The game keeps the codes of Windows for the keys, the input library has names for them.
// FUNCTION: SPEL 0x004513f0
std::string Controls::GetKeyName(int key)
{
    bool isFound = false;
    struct
    {
        int m_key;
        char m_name[32];
    } keys[106] = {
        {VK_ESCAPE, "CM_KEYB_ESC"},
        {'1', "CM_KEYB_1"},
        {'2', "CM_KEYB_2"},
        {'3', "CM_KEYB_3"},
        {'4', "CM_KEYB_4"},
        {'5', "CM_KEYB_5"},
        {'6', "CM_KEYB_6"},
        {'7', "CM_KEYB_7"},
        {'8', "CM_KEYB_8"},
        {'9', "CM_KEYB_9"},
        {'0', "CM_KEYB_0"},
        {0xbd, "CM_KEYB_MINUS"},
        {0xbb, "CM_KEYB_EQUALS"},
        {VK_BACK, "CM_KEYB_BACK"},
        {VK_TAB, "CM_KEYB_TAB"},
        {'Q', "CM_KEYB_Q"},
        {'W', "CM_KEYB_W"},
        {'E', "CM_KEYB_E"},
        {'R', "CM_KEYB_R"},
        {'T', "CM_KEYB_T"},
        {'Y', "CM_KEYB_Y"},
        {'U', "CM_KEYB_U"},
        {'I', "CM_KEYB_I"},
        {'O', "CM_KEYB_O"},
        {'P', "CM_KEYB_P"},
        {0xdb, "CM_KEYB_LBRACKET"},
        {0xdd, "CM_KEYB_RBRACKET"},
        {VK_RETURN, "CM_KEYB_RETURN"},
        {VK_CONTROL, "CM_KEYB_LCONTROL"},
        {'A', "CM_KEYB_A"},
        {'S', "CM_KEYB_S"},
        {'D', "CM_KEYB_D"},
        {'F', "CM_KEYB_F"},
        {'G', "CM_KEYB_G"},
        {'H', "CM_KEYB_H"},
        {'J', "CM_KEYB_J"},
        {'K', "CM_KEYB_K"},
        {'L', "CM_KEYB_L"},
        {0xba, "CM_KEYB_SEMICOLON"},
        {0xde, "CM_KEYB_APOSTROPHE"},
        {0xc0, "CM_KEYB_TILDE"},
        {VK_SHIFT, "CM_KEYB_LSHIFT"},
        {0xdc, "CM_KEYB_BACKSLASH"},
        {'Z', "CM_KEYB_Z"},
        {'X', "CM_KEYB_X"},
        {'C', "CM_KEYB_C"},
        {'V', "CM_KEYB_V"},
        {'B', "CM_KEYB_B"},
        {'N', "CM_KEYB_N"},
        {'M', "CM_KEYB_M"},
        {0xbc, "CM_KEYB_COMMA"},
        {0xbe, "CM_KEYB_PERIOD"},
        {0xbf, "CM_KEYB_SLASH"},
        {VK_RSHIFT, "CM_KEYB_RSHIFT"},
        {VK_MULTIPLY, "CM_KEYB_MULTIPLY"},
        {VK_MENU, "CM_KEYB_LALT"},
        {VK_SPACE, "CM_KEYB_SPACE"},
        {VK_CAPITAL, "CM_KEYB_CAPITAL"},
        {VK_F1, "CM_KEYB_F1"},
        {VK_F2, "CM_KEYB_F2"},
        {VK_F3, "CM_KEYB_F3"},
        {VK_F4, "CM_KEYB_F4"},
        {VK_F5, "CM_KEYB_F5"},
        {VK_F6, "CM_KEYB_F6"},
        {VK_F7, "CM_KEYB_F7"},
        {VK_F8, "CM_KEYB_F8"},
        {VK_F9, "CM_KEYB_F9"},
        {VK_F10, "CM_KEYB_F10"},
        {VK_NUMLOCK, "CM_KEYB_NUMLOCK"},
        {VK_SCROLL, "CM_KEYB_SCROLL"},
        {VK_NUMPAD7, "CM_KEYB_NUMPAD7"},
        {VK_NUMPAD8, "CM_KEYB_NUMPAD8"},
        {VK_NUMPAD9, "CM_KEYB_NUMPAD9"},
        {VK_SUBTRACT, "CM_KEYB_SUBTRACT"},
        {VK_NUMPAD4, "CM_KEYB_NUMPAD4"},
        {VK_NUMPAD5, "CM_KEYB_NUMPAD5"},
        {VK_NUMPAD6, "CM_KEYB_NUMPAD6"},
        {VK_ADD, "CM_KEYB_ADD"},
        {VK_NUMPAD1, "CM_KEYB_NUMPAD1"},
        {VK_NUMPAD2, "CM_KEYB_NUMPAD2"},
        {VK_NUMPAD3, "CM_KEYB_NUMPAD3"},
        {VK_NUMPAD0, "CM_KEYB_NUMPAD0"},
        {VK_DECIMAL, "CM_KEYB_DECIMAL"},
        {VK_F11, "CM_KEYB_F11"},
        {VK_F12, "CM_KEYB_F12"},
        {VK_F13, "CM_KEYB_F13"},
        {VK_F14, "CM_KEYB_F14"},
        {VK_F15, "CM_KEYB_F15"},
        {VK_RETURN, "CM_KEYB_NUMPADENTER"},
        {VK_CONTROL, "CM_KEYB_RCONTROL"},
        {VK_DIVIDE, "CM_KEYB_DIVIDE"},
        {VK_SNAPSHOT, "CM_KEYB_SYSRQ"},
        {VK_MENU, "CM_KEYB_RALT"},
        {VK_HOME, "CM_KEYB_HOME"},
        {VK_UP, "CM_KEYB_UP"},
        {VK_PRIOR, "CM_KEYB_PRIOR"},
        {VK_LEFT, "CM_KEYB_LEFT"},
        {VK_RIGHT, "CM_KEYB_RIGHT"},
        {VK_END, "CM_KEYB_END"},
        {VK_DOWN, "CM_KEYB_DOWN"},
        {VK_NEXT, "CM_KEYB_NEXT"},
        {VK_INSERT, "CM_KEYB_INSERT"},
        {VK_DELETE, "CM_KEYB_DELETE"},
        {VK_LWIN, "CM_KEYB_LWIN"},
        {VK_RWIN, "CM_KEYB_RWIN"},
        {VK_APPS, "CM_KEYB_APPS"},
    };
    std::string name = "NoName";
    for (int i = 0; i < 106; i++)
    {
        if (key == keys[i].m_key)
        {
            name = keys[i].m_name;
            isFound = true;
            break;
        }
    }
    if (!isFound)
        FatalError("%s (%d) Cannot find key(s) in keyboardmap!\nPlease reset the keys to default values.", SOURCE, 232);
    return name;
}

// FUNCTION: SPEL 0x00454100
int Controls::GetCommand(const std::string& command, const std::string& device)
{
    int id = GetInputManager()->GetCommandId(command, device);
    if (id == -1)
        FatalError("%s (%d) Could not find ID %s from device %s\n"
                   "(Is the selected input device properly installed?)",
                   SOURCE, 247, command.c_str(), device.c_str());
    return id;
}

// FUNCTION: SPEL 0x00454160
std::string Controls::ReadKeyName(const char* field)
{
    int key = read_ini_value_setting("Input", field);
    if (!key)
        FatalError("%s (%d) Value not found. Field=%s!", SOURCE, 260, field);
    std::string name = GetKeyName(key);
    return name;
}

// A key that the keyboard has twice does the same on both places.
// FUNCTION: SPEL 0x004542d0
void Controls::BindKey(const std::string& action, const std::string& field)
{
    std::string key(ReadKeyName(field.c_str()));
    GetInputManager()->BindCommand(action, key, m_device);
    if (stricmp(key.c_str(), "CM_KEYB_LCONTROL") == 0)
        GetInputManager()->BindCommand(action, "CM_KEYB_RCONTROL", m_device);
    if (stricmp(key.c_str(), "CM_KEYB_LALT") == 0)
        GetInputManager()->BindCommand(action, "CM_KEYB_RALT", m_device);
    if (stricmp(key.c_str(), "CM_KEYB_LEFT") == 0)
        GetInputManager()->BindCommand(action, "CM_KEYB_NUMPAD4", m_device);
    if (stricmp(key.c_str(), "CM_KEYB_RIGHT") == 0)
        GetInputManager()->BindCommand(action, "CM_KEYB_NUMPAD6", m_device);
    if (stricmp(key.c_str(), "CM_KEYB_UP") == 0)
        GetInputManager()->BindCommand(action, "CM_KEYB_NUMPAD8", m_device);
    if (stricmp(key.c_str(), "CM_KEYB_DOWN") == 0)
        GetInputManager()->BindCommand(action, "CM_KEYB_NUMPAD2", m_device);
    if (stricmp(key.c_str(), "CM_KEYB_LSHIFT") == 0)
        GetInputManager()->BindCommand(action, "CM_KEYB_RSHIFT", m_device);
}

// The original also asks for the time here and does nothing with it.
// FUNCTION: SPEL 0x00454760
void Controls::BindKeyboard()
{
    float time = g_timing.GetUnk0x0c();
    m_device = FormatString("%s0", "Keyboard");
    m_kind = CONTROLS_KEYBOARD;
    BindKey(g_leftAction, "LEFT");
    BindKey(g_rightAction, "RIGHT");
    BindKey(g_forwardAction, "UP");
    BindKey(g_backwardAction, "DOWN");
    BindKey(g_turboAction, "EXTRA1");
    BindKey(g_handbrakeAction, "EXTRA2");
    BindKey(g_hornAction, "EXTRA3");
}

// The input library has no CM_KEYB_ALT and CM_KEYB_CTRL, so with two buttons or fewer this ends in an
// error.
// FUNCTION: SPEL 0x00454ca0
void Controls::BindJoystick()
{
    m_device = FormatString("%s0", "Joystick");
    m_kind = CONTROLS_JOYSTICK;
    GetInputManager()->BindCommand(g_leftAction, "CM_JOY_LEFT", m_device);
    GetInputManager()->BindCommand(g_rightAction, "CM_JOY_RIGHT", m_device);
    GetInputManager()->BindCommand(g_backwardAction, "CM_JOY_DOWN", m_device);
    if (((CJoystickDevice*)GetInputManager()->GetDevice(m_device))->m_deviceButtonCount > 2)
    {
        GetInputManager()->BindCommand(g_forwardAction, "CM_JOY_BUTTON3", m_device);
        GetInputManager()->BindCommand(g_turboAction, "CM_JOY_BUTTON1", m_device);
        GetInputManager()->BindCommand(g_handbrakeAction, "CM_JOY_BUTTON4", m_device);
        GetInputManager()->BindCommand(g_hornAction, "CM_JOY_BUTTON2", m_device);
    }
    else
    {
        GetInputManager()->BindCommand(g_forwardAction, "CM_JOY_BUTTON2", m_device);
        GetInputManager()->BindCommand(g_turboAction, "CM_JOY_BUTTON1", m_device);
        GetInputManager()->BindCommand(g_handbrakeAction, "CM_KEYB_ALT", "keyboard0");
        GetInputManager()->BindCommand(g_hornAction, "CM_KEYB_CTRL", "keyboard0");
    }
}

// CM_KEYB_CTRL gives the same error here.
// FUNCTION: SPEL 0x00455630
void Controls::BindAnalogJoystick()
{
    m_device = FormatString("%s0", "Joystick");
    m_kind = CONTROLS_ANALOG_JOYSTICK;
    GetInputManager()->BindCommand(g_leftAction, "CM_JOY_LEFT", m_device);
    GetInputManager()->BindCommand(g_rightAction, "CM_JOY_RIGHT", m_device);
    GetInputManager()->BindCommand(g_forwardAction, "CM_JOY_UP", m_device);
    GetInputManager()->BindCommand(g_backwardAction, "CM_JOY_DOWN", m_device);
    if (((CJoystickDevice*)GetInputManager()->GetDevice(m_device))->m_deviceButtonCount > 2)
    {
        GetInputManager()->BindCommand(g_turboAction, "CM_JOY_BUTTON1", m_device);
        GetInputManager()->BindCommand(g_hornAction, "CM_JOY_BUTTON2", m_device);
        GetInputManager()->BindCommand(g_handbrakeAction, "CM_JOY_BUTTON3", m_device);
    }
    else
    {
        GetInputManager()->BindCommand(g_turboAction, "CM_JOY_BUTTON1", m_device);
        GetInputManager()->BindCommand(g_handbrakeAction, "CM_JOY_BUTTON2", m_device);
        GetInputManager()->BindCommand(g_hornAction, "CM_KEYB_CTRL", "keyboard0");
    }
}

// Does not match yet: the original has 16 bytes more on the stack, which it fills before the try.
// Nothing uses the text, but the original has one too.
// FUNCTION: SPEL 0x00455e50
void Controls::Bind(int kind)
{
    std::string text;
    try
    {
        switch (kind)
        {
        case CONTROLS_KEYBOARD:
            BindKeyboard();
            break;
        case CONTROLS_JOYSTICK:
            BindJoystick();
            break;
        case CONTROLS_ANALOG_JOYSTICK:
        case 4:
            BindAnalogJoystick();
            break;
        default:
            FatalError("%s (%d) Illegal device selected: %d", SOURCE, 414, kind);
            break;
        }
    }
    catch (CInputException exception)
    {
        FatalError(exception.GetText().c_str());
    }
}

// FUNCTION: SPEL 0x00455f80
void Controls::ReadSettings()
{
    g_configFiles.Register("GAME.INI", "Game Settings");
    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    Bind(read_ini_value_setting("Input", "DEVICE"));
    m_sensitivity = read_ini_value_setting("Input", "SENSITIVITY");
}

// FUNCTION: SPEL 0x00455ff0
void Controls::Init(void* instance)
{
    try
    {
        GetInputManager()->Init((HINSTANCE)instance, g_window);
        if (!GetInputManager()->HasDevice("keyboard0"))
            FatalError("%s (%d) Could not find the keyboard device!", SOURCE, 448);
        ReadSettings();
        if (!GetInputManager()->HasDevice(m_device))
            FatalError("Device %s is not attached!", m_device.c_str());
    }
    catch (CInputException exception)
    {
        FatalError(exception.GetText().c_str());
    }
    m_mouse.Init();
}

// FUNCTION: SPEL 0x00456170
void Controls::Delete()
{
    if (g_controls)
    {
        delete g_controls;
        g_controls = 0;
    }
}

// FUNCTION: SPEL 0x004561a0
void Controls::Shutdown()
{
    GetInputManager()->Shutdown();
    Delete();
}

// FUNCTION: SPEL 0x004561c0
void Controls::UpdateButtons(int object)
{
    if (GetInputManager()->GetValue(g_handbrakeAction, 0) > 0.0f)
        g_handbrake = 1;
    else
        g_handbrake = 0;
    if (GetInputManager()->GetValue(g_turboAction, 0) > 0.0f)
        UseTurbo(object, 1);
    else
        UseTurbo(object, 0);
    if (GetInputManager()->GetValue(g_hornAction, 0) > 0.0f)
        PlaySample("HORN2", 0);
}

// The throttle grows while the key is held, to 100.
// FUNCTION: SPEL 0x00456400
int Controls::GetThrottle(bool isPressed)
{
    float throttle = g_throttle;
    int result;
    if (isPressed)
    {
        result = (int)(g_timing.GetUnk0x0c() * 300.0f + throttle);
        if (result > 100)
            result = 100;
    }
    else
        result = 0;
    return result;
}

// The brake does the same.
// FUNCTION: SPEL 0x00456440
int Controls::GetBrake(bool isPressed)
{
    float brake = (float)g_brake;
    int result = 0;
    if (isPressed)
    {
        result = (int)(g_timing.GetUnk0x0c() * 320.0f + brake);
        if (result > 100)
            result = 100;
        g_brakeLight = 1;
    }
    else
        g_brakeLight = 0;
    return result;
}

// Steers less far and slower when the car goes faster, and goes back to the middle without a key.
// Nothing calls it.
// FUNCTION: SPEL 0x00456490
int Controls::GetSteer(int object, bool isLeft, bool isRight)
{
    Vector3 speed = g_objects[object].GetVelocity();
    float steer = g_steer;
    float limit = 100.0f - (float)fabs(speed.z) * 2;
    if (limit < 50.0f)
        limit = 50.0f;
    float rate = 1.0f - speed.z * (1.0f / 140.0f);
    if (isLeft)
    {
        if (g_steer > 0.0f)
            g_steer = 0.0f;
        else
        {
            g_steer = steer - g_timing.GetUnk0x0c() * rate * 200.0f;
            if (g_steer < -limit)
                g_steer = -limit;
        }
    }
    else if (isRight)
    {
        if (g_steer < 0.0f)
            g_steer = 0.0f;
        else
        {
            g_steer = g_timing.GetUnk0x0c() * rate * 200.0f + steer;
            if (g_steer > limit)
                g_steer = limit;
        }
    }
    else if (g_steer > 0.0f)
    {
        g_steer = steer - g_timing.GetUnk0x0c() * 400.0f;
        if (g_steer < 0.0f)
            g_steer = 0.0f;
    }
    else if (g_steer < 0.0f)
    {
        g_steer = g_timing.GetUnk0x0c() * 400.0f + steer;
        if (g_steer > 0.0f)
            g_steer = 0.0f;
    }
    return (int)g_steer;
}

// The keyboard, and a joystick whose buttons are the throttle.
// FUNCTION: SPEL 0x004566c0
void Controls::UpdatePedals(int object)
{
    float releaseRate = g_timing.GetUnk0x0c() * FAST_RATE;
    float rate = (float)fabs(g_objects[object].m_speed);
    if (rate < LOW_SPEED)
        rate = FAST_RATE;
    else if (rate > HIGH_SPEED)
        rate = SLOW_RATE;
    else
        rate = FAST_RATE - (rate - LOW_SPEED) * g_rateDecrease;
    rate *= g_timing.GetUnk0x0c();
    GetInputManager()->GetDevice(m_device);
    GetInputManager()->SetActionRates(g_leftAction, rate, releaseRate, true);
    GetInputManager()->SetActionRates(g_rightAction, rate, releaseRate, true);
    bool isForward = GetInputManager()->GetValue(g_forwardAction, 0) > 0.5f;
    g_throttle = (float)GetThrottle(isForward);
    bool isBackward = GetInputManager()->GetValue(g_backwardAction, 0) > 0.5f;
    g_brake = GetBrake(isBackward);
    float left = GetInputManager()->GetValue(g_leftAction, 0);
    float right = GetInputManager()->GetValue(g_rightAction, 0);
    left *= -200.0f;
    right *= 200.0f;
    g_steer = (left + right) * 0.5f;
}

// FUNCTION: SPEL 0x00456b60
void Controls::UpdateStick(int object)
{
    float left = GetInputManager()->GetValue(g_leftAction, 0);
    float right = GetInputManager()->GetValue(g_rightAction, 0);
    float forward = GetInputManager()->GetValue(g_forwardAction, 0);
    float backward = GetInputManager()->GetValue(g_backwardAction, 0);
    float steer, pedal;
    if (left > 0.0f)
        steer = -left;
    else
        steer = right;
    if (backward > 0.0f)
        pedal = -backward;
    else
        pedal = forward;
    int power = (int)(pedal * 100.0f);
    if (power > 0)
    {
        g_brake = 0;
        g_throttle = (float)power;
    }
    else
    {
        power = -power;
        g_throttle = 0.0f;
        g_brake = (int)(float)power; // the original goes through a float too
    }
    float range = (100.0f - m_sensitivity + 25.0f) * 0.04f;
    if (range == 0.0f)
        range = 5.0f;
    g_steer = steer * 100.0f / range;
}

// The message has no file and line, also in the original.
// FUNCTION: SPEL 0x00456ea0
void Controls::Update(int object)
{
    switch (m_kind)
    {
    case CONTROLS_KEYBOARD:
    case CONTROLS_JOYSTICK:
        UpdatePedals(object);
        break;
    case CONTROLS_ANALOG_JOYSTICK:
        UpdateStick(object);
        break;
    default:
        FatalError("%s (%d) Illegal device selected!");
        break;
    }
    UpdateButtons(object);
}

// FUNCTION: SPEL 0x00456f00
void Controls::HandleInput(int object)
{
    try
    {
        Update(object);
    }
    catch (CInputException exception)
    {
        FatalError(exception.GetText().c_str());
    }
}

// FUNCTION: SPEL 0x00456fa0
void Controls::UpdateDevices()
{
    try
    {
        GetInputManager()->Update();
    }
    catch (CInputException exception)
    {
        FatalError(exception.GetText().c_str());
    }
}

// The message has no values for its %s and %d, a bug of the original. Does not match yet, only because the
// original has the text "mouse0" five times and our build has it once.
// FUNCTION: SPEL 0x00457040
void Mouse::Init()
{
    try
    {
        if (!GetInputManager()->HasDevice("mouse0"))
            FatalError("%s (%d) Could not find the mouse device!");
        m_moveX = GetControls()->GetCommand("CM_MOUSE_X_MOVE", "mouse0");
        m_moveY = GetControls()->GetCommand("CM_MOUSE_Y_MOVE", "mouse0");
        m_x = GetControls()->GetCommand("CM_MOUSE_X_POS", "mouse0");
        m_y = GetControls()->GetCommand("CM_MOUSE_Y_POS", "mouse0");
    }
    catch (CInputException exception)
    {
        FatalError(exception.GetText().c_str());
    }
}

// FUNCTION: SPEL 0x004573c0
Vector3 Mouse::GetMovement()
{
    float x, y;
    try
    {
        x = GetInputManager()->GetCommandValue(m_moveX, 0);
        y = GetInputManager()->GetCommandValue(m_moveY, 0);
    }
    catch (CInputException exception)
    {
        FatalError(exception.GetText().c_str());
    }
    return Vector3(x, y, 0.0f);
}

// Nothing calls it.
// FUNCTION: SPEL 0x004574b0
Vector3 Mouse::GetPosition()
{
    float x, y;
    try
    {
        x = GetInputManager()->GetCommandValue(m_x, 0);
        y = GetInputManager()->GetCommandValue(m_y, 0);
    }
    catch (CInputException exception)
    {
        FatalError(exception.GetText().c_str());
    }
    return Vector3(x, y, 0.0f);
}
