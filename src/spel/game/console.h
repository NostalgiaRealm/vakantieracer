// The console: lines of text over the race, with a line in which variables can be read and changed.
// Defined in console.cpp; the names of the functions and members are ours.
#ifndef CONSOLE_H
#define CONSOLE_H

#include "../inputlib/ckeyboarddevice.h"
#include "list.h"
#include "rvar.h"

#include <string>

#pragma pack(push, 1)

// VTABLE: SPEL 0x004e0820
class Console
{
public:
    Console();
    virtual ~Console();
    virtual void Init();

    void BindKeys();
    CKeyboardDevice* GetKeyboard();
    void UpdateActive();
    void ReadInput();
    void AddLine(const std::string& line);
    void Execute();
    void HandleKeys();
    void Update();
    void Draw();

protected:
    List<std::string> m_lines;
    std::string m_input;
    int m_current; // the line that the up and down keys last put in the input
    bool m_isActive;
    CKeyboardDevice* m_keyboard;

public:
    RVars m_variables;
};

#pragma pack(pop)

// SYNTHETIC: SPEL 0x00458f30
// ??_GConsole@@UAEPAXI@Z

#endif
