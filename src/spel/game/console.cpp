// The console. Original file: RED\Game\prog\console.cpp. The first three functions lie between input.CPP
// and it, so the file is a guess for them. The names of the functions are ours.
#include <iostream>

// GLOBAL: SPEL 0x00563951
// _Ios_init

// GLOBAL: SPEL 0x00563950
// _Wios_init

#include "console.h"

#include "../davisupportlib/format.h"
#include "../dxdraw/font.h"
#include "../dxdraw/initlib.h"
#include "../inputlib/cinputexception.h"
#include "../inputlib/cinputmanager.h"
#include "settings.h"

#include <ctype.h>
#include <stdio.h>

// SYNTHETIC: SPEL 0x004575a0
// $CRT_CPP_Initializer

// FUNCTION: SPEL 0x00457690
Console::Console()
{
    m_input = " ";
    m_input.erase();
    m_isActive = false;
    m_current = 0;
    m_keyboard = 0;
}

// FUNCTION: SPEL 0x004577f0
Console::~Console()
{
}

// FUNCTION: SPEL 0x004578c0
void Console::BindKeys()
{
    GetInputManager()->BindCommand("Console_Activate", "CM_KEYB_TILDE", "keyboard0");
    GetInputManager()->BindCommand("Console_DeActivate", "CM_KEYB_ESC", "keyboard0");
    GetInputManager()->BindCommand("Console_DeActivate", "CM_KEYB_TILDE", "keyboard0");
    GetInputManager()->BindCommand("Console_Tab", "CM_KEYB_TAB", "keyboard0");
    GetInputManager()->BindCommand("Console_Back", "CM_KEYB_BACK", "keyboard0");
    GetInputManager()->BindCommand("Console_Return", "CM_KEYB_RETURN", "keyboard0");
    GetInputManager()->BindCommand("Console_Up", "CM_KEYB_UP", "keyboard0");
    GetInputManager()->BindCommand("Console_Down", "CM_KEYB_DOWN", "keyboard0");
}

// FUNCTION: SPEL 0x00458090
void Console::Init()
{
    try
    {
        m_keyboard = (CKeyboardDevice*)GetInputManager()->GetDevice("keyboard0");
        BindKeys();
    }
    catch (CInputException exception)
    {
        FatalError(exception.GetText().c_str());
    }
}

// FUNCTION: SPEL 0x004581a0
CKeyboardDevice* Console::GetKeyboard()
{
    if (!m_keyboard)
        FatalError("%s (%d) Console: Keyboard device not initted yet!", "D:\\Work\\RED\\Game\\prog\\console.cpp", 81);
    return m_keyboard;
}

// FUNCTION: SPEL 0x004581d0
void Console::UpdateActive()
{
    float previousValue;
    GetInputManager()->GetValue("Console_Activate", &previousValue);
    if (g_tweakMode)
    {
        if (m_isActive)
        {
            if (GetInputManager()->IsDecreasing("Console_DeActivate"))
            {
                m_isActive = false;
                m_input.erase();
            }
        }
        else if (GetInputManager()->IsDecreasing("Console_Activate"))
        {
            m_isActive = true;
        }
    }
}

// FUNCTION: SPEL 0x00458430
void Console::ReadInput()
{
    int count = GetKeyboard()->m_activeCount;
    for (int i = 0; i < count; i++)
    {
        bool wasPressed;
        unsigned char key = GetKeyboard()->GetCharacter(i, &wasPressed);
        if (!wasPressed)
        {
            unsigned char character = toupper(key);
            if (character >= ' ' && character < 0x7f)
                m_input += character;
        }
    }
}

// FUNCTION: SPEL 0x00458550
void Console::AddLine(const std::string& line)
{
    m_lines.Add(line);
    m_current = m_lines.GetCount() - 1;
}

// FUNCTION: SPEL 0x004585b0
void Console::Execute()
{
    RVar* variable;
    float value;
    char name[256];
    char text[256];
    int count = sscanf(m_input.c_str(), "%s %f", name, &value);
    if (count == 2)
    {
        if (m_variables.Find(name, variable))
        {
            variable->SetValue(value);
            AddLine(FormatString(" -> %s set to %f", name, value));
        }
        else
        {
            AddLine("Unknown RVar!");
        }
    }
    else if (count > 2)
    {
        AddLine("Too many arguments!");
    }
    else
    {
        if (m_variables.Find(m_input, variable))
        {
            sprintf(text, "  %f", variable->GetValue());
            m_input.append(text);
            AddLine(m_input);
        }
        else
        {
            AddLine(FormatString("Unknown command '%s'!", m_input.c_str()));
        }
    }
    m_input.erase();
}

// FUNCTION: SPEL 0x004589c0
void Console::HandleKeys()
{
    if (GetInputManager()->IsIncreasing("Console_Back"))
    {
        if (m_input.size())
            m_input.erase(m_input.end() - 1);
    }
    if (GetInputManager()->IsIncreasing("Console_Tab"))
    {
        RVar* variable;
        if (m_variables.Find(m_input, variable))
            m_input = variable->GetName();
    }
    if (GetInputManager()->IsIncreasing("Console_Return"))
        Execute();
    if (GetInputManager()->IsIncreasing("Console_Up"))
    {
        m_current--;
        if (m_current < 0)
            m_current = 0;
        if (m_current >= m_lines.GetCount())
            m_current = m_lines.GetCount() - 1;
        m_input = m_lines[m_current];
    }
    if (GetInputManager()->IsIncreasing("Console_Down"))
    {
        m_current++;
        if (m_current < 0)
            m_current = 0;
        if (m_current >= m_lines.GetCount())
            m_current = m_lines.GetCount() - 1;
        m_input = m_lines[m_current];
    }
}

// FUNCTION: SPEL 0x00458dc0
void Console::Update()
{
    try
    {
        UpdateActive();
        if (m_isActive)
        {
            ReadInput();
            HandleKeys();
            Draw();
        }
    }
    catch (CInputException exception)
    {
        FatalError(exception.GetText().c_str());
    }
}

// FUNCTION: SPEL 0x00458e80
void Console::Draw()
{
    int count = m_lines.GetCount();
    int line = count - 1;
    for (int y = 50; y > 2; y -= 16)
    {
        if (line < 0 || line >= count)
            break;
        PrintText(1, 10, y, "COM:>%s", m_lines[line].c_str());
        line--;
    }
    PrintText(1, 10, 70, "COM:>%s", m_input.c_str());
}

// VTABLE: SPEL 0x004e07ec
// class IList<std::basic_string<char, struct std::char_traits<char>, class std::allocator<char>>>

// VTABLE: SPEL 0x004e07dc
// class List<std::basic_string<char, struct std::char_traits<char>, class std::allocator<char>>>

// Template code of the standard library.
// TEMPLATE: SPEL 0x00458fd0
// ??_G?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEPAXI@Z

// TEMPLATE: SPEL 0x00450420
// ?_Construct@std@@YAXPAV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@1@ABV21@@Z

// TEMPLATE: SPEL 0x0045a930
// ?begin@?$list@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@V?$allocator@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@2@@std@@QAE?AViterator@12@XZ
