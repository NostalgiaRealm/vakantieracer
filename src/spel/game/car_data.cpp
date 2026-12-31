// The list of the cars, from an INI file. Original file: RED\Game\prog\car_data.cpp. The names are
// ours.
#include <string.h>

#include "../davisupportlib/format.h"
#include "../dxdraw/inifile.h"
#include "../dxdraw/initlib.h"
#include "gm_config.h"
#include "vehicles.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\car_data.cpp"

// GLOBAL: SPEL 0x00516e00
Vehicles g_vehicles;

// The mass is an int, so "%.2f" does not write it.
// FUNCTION: SPEL 0x00415060
void Vehicles::Print()
{
    Log("Number of vehicles: %d\n", m_vehicles.GetCount());
    int count = m_vehicles.GetCount();
    for (int i = 0; i < count; i++)
    {
        Log("Vehicle %d\n", i);
        Log("RefName %s\n", m_vehicles[i].m_name.c_str());
        Log("AnimName %s\n", m_vehicles[i].m_model.c_str());
        Log("DriverName%s\n", m_vehicles[i].m_driver.c_str());
        Log("SoundType %s\n", m_vehicles[i].m_sound.c_str());
        Log("Mass %.2f\n", m_vehicles[i].m_mass);
        Log("CarType %d\n", m_vehicles[i].m_type);
        Log("Price%d\n", m_vehicles[i].m_price);
    }
}

// SYNTHETIC: SPEL 0x00415910
// $CRT_CPP_Initializer

// Adds the cars of a section.
// FUNCTION: SPEL 0x00415180
void Vehicles::Read(const std::string& file, const std::string& section)
{
    Vehicle vehicle;
    std::string key;
    char text[256];
    char line[256];
    set_ini_filename(g_configFiles.Find(file.c_str())->c_str());
    int count = read_ini_value_setting(section.c_str(), "COUNT");
    for (int i = 0; i < count; i++)
    {
        key = FormatString("%d", i);
        read_ini_string_setting(section.c_str(), key.c_str(), line, 255);
        if (strlen(line) == 0)
            FatalError("%s (%d) No settings for vehicle %d, header %s", SOURCE, 80, i, section.c_str());
        int arguments = get_ini_arguments_online(line, 0);
        if (arguments != 7)
            FatalError("%s (%d) Nr args incorrect. \nIni:%s\nHeader:%s\nCar:%d\nNr args: %d", SOURCE, 90,
                       g_configFiles.Find(file.c_str())->c_str(), section.c_str(), i, arguments);
        get_ini_argument_string(0, text, 255);
        vehicle.m_name = std::string(text);
        get_ini_argument_string(1, text, 255);
        vehicle.m_model = std::string(text);
        get_ini_argument_string(2, text, 255);
        vehicle.m_driver = std::string(text);
        get_ini_argument_string(3, text, 255);
        vehicle.m_sound = std::string(text);
        int mass = get_ini_argument_value(4); // the code of the original needs this variable
        vehicle.m_mass = mass;
        vehicle.m_type = get_ini_argument_value(5);
        vehicle.m_price = get_ini_argument_value(6);
        g_vehicles.m_vehicles.Add(vehicle);
    }
}

// FUNCTION: SPEL 0x00415710
void Vehicles::ReadLeague(const std::string& file, int league)
{
    Read(file, FormatString("league%d", league));
    Read(file, "traffic");
}

// The number of the car with this name, or -1.
// FUNCTION: SPEL 0x00415850
int Vehicles::Find(const std::string& name)
{
    int count = m_vehicles.GetCount();
    for (int i = 0; i < count; i++)
        if (strcmpi(m_vehicles[i].m_name.c_str(), name.c_str()) == 0)
            return i;
    return -1;
}

// FUNCTION: SPEL 0x004158c0
Vehicle& Vehicles::Get(const std::string& name)
{
    int index = Find(name);
    if (index == -1)
        FatalError("%s (%d) Cannot find vehicle named %s in vehicle data list!", SOURCE, 193, name.c_str());
    return m_vehicles[index];
}

// SYNTHETIC: SPEL 0x00415940
// Vehicles::~Vehicles

// SYNTHETIC: SPEL 0x00415a10
// Vehicles::Vehicles

// SYNTHETIC: SPEL 0x00415a50
// Vehicle::~Vehicle

// TEMPLATE: SPEL 0x00415bc0
// ?GetCount@?$VectorList@UVehicle@@@@UAEHXZ

// TEMPLATE: SPEL 0x00415bf0
// ?GetLast@?$VectorList@UVehicle@@@@UAEAAUVehicle@@XZ

// TEMPLATE: SPEL 0x00415c10
// ?Clear@?$VectorList@UVehicle@@@@UAEXXZ

// Template code of <vector> for the cars.
// TEMPLATE: SPEL 0x00415cd0
// ?insert@?$vector@UVehicle@@V?$allocator@UVehicle@@@std@@@std@@QAEXPAUVehicle@@IABU3@@Z

// TEMPLATE: SPEL 0x00416080
// ?_Construct@std@@YAXPAUVehicle@@ABU2@@Z

// SYNTHETIC: SPEL 0x00416170
// Vehicle::operator=

// VTABLE: SPEL 0x004e040c
// class VectorList<Vehicle>
