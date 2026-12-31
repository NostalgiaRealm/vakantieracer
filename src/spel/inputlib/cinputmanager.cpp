// The keys, the mouse and the joysticks. Original file: InputLib\prog\CInputManager.cpp.
// The names of the functions are ours.
//
// The messages have the path and the line of the original source, so they are written out here.
#include <iostream>

// GLOBAL: SPEL 0x0059b415
// _Ios_init

// GLOBAL: SPEL 0x0059b414
// _Wios_init

#include <string.h>

#include "cinputmanager.h"

#define SOURCE "D:\\Work\\InputLib\\prog\\CInputManager.cpp"

// GLOBAL: SPEL 0x0059b418
CInputManager* g_inputManager = 0;

// FUNCTION: SPEL 0x004b0640
CInputManager::CInputManager()
{
    m_isInitted = false;
    m_keyboardCreator.m_name = std::string("Keyboard");
    m_mouseCreator.m_name = std::string("Mouse");
    m_joystickCreator.m_name = std::string("Joystick");
}

// SYNTHETIC: SPEL 0x004b08c0
// CInputManager::`scalar deleting destructor'

// FUNCTION: SPEL 0x004b08e0
CInputManager::~CInputManager()
{
}

// FUNCTION: SPEL 0x004b0a40
CInputManager* GetInputManager()
{
    if (!g_inputManager)
    {
        g_inputManager = new CInputManager;
        if (!g_inputManager)
            THROW_INPUT(SOURCE, 60, "Not enough memory for CInputManager!");
    }
    return g_inputManager;
}

// A bug of the original: the pointer is not cleared, so GetInputManager still returns it.
// FUNCTION: SPEL 0x004b0b00
void CInputManager::Destroy()
{
    delete g_inputManager;
}

// FUNCTION: SPEL 0x004b0b20
void CInputManager::ReleaseDevices()
{
    Container<CInputDevice*>& devices = m_devices.m_objects;
    int count = devices.Count();
    for (int i = 0; i < count; i++)
    {
        CInputDevice* device = devices[i];
        if (device)
            device->Release();
    }
}

// FUNCTION: SPEL 0x004b0b50
void CInputManager::Shutdown()
{
    ReleaseDevices();
    Destroy();
}

// FUNCTION: SPEL 0x004b0b70
void CInputManager::Init(HINSTANCE instance, HWND window)
{
    m_instance = instance;
    m_window = window;
    RegisterCreator(&m_keyboardCreator);
    RegisterCreator(&m_mouseCreator);
    RegisterCreator(&m_joystickCreator);
    AddAllDevices();
    m_isInitted = true;
}

// The device is the last one of the list.
// FUNCTION: SPEL 0x004b0bc0
void CInputManager::AddCommandsOf(CInputDevice* device)
{
    InputCommandRef ref;
    ref.m_device = m_devices.Count() - 1;
    int count = device->m_commands.Count();
    for (int i = 0; i < count; i++)
    {
        CInputCommand* command = &device->m_commands[i];
        command->m_id = m_commands.Count();
        ref.m_command = command;
        m_commands.Add(ref);
    }
}

// FUNCTION: SPEL 0x004b0c40
int CInputManager::CreateDevice(const std::string& creator)
{
    try
    {
        m_devices.CreateObject(creator);
    }
    catch (CFacManException exception)
    {
        THROW_INPUT(SOURCE, 210,
                    FormatString("Could not create device using creator %s!\n%s", creator.c_str(),
                                 exception.m_message.c_str()));
    }
    return m_devices.Count() - 1;
}

// FUNCTION: SPEL 0x004b0de0
void CInputManager::RemoveDevice(int device)
{
    try
    {
        m_devices.RemoveObject(device);
    }
    catch (CFacManException exception)
    {
        THROW_INPUT(SOURCE, 238,
                    FormatString("Could not delete device %d!\n%s", device,
                                 exception.m_message.c_str()));
    }
}

// FUNCTION: SPEL 0x004b0f30
bool CInputManager::AddDevice(const std::string& creator, int number, const std::string& name)
{
    if (HasDevice(name))
        THROW_INPUT(SOURCE, 275, FormatString("Device %s already exists!", name.c_str()));

    int device = CreateDevice(creator);
    if (!m_devices.Get(device)->Init(GetInstance(), GetWindow(), number))
    {
        m_devices.Get(device)->Release();
        RemoveDevice(device);
        return false;
    }

    m_devices.Get(device)->m_name = name;
    AddCommandsOf(m_devices.Get(device));
    return true;
}

// FUNCTION: SPEL 0x004b1150
void CInputManager::Update()
{
    Container<CInputDevice*>& devices = m_devices.m_objects;
    CheckInit();
    int count = devices.Count();
    for (int i = 0; i < count; i++)
    {
        CInputDevice* device = devices[i];
        if (device->m_isActive)
            device->Update();
    }
}

// FUNCTION: SPEL 0x004b1190
int CInputManager::FindAction(const std::string& name)
{
    int count = m_actions.Count();
    for (int i = 0; i < count; i++)
    {
        if (!strcmpi(m_actions[i].m_name.c_str(), name.c_str()))
            return i;
    }
    return -1;
}

// FUNCTION: SPEL 0x004b1200
InputCommandRef* CInputManager::FindCommand(int device, const std::string& name)
{
    int count = m_commands.Count();
    for (int i = 0; i < count; i++)
    {
        if (m_commands[i].m_device == device &&
            !strcmpi(m_commands[i].GetCommand()->m_name.c_str(), name.c_str()))
            return &m_commands[i];
    }
    return 0;
}

// FUNCTION: SPEL 0x004b1280
InputCommandRef* CInputManager::FindCommand(int command)
{
    int count = m_commands.Count();
    for (int i = 0; i < count; i++)
    {
        if (m_commands[i].GetCommand()->GetID() == command)
            return &m_commands[i];
    }
    return 0;
}

// FUNCTION: SPEL 0x004b12e0
int CInputManager::BindCommand(const std::string& action, InputCommandRef* command)
{
    int combination;
    int index = FindAction(action);
    if (index == -1)
    {
        CBindedAction newAction(action, command);
        m_actions.Add(newAction);
        combination = 0;
    }
    else
    {
        combination = m_actions[index].AddCommand(command);
    }
    return combination;
}

// FUNCTION: SPEL 0x004b1420
void CInputManager::BindCommand(const std::string& action, const std::string& command,
                                const std::string& device)
{
    CheckInit();
    int deviceIndex = FindDevice(device);
    if (deviceIndex == -1)
        THROW_INPUT(SOURCE, 515, FormatString("Device %s does not exist!", device.c_str()));

    InputCommandRef* ref = FindCommand(deviceIndex, command);
    if (!ref)
        THROW_INPUT(SOURCE, 522,
                    FormatString("Command %s of device %s does not exist!", command.c_str(),
                                 device.c_str()));
    BindCommand(action, ref);
}

// The average of the commands, or 0 when one of them is not used. The error here is thrown as a
// text, not as a CInputException.
// FUNCTION: SPEL 0x004b1600
float CInputManager::GetCombinationValue(Container<InputCommandRef*>& combination,
                                         float* previousValue)
{
    int used = 0;
    int previouslyUsed = 0;
    int count = combination.Count();
    float total = 0.0f;
    float previousTotal = 0.0f;
    Container<CInputDevice*>& devices = m_devices.m_objects;
    int deviceCount = devices.Count();
    for (int i = 0; i < count; i++)
    {
        int device = combination[i]->m_device;
        if (device < 0 || device >= deviceCount)
            throw FormatString("Illegal device index: %d\n Current nrDevices:%d", device,
                               deviceCount);

        int command = combination[i]->GetCommand()->GetID();
        float value = devices[device]->GetValue(command);
        total += value;
        if (value > 0.0f)
            used++;
        if (previousValue)
        {
            float previous = devices[device]->GetPreviousValue(command);
            previousTotal += previous;
            if (previous > 0.0f)
                previouslyUsed++;
        }
    }

    if (previousValue)
    {
        if (previouslyUsed == count)
            *previousValue = previousTotal / previouslyUsed;
        else
            *previousValue = 0.0f;
    }
    if (used == count)
        return total / used;
    return 0.0f;
}

// FUNCTION: SPEL 0x004b1750
float CInputManager::GetValue(const std::string& action, float* previousValue)
{
    CheckInit();
    int index = FindAction(action);
    if (index == -1)
        THROW_INPUT(SOURCE, 792, FormatString("Action %s does not exist!", action.c_str()));

    int count = m_actions[index].m_combinationCount;
    for (int i = 0; i < count; i++)
    {
        Container<InputCommandRef*>& combination = m_actions[index].GetCombination(i);
        float value = GetCombinationValue(combination, previousValue);
        if (value > 0.0f)
            return value;
    }
    return 0.0f;
}

// FUNCTION: SPEL 0x004b18d0
bool CInputManager::IsIncreasing(const std::string& action)
{
    float previousValue;
    if (GetValue(action, &previousValue) > previousValue)
        return true;
    return false;
}

// FUNCTION: SPEL 0x004b1900
bool CInputManager::IsDecreasing(const std::string& action)
{
    float previousValue;
    if (GetValue(action, &previousValue) < previousValue)
        return true;
    return false;
}

// FUNCTION: SPEL 0x004b1930
void CInputManager::SetActionRates(const std::string& action, float attackRate, float releaseRate,
                                   bool isGradual)
{
    int index = FindAction(action);
    if (index == -1)
        THROW_INPUT(SOURCE, 905, FormatString("Action %s does not exist!", action.c_str()));

    int combinationCount = m_actions[index].m_combinationCount;
    for (int i = 0; i < combinationCount; i++)
    {
        Container<InputCommandRef*>& combination = m_actions[index].GetCombination(i);
        int count = combination.Count();
        for (int j = 0; j < count; j++)
            combination[j]->GetCommand()->SetRates(attackRate, releaseRate, isGradual);
    }
}

// FUNCTION: SPEL 0x004b1af0
void CInputManager::AddDevices(const std::string& creator)
{
    int number = 0;
    bool isAdded;
    do
    {
        isAdded = AddDevice(creator, number, FormatString("%s%d", creator.c_str(), number));
        number++;
    } while (isAdded);
}

// FUNCTION: SPEL 0x004b1ba0
void CInputManager::AddAllDevices()
{
    AddDevices("Keyboard");
    AddDevices("Mouse");
    AddDevices("Joystick");
}

// FUNCTION: SPEL 0x004b1d70
int CInputManager::FindDevice(const std::string& name)
{
    Container<CInputDevice*>& devices = m_devices.m_objects;
    int count = devices.Count();
    for (int i = 0; i < count; i++)
    {
        if (!strcmpi(devices[i]->m_name.c_str(), name.c_str()))
            return i;
    }
    return -1;
}

// FUNCTION: SPEL 0x004b1de0
bool CInputManager::HasDevice(const std::string& name)
{
    if (FindDevice(name) == -1)
        return false;
    return true;
}

// FUNCTION: SPEL 0x004b1e00
int CInputManager::GetCommandId(const std::string& command, const std::string& device)
{
    CheckInit();
    int deviceIndex = FindDevice(device);
    if (deviceIndex == -1)
        return -1;
    InputCommandRef* ref = FindCommand(deviceIndex, command);
    if (!ref)
        return -1;
    return ref->GetCommand()->GetID();
}

// FUNCTION: SPEL 0x004b1e50
float CInputManager::GetCommandValue(const std::string& command, const std::string& device,
                                     float* previousValue)
{
    CheckInit();
    int deviceIndex = FindDevice(device);
    if (deviceIndex == -1)
        THROW_INPUT(SOURCE, 1099, FormatString("Device %s does not exist!", device.c_str()));

    InputCommandRef* ref = FindCommand(deviceIndex, command);
    if (!ref)
        THROW_INPUT(SOURCE, 1106,
                    FormatString("Command %s of device %s does not exist!", command.c_str(),
                                 device.c_str()));

    int id = ref->GetCommand()->GetID();
    if (previousValue)
        *previousValue = m_devices.Get(deviceIndex)->GetPreviousValue(id);
    return m_devices.Get(deviceIndex)->GetValue(id);
}

// FUNCTION: SPEL 0x004b20c0
float CInputManager::GetCommandValue(int command, float* previousValue)
{
    InputCommandRef* ref = FindCommand(command);
    if (!ref)
        return -1.0f;

    int device = ref->m_device;
    if (previousValue)
        *previousValue = m_devices.Get(device)->GetPreviousValue(command);
    return m_devices.Get(device)->GetValue(command);
}

// FUNCTION: SPEL 0x004b2120
bool CInputManager::IsCommandIncreasing(const std::string& command, const std::string& device)
{
    float previousValue;
    return GetCommandValue(command, device, &previousValue) > previousValue ? true : false;
}

// FUNCTION: SPEL 0x004b2150
CInputDevice* CInputManager::GetDevice(const std::string& name)
{
    int index = FindDevice(name);
    if (index == -1)
        THROW_INPUT(SOURCE, 1304, FormatString("Device %s does not exist!", name.c_str()));
    return m_devices.Get(index);
}

// The tables of the virtual functions of the templates.
// VTABLE: SPEL 0x004e1410
// class Container<InputCommandRef>

// VTABLE: SPEL 0x004e1420
// class Container<CBindedAction>

// VTABLE: SPEL 0x004e1430
// class CommonCreator<CJoystickDevice, class CInputDevice>

// VTABLE: SPEL 0x004e1434
// class CommonCreator<CMouseDevice, class CInputDevice>

// VTABLE: SPEL 0x004e1438
// class CommonCreator<CKeyboardDevice, class CInputDevice>

// VTABLE: SPEL 0x004e143c
// class Container<CInputDevice *>

// VTABLE: SPEL 0x004e144c
// class Container<Creator<CInputDevice> *>

// VTABLE: SPEL 0x004e145c
// class Creator<CInputDevice>

// VTABLE: SPEL 0x004e1470
// class Container<InputCommandRef *>

// The code of the templates, of the classes in the headers and of the compiler.
// SYNTHETIC: SPEL 0x004b13d0
// ??1CBindedAction@@QAE@XZ

// TEMPLATE: SPEL 0x004b23d0
// ??0?$Creator@VCInputDevice@@@@QAE@XZ

// TEMPLATE: SPEL 0x004b24b0
// ?First@?$Container@VCBindedAction@@@@UAEPAVCBindedAction@@XZ

// TEMPLATE: SPEL 0x004b24c0
// ??1?$FactoryManager@VCInputDevice@@@@QAE@XZ

// TEMPLATE: SPEL 0x004b2640
// ?RemoveObject@?$FactoryManager@VCInputDevice@@@@QAEXH@Z

// TEMPLATE: SPEL 0x004b2970
// ?Create@?$CommonCreator@VCKeyboardDevice@@VCInputDevice@@@@UAEPAVCInputDevice@@XZ

// TEMPLATE: SPEL 0x004b2b10
// ??1?$CommonCreator@VCKeyboardDevice@@VCInputDevice@@@@QAE@XZ

// TEMPLATE: SPEL 0x004b2b60
// ?Create@?$CommonCreator@VCMouseDevice@@VCInputDevice@@@@UAEPAVCInputDevice@@XZ

// TEMPLATE: SPEL 0x004b2ce0
// ?Create@?$CommonCreator@VCJoystickDevice@@VCInputDevice@@@@UAEPAVCInputDevice@@XZ

// TEMPLATE: SPEL 0x004b2e60
// ??1?$Container@VCBindedAction@@@@QAE@XZ

// TEMPLATE: SPEL 0x004b2ec0
// ?Count@?$Container@VCBindedAction@@@@UAEHXZ

// SYNTHETIC: SPEL 0x004b2ef0
// ??0CInputException@@QAE@ABV0@@Z

// TEMPLATE: SPEL 0x004b3050
// ?Last@?$Container@VCBindedAction@@@@UAEAAVCBindedAction@@XZ

// TEMPLATE: SPEL 0x004b30f0
// ?Clear@?$Container@VCBindedAction@@@@UAEXXZ

// TEMPLATE: SPEL 0x004b3140
// ??1?$Container@VInputCommandRef@@@@QAE@XZ

// TEMPLATE: SPEL 0x004b3180
// ?Count@?$Container@VInputCommandRef@@@@UAEHXZ

// TEMPLATE: SPEL 0x004b31a0
// ?Last@?$Container@VInputCommandRef@@@@UAEAAVInputCommandRef@@XZ

// TEMPLATE: SPEL 0x004b31c0
// ?Clear@?$Container@VInputCommandRef@@@@UAEXXZ

// TEMPLATE: SPEL 0x004b3210
// ??1?$Container@PAVInputCommandRef@@@@QAE@XZ

// SYNTHETIC: SPEL 0x004b32d0
// ??0CFacManException@@QAE@ABV0@@Z

// TEMPLATE: SPEL 0x004b3430
// ??1?$vector@VCBindedAction@@V?$allocator@VCBindedAction@@@std@@@std@@QAE@XZ

// TEMPLATE: SPEL 0x004b3490
// ?insert@?$vector@VCBindedAction@@V?$allocator@VCBindedAction@@@std@@@std@@QAEXPAVCBindedAction@@IABV3@@Z

// TEMPLATE: SPEL 0x004b3770
// ?insert@?$vector@VInputCommandRef@@V?$allocator@VInputCommandRef@@@std@@@std@@QAEXPAVInputCommandRef@@IABV3@@Z

// TEMPLATE: SPEL 0x004b39c0
// ??0?$Container@PAVCInputDevice@@@@QAE@XZ

// TEMPLATE: SPEL 0x004b3a00
// ??1?$Container@PAVCInputDevice@@@@QAE@XZ

// TEMPLATE: SPEL 0x004b3a40
// ?Remove@?$Container@PAVCInputDevice@@@@QAEXHW4RemoveMode@@@Z

// TEMPLATE: SPEL 0x004b3ad0
// ??0?$Container@PAV?$Creator@VCInputDevice@@@@@@QAE@XZ

// TEMPLATE: SPEL 0x004b3b10
// ??1?$Container@PAV?$Creator@VCInputDevice@@@@@@QAE@XZ

// TEMPLATE: SPEL 0x004b3b80
// ?FindCreator@?$FactoryManager@VCInputDevice@@@@QAEHABV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@Z

// TEMPLATE: SPEL 0x004b3bf0
// ?_Construct@std@@YAXPAVCBindedAction@@ABV2@@Z

// TEMPLATE: SPEL 0x004b3dd0
// ??_G?$vector@PAVCInputDevice@@V?$allocator@PAVCInputDevice@@@std@@@std@@QAEPAXI@Z

// TEMPLATE: SPEL 0x004b4020
// ??4?$vector@PAVInputCommandRef@@V?$allocator@PAVInputCommandRef@@@std@@@std@@QAEAAV01@ABV01@@Z
