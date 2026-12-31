// The cars that can take part in a race. Defined in car_data.cpp; the names are ours.
#ifndef VEHICLES_H
#define VEHICLES_H

#include <string>

#include "list.h"

// A line of the file with the cars.
struct Vehicle
{
    const std::string& GetDriver()
    {
        return m_driver;
    }

    int GetMass()
    {
        return m_mass;
    }
    int GetType()
    {
        return m_type;
    }

    std::string m_name;
    std::string m_model;
    std::string m_driver;
    std::string m_sound;
    int m_mass;
    int m_type;
    int m_price;
};

class Vehicles
{
public:
    void Print();
    void Read(const std::string& file, const std::string& section);
    void ReadLeague(const std::string& file, int league);
    int Find(const std::string& name);
    Vehicle& Get(const std::string& name);

private:
    VectorList<Vehicle> m_vehicles;
};

extern Vehicles g_vehicles; // 0x00516e00

#endif
