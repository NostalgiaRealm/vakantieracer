// What the variables of the console have in common. The file is a guess: it lies between
// RaceConsole.cpp and script.cpp. The names are ours.
#include "rvar.h"

#include <string.h>

// The original has a text "" here. It gets a name because reccmp cannot compare an empty text.
// GLOBAL: SPEL 0x0056395c
static char s_noName[] = "";

// FUNCTION: SPEL 0x00459750
RVar::RVar()
{
    m_name = s_noName;
    m_unk0x14 = false;
}

// FUNCTION: SPEL 0x00459840
RVar::RVar(const std::string& name)
{
    m_name = name;
    m_unk0x14 = false;
}

// FUNCTION: SPEL 0x004599d0
RVar::~RVar()
{
}

// FUNCTION: SPEL 0x00459a20
const std::string& RVar::GetName() const
{
    return m_name;
}

// FUNCTION: SPEL 0x00459a30
void RVar::SetName(const std::string& name)
{
    m_name = name;
}

// FUNCTION: SPEL 0x00459b70
void RVar::SetUnk0x14()
{
    m_unk0x14 = true;
}

// FUNCTION: SPEL 0x00459b80
void RVar::ClearUnk0x14()
{
    m_unk0x14 = false;
}

// FUNCTION: SPEL 0x00459b90
bool RVar::StartsWith(const std::string& text) const
{
    if (_strnicmp(m_name.c_str(), text.c_str(), text.size()))
        return false;
    return true;
}

// FUNCTION: SPEL 0x00459bd0
bool RVar::HasNameOf(const RVar* other) const
{
    if (_stricmp(m_name.c_str(), other->GetName().c_str()))
        return false;
    return true;
}
