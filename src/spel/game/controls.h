// The controls of the player and the mouse. Defined in input.cpp; the names are ours.
#ifndef CONTROLS_H
#define CONTROLS_H

#include "../engine/vector.h"

#include <string>

// What the player steers with, as in GAME.INI.
enum ControlsKind
{
    CONTROLS_KEYBOARD = 1,
    CONTROLS_JOYSTICK,       // its buttons are the throttle
    CONTROLS_ANALOG_JOYSTICK // the stick is
};

class Mouse
{
public:
    void Init();
    Vector3 GetMovement();
    Vector3 GetPosition();

private:
    // The numbers of the commands.
    int m_moveX;
    int m_moveY;
    int m_x;
    int m_y;
};

class Controls
{
public:
    Controls();

    std::string GetKeyName(int key);
    int GetCommand(const std::string& command, const std::string& device);
    std::string ReadKeyName(const char* field);
    void BindKey(const std::string& action, const std::string& field);
    void BindKeyboard();
    void BindJoystick();
    void BindAnalogJoystick();
    void Bind(int kind);
    void ReadSettings();
    void Init(void* instance);
    void Delete();
    void Shutdown();

    void UpdateButtons(int object);
    int GetThrottle(bool isPressed);
    int GetBrake(bool isPressed);
    int GetSteer(int object, bool isLeft, bool isRight);
    void UpdatePedals(int object);
    void UpdateStick(int object);
    void Update(int object);
    void HandleInput(int object);
    void UpdateDevices();

    bool IsHornPressed();

    Mouse m_mouse;
    int m_kind;
    std::string m_device;
    int m_sensitivity;
};

extern const char* g_hornAction; // 0x00502318

Controls* GetControls(); // 0x004513a0

#endif
